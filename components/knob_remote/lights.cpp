#include "lights.h"

namespace esphome::knob_remote {

void Lights::start() {
  size_t count = 12;  // for the simulator
#ifdef USE_LIGHT
  if (this->state_ != nullptr) {
    count = this->strip_()->size();
    this->strip_()->set_effect_active(true);  // keeps the light from drawing its own colour over the test
  }
#endif
  this->colors_.assign(count, Color::BLACK);
  this->set_mode(Mode::OFF, 0);
}

void Lights::stop() {
  this->set_mode(Mode::OFF, 0);
#ifdef USE_LIGHT
  if (this->state_ != nullptr) {
    this->strip_()->set_effect_active(false);
    this->strip_()->update_state(this->state_);
  }
#endif
}

void Lights::set_mode(Mode mode, uint32_t now) {
  this->mode_ = mode;
  this->current_ = 0;
  this->moved_at_ = now;
  this->show_();
}

bool Lights::loop(uint32_t now) {
  if (this->mode_ != Mode::ONE_BY_ONE || now - this->moved_at_ < STEP_MS)
    return false;
  this->moved_at_ = now;
  this->current_ = (this->current_ + 1) % this->colors_.size();
  this->show_();
  return true;
}

void Lights::show_() {
  static const Color COLORS[MODES] = {{0, 0, 0},   {255, 0, 0},     {0, 255, 0},
                                      {0, 0, 255}, {255, 255, 255}, {255, 255, 255}};
  const Color color = COLORS[static_cast<uint8_t>(this->mode_)];
  const bool one = this->mode_ == Mode::ONE_BY_ONE;
  for (size_t i = 0; i < this->colors_.size(); i++) {
    const bool other = one && i != this->current_;
    this->colors_[i] = other ? Color::BLACK : color;
#ifdef USE_LIGHT
    // Raw, because the brightness of the light is 0 while it is off
    if (this->state_ != nullptr) {
      const uint8_t brightness = one ? BRIGHTNESS_ONE : BRIGHTNESS;
      auto scale = [brightness](uint8_t value) { return static_cast<uint8_t>(value * brightness / 255); };
      const size_t led = this->clockwise_ || i == 0 ? i : this->colors_.size() - i;
      (*this->strip_())[led].set_raw(other ? Color(0, 0, BRIGHTNESS_OTHERS)
                                         : Color(scale(color.r), scale(color.g), scale(color.b)));
    }
#endif
  }
#ifdef USE_LIGHT
  if (this->state_ != nullptr)
    this->strip_()->schedule_show();
#endif
}

}  // namespace esphome::knob_remote
