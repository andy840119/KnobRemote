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
  for (size_t i = 0; i < this->colors_.size(); i++) {
    this->colors_[i] = this->mode_ == Mode::ONE_BY_ONE && i != this->current_ ? Color::BLACK : color;
#ifdef USE_LIGHT
    // Raw, because the brightness of the light is 0 while it is off
    if (this->state_ != nullptr) {
      auto scale = [](uint8_t value) { return static_cast<uint8_t>(value * BRIGHTNESS / 255); };
      const Color &full = this->colors_[i];
      (*this->strip_())[i].set_raw(Color(scale(full.r), scale(full.g), scale(full.b)));
    }
#endif
  }
#ifdef USE_LIGHT
  if (this->state_ != nullptr)
    this->strip_()->schedule_show();
#endif
}

}  // namespace esphome::knob_remote
