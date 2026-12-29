#include "knob_remote.h"

#include <algorithm>

#include "esphome/core/application.h"
#include "esphome/core/log.h"

namespace esphome::knob_remote {

static const char *const TAG = "knob_remote";
static constexpr uint32_t ANIMATION_END_MS = 100;  ///< without a new picture
static constexpr uint32_t DEBUG_ANSWER_MS = 1000;  ///< the page asks about as often

// ---------------- Setup and loop ----------------

void KnobRemote::setup() {
  this->ui_.setup(this->lvgl_->get_screen_active(), this->lvgl_->get_width(), this->lvgl_->get_height());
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
  this->tests_.set_on_sending_changed([this]() { this->debug_.forget(); });
  this->tests_.setup();

  this->web_.set_answer(Web::TEST, this->tests_.to_json());
  this->web_.set_on_command(Web::TEST, [this](const std::string &command) { this->tests_.on_command(command); });
  this->web_.set_on_read(Web::TEST, [this]() { this->tests_.keep_alive(); });
  this->set_debug_answer_();
  this->web_.set_on_command(Web::DEBUG, [this](const std::string &command) {
    if (this->debug_.on_command(command))
      lv_obj_invalidate(this->lvgl_->get_screen_active());  // draws the monitor, or what was below it
    this->set_debug_answer_();
  });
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
  this->web_.loop();
  const uint32_t now = millis();  // after the commands, or a time that they set would be later than now
  this->gestures_.loop(now);
  if (this->tests_.loop(now))
    this->web_.set_answer(Web::TEST, this->tests_.to_json());
  this->answer_debug_(now);
  this->frame_.loop(now);
  this->web_.set_screen(this->frame_.picture(), this->frame_.picture_size());  // two of them take turns
  if (this->frame_.sent() != this->pictures_) {
    this->pictures_ = this->frame_.sent();
    this->picture_at_ = now;
    if (this->debug_.is_redrawing())  // there is always a next picture
      lv_obj_invalidate(this->lvgl_->get_screen_active());
  }
  this->set_fast_loop_(this->has_finger_ || now - this->picture_at_ <= ANIMATION_END_MS);
}

/// ESPHome rests for up to 16 ms between two loops, which would make some pictures of an animation late. This is
/// short enough, and unlike a loop without a rest it leaves time to other tasks, and the processor is not always busy.
void KnobRemote::set_fast_loop_(bool fast) {
  if (fast == (this->loop_interval_ != 0))
    return;
  if (fast) {
    this->loop_interval_ = std::max<uint32_t>(App.get_loop_interval(), 1);
    App.set_loop_interval(1);
  } else {
    App.set_loop_interval(this->loop_interval_);
    this->loop_interval_ = 0;
  }
}

// ---------------- Debug menu ----------------

/// Rarely, because the answer takes time that a movement needs
void KnobRemote::answer_debug_(uint32_t now) {
  if (this->debug_.loop(now) || (this->debug_.is_measuring() && now - this->debug_at_ >= DEBUG_ANSWER_MS))
    this->set_debug_answer_();
}

void KnobRemote::set_debug_answer_() {
  this->debug_at_ = millis();
  // First, because the answer says that it is there
  this->web_.set_recording(this->debug_.recorder().data(), this->debug_.recorder().size());
  this->web_.set_answer(Web::DEBUG, this->debug_.to_json());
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
  this->debug_.event("turn", steps > 0 ? "right" : "left", std::abs(steps));
  this->tests_.turned(steps);
  this->gestures_.knob_turned();
}

void KnobRemote::update(const touchscreen::TouchPoints_t &points) {
  if (points.empty())
    return;
  const auto &point = points.front();
  if (point.state == touchscreen::STATE_RELEASING)
    return;
  if (!this->has_finger_)
    this->debug_.event("finger", "down", 1);
  this->has_finger_ = true;
  this->debug_.touched(point.x, point.y, millis());
  this->tests_.touched(point.x, point.y);
  this->gestures_.touch(point.x, point.y, millis());
}

void KnobRemote::release() {
  this->has_finger_ = false;
  this->debug_.event("finger", "up", 0);
  this->debug_.released();
  this->gestures_.release();
  this->tests_.released();
}

}  // namespace esphome::knob_remote
