#include "glide.h"

#include <algorithm>

namespace esphome::knob_ui {

static constexpr int PARTS = 1000;

void Glide::start(float at) {
  this->stop();
  this->at_ = this->target_ = at;
  this->changed_at_ = lv_tick_get();
}

void Glide::to(float target) {
  if (std::isnan(this->at_)) {
    this->jump(target);
    return;
  }
  if (target == this->target_)
    return;
  const uint32_t now = lv_tick_get();
  const uint32_t ms = std::min(now - this->changed_at_, style::GLIDE_MS);
  this->changed_at_ = now;
  this->from_ = this->at_;
  this->target_ = target;
  // The path is even, so that several steps in a row look like one movement
  animate(this, step, 0, PARTS, std::max<uint32_t>(ms, 1), lv_anim_path_linear);
}

void Glide::jump(float target) {
  this->start(target);
  this->show_(target);
}

void Glide::stop() { lv_anim_delete(this, step); }

void Glide::step(void *glide, int32_t part) {
  auto *self = static_cast<Glide *>(glide);
  self->at_ = part == PARTS ? self->target_ : self->from_ + (self->target_ - self->from_) * part / PARTS;
  self->show_(self->at_);
}

}  // namespace esphome::knob_ui
