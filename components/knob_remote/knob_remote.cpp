#include "knob_remote.h"

#include "esphome/core/log.h"

namespace esphome::knob_remote {

static const char *const TAG = "knob_remote";
static constexpr uint32_t ANIMATION_END_MS = 100;  ///< without a new picture
static constexpr uint32_t LIBRARY_ANSWER_MS = 250;  ///< the page asks about as often

// ---------------- Setup and loop ----------------

void KnobRemote::setup() {
  // KnobRemote reads the touchscreen itself, so LVGL's widgets must not react to it
  for (lv_indev_t *indev = lv_indev_get_next(nullptr); indev != nullptr; indev = lv_indev_get_next(indev))
    lv_indev_enable(indev, false);
  lv_obj_t *screen = this->lvgl_->get_screen_active();
  this->canvas_.setup(this->lvgl_->get_width(), this->lvgl_->get_height());
  this->ui_.setup(screen);
  this->gallery_.setup(screen);
  // Ends a test that is still running, such as the LEDs
  this->gallery_.set_on_open([this]() { this->tests_.on_command("show knob"); });
#ifdef USE_HOST
  // The window of the simulator is square, the real screen is round
  this->canvas_.circle_line(this->canvas_.layer(screen), knob_ui::style::C * 1.45f, knob_ui::style::C * 0.45f,
                            lv_color_hex(0x000000));
#endif
  if (this->complete_pictures_)
    this->frame_.setup(this->lvgl_);
#ifdef USE_SENSOR
  if (this->knob_ != nullptr) {
    this->knob_->add_on_state_callback([this](float position) {
      if (std::isnan(this->knob_position_)) {
        this->knob_position_ = 0;  // the sensor counts from zero after a start
      }
      const int steps = static_cast<int>((position - this->knob_position_) / this->pulses_per_step_);
      this->knob_position_ += steps * this->pulses_per_step_;
      if (steps != 0)
        this->turn(steps);
    });
  }
#endif
  this->load_motor_();
  this->tests_.set_vibration(
      this->motor_.get(), [this](bool strong) { this->run_vibration_(strong); }, [this]() { this->save_motor_(); });
  this->tests_.setup();

  this->web_.set_answer(Web::TEST, this->tests_.to_json());
  this->web_.set_on_command(Web::TEST, [this](const std::string &command) { this->tests_.on_command(command); });
  this->web_.set_on_read(Web::TEST, [this]() { this->tests_.keep_alive(); });
  this->web_.set_answer(Web::LIBRARY, this->gallery_.to_json(this->frame_));
  this->web_.set_on_command(Web::LIBRARY, [this](const std::string &command) { this->on_library_command_(command); });
  if (this->frame_.picture() != nullptr)
    this->web_.set_screen(this->frame_.picture(), this->frame_.picture_size());
  this->web_.setup();
}

void KnobRemote::dump_config() {
  ESP_LOGCONFIG(TAG, "KnobRemote:");
  ESP_LOGCONFIG(TAG, "  Knob pulses per step: %d", this->pulses_per_step_);
  if (this->complete_pictures_)
    this->frame_.dump_config();
}

void KnobRemote::loop() {
  const uint32_t now = millis();
  this->web_.loop();
  this->gestures_.loop(now);
  if (this->tests_.loop(now))
    this->web_.set_answer(Web::TEST, this->tests_.to_json());
  // Not for every picture, because the answer takes time that an animation needs
  if (this->gallery_.loop(now) || (this->gallery_.is_active() && this->frame_.sent() != this->library_pictures_ &&
                                   now - this->library_at_ >= LIBRARY_ANSWER_MS)) {
    this->library_pictures_ = this->frame_.sent();
    this->library_at_ = now;
    this->web_.set_answer(Web::LIBRARY, this->gallery_.to_json(this->frame_));
  }
  this->frame_.loop(now);
  // Between two loops there is usually a rest of up to 16 ms, which would make some pictures of an animation late
  if (this->frame_.sent() != this->pictures_) {
    this->pictures_ = this->frame_.sent();
    this->picture_at_ = now;
    this->animation_loop_.start();
  } else if (now - this->picture_at_ > ANIMATION_END_MS) {
    this->animation_loop_.stop();
  }
}

// ---------------- UI library ----------------

/// The preview covers the tests, and takes the knob and the touches while it is open
void KnobRemote::on_library_command_(const std::string &command) {
  const bool was_active = this->gallery_.is_active();
  this->gallery_.on_command(command);
  if (this->gallery_.is_active() != was_active) {
    this->gestures_.ignore_until_release();
    this->ui_.set_covered(!was_active);
    if (was_active)
      this->tests_.redraw();
  }
  this->web_.set_answer(Web::LIBRARY, this->gallery_.to_json(this->frame_));
}

// ---------------- Vibration ----------------

void KnobRemote::run_vibration_(bool strong) {
  if (this->motor_ == nullptr) {
    this->vibrate_trigger_.trigger(strong);
    return;
  }
  const MotorSettings &settings = this->motor_->settings;
  this->motor_->play(strong ? settings.long_effect : settings.short_effect);
}

void KnobRemote::load_motor_() {
  if (this->motor_ == nullptr)
    return;
  this->motor_preference_ = global_preferences->make_preference<MotorSettings>(fnv1_hash("knob_remote_motor"));
  MotorSettings saved;
  if (this->motor_preference_.load(&saved))
    this->motor_->settings = saved;
  this->motor_->apply();
}

void KnobRemote::save_motor_() {
  if (!this->motor_preference_.save(&this->motor_->settings))
    ESP_LOGW(TAG, "The motor settings could not be saved");
}

// ---------------- Input ----------------

void KnobRemote::turn(int steps) {
  if (this->gallery_.is_active()) {
    this->gallery_.turned(steps);
    return;
  }
  this->tests_.turned(steps);
  this->gestures_.knob_turned();
}

void KnobRemote::update(const touchscreen::TouchPoints_t &points) {
  if (points.empty())
    return;
  const auto &point = points.front();
  if (point.state == touchscreen::STATE_RELEASING)
    return;
  this->fast_loop_.start();
  if (this->gallery_.is_active()) {
    this->gallery_.touched(point.x, point.y, millis());
    return;
  }
  this->tests_.touched(point.x, point.y);
  this->gestures_.touch(point.x, point.y, millis());
}

void KnobRemote::release() {
  this->fast_loop_.stop();
  this->gallery_.released(millis());
  this->gestures_.release(millis());
  this->tests_.released();
}

}  // namespace esphome::knob_remote
