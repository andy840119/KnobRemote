#include "knob_remote.h"

#include "esphome/core/log.h"

namespace esphome::knob_remote {

static const char *const TAG = "knob_remote";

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
  this->tests_.setup();

  this->web_.set_test(this->tests_.to_json());
  this->web_.set_on_test([this](const std::string &command) { this->tests_.on_command(command); });
  this->web_.set_on_test_read([this]() { this->tests_.keep_alive(); });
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
    this->web_.set_test(this->tests_.to_json());
  this->frame_.loop(now);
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
  this->tests_.turned(steps);
  this->gestures_.knob_turned();
}

void KnobRemote::update(const touchscreen::TouchPoints_t &points) {
  if (points.empty())
    return;
  const auto &point = points.front();
  if (point.state == touchscreen::STATE_RELEASING)
    return;
  this->tests_.touched(point.x, point.y);
  this->fast_loop_.start();
  this->gestures_.touch(point.x, point.y, millis());
}

void KnobRemote::release() {
  this->fast_loop_.stop();
  this->gestures_.release();
  this->tests_.released();
}

}  // namespace esphome::knob_remote
