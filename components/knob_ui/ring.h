#pragma once

#include <vector>

#include "container.h"

// The parts on the outer ring. Each one is described in design/device/ui-library/ring/, in the folder of its name.

namespace esphome::knob_ui {

/// The white block that the knob moves, and the gap at the value from before a change. For ring-level and
/// ring-spectrum.
class RingPointer {
 public:
  explicit RingPointer(ContainerOverlay &container);
  /// Both from 0 to 1. `before` is the value that is still in use, or NAN.
  void set(float level, float before);
  void flash_limit() { knob_ui::flash_limit(this->pointer_); }

 protected:
  ContainerOverlay &container_;
  lv_obj_t *before_, *gap_, *pointer_;
};

/// ring-level: how much a value is. The knob changes it.
class RingLevel final : public Part {
 public:
  RingLevel(ContainerOverlay &container, int hue);
  void set(float level, float before = NAN);
  /// Turned past the end
  void flash_limit() { this->pointer_.flash_limit(); }

 protected:
  Canvas &canvas_;
  Palette palette_;
  lv_obj_t *arc_;
  RingPointer pointer_;
};

/// ring-progress: how much is left of something that goes on by itself. Without a pointer, because the knob does not
/// change it.
class RingProgress final : public Part {
 public:
  RingProgress(ContainerOverlay &container, int hue);
  void set(float level);

 protected:
  Canvas &canvas_;
  Palette palette_;
  lv_obj_t *arc_;
};

/// ring-spectrum: a place in a row of colours, for now from warm to cool light
class RingSpectrum final : public Part {
 public:
  explicit RingSpectrum(ContainerOverlay &container);
  void set(float level, float before = NAN) { this->pointer_.set(level, before); }
  void flash_limit() { this->pointer_.flash_limit(); }

 protected:
  static lv_obj_t *colors_(ContainerOverlay &container);
  static void draw(lv_event_t *event);
  lv_obj_t *arc_;  // below the pointer
  RingPointer pointer_;
};

/// ring-spin-direction: each step of the knob runs an action, and no value is known
class RingSpinDirection final : public Part {
 public:
  RingSpinDirection(ContainerOverlay &container, int hue);
  void stop() override;
  /// One step to the right or to the left
  void flash(bool right);

 protected:
  static void step(void *ring, int32_t lit);
  Palette palette_;
  lv_obj_t *arcs_[2];
};

/// ring-trigger: an action can run, or was sent
class RingTrigger final : public Part {
 public:
  /// Add it before the middle, because the light can touch a long text
  RingTrigger(ContainerOverlay &container, int hue);
  void stop() override;
  /// The thin ring: one step of the knob runs the action
  void set_waiting(bool waiting);
  /// A light fades in at the outer third of the screen, goes to the edge, flashes there, and becomes the thin ring
  /// again. Takes FLASH_MS.
  void play();

 protected:
  static void step(void *ring, int32_t ms);
  static void draw(lv_event_t *event);
  void show_(float outer, float width, lv_color_t color, float opacity);
  Canvas &canvas_;
  Palette palette_;
  int edge_;
  lv_obj_t *ring_;
  // The light, in design px. The thin ring stays below it.
  float outer_, width_{style::TRIGGER_W};
  lv_color_t color_;
  float opacity_{1};
};

/// ring-alert: needs the user now. 60 ticks like a clock, all of them flash together.
class RingAlert final : public Part {
 public:
  RingAlert(ContainerOverlay &container, int hue);
  void stop() override;

 protected:
  static void step(void *ring, int32_t half);
  Palette palette_;
  std::vector<lv_obj_t *> ticks_;
};

/// ring-waiting: the device is busy, for an unknown time
class RingWaiting final : public Part {
 public:
  RingWaiting(ContainerOverlay &container, int hue);
  void stop() override;

 protected:
  static void step(void *ring, int32_t first);
  static void draw(lv_event_t *event);
  Canvas &canvas_;
  Palette palette_;
  lv_obj_t *bars_;
  int first_{0};
};

/// ring-page: one tick for each page, panel or option. The current one is longer and brighter.
class RingPage final : public Part {
 public:
  enum class Size : uint8_t { LARGE, MEDIUM, BUTTON };
  enum class Side : uint8_t { BOTTOM, TOP, LEFT, RIGHT };

  /// On any layer, for example on the button of a panel
  RingPage(Canvas &canvas, lv_obj_t *parent, Size size, Side side);
  /// In a full-screen UI
  RingPage(ContainerOverlay &container, Size size, Side side);
  /// Without a second one, nothing is shown
  void set(int count, int current);
  void flash_limit();

 protected:
  Canvas &canvas_;
  ContainerOverlay *container_{nullptr};
  lv_obj_t *parent_;
  Size size_;
  Side side_;
  std::vector<lv_obj_t *> ticks_;
  lv_obj_t *current_{nullptr};
};

}  // namespace esphome::knob_ui
