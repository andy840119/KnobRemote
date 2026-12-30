#pragma once

#include <memory>
#include <vector>

#include "container.h"
#include "glide.h"

// The parts on the outer ring. Each one is described in design/device/ui-library/ring/, in the folder of its name.

namespace esphome::knob_ui {

/// The white block that the knob moves, and the gap at the value from before a change
class RingPointer {
 public:
  /// `on_move` gets where the pointer is, for what moves together with it
  explicit RingPointer(ContainerOverlay &container, Glide::Show on_move = nullptr);
  /// Both from 0 to 1. `before` is the value that is still in use, or NAN. Both glide to their new place.
  void set(float level, float before = NAN);
  void flash_limit() { knob_ui::flash_limit(this->pointer_); }
  /// It is pushed over the end of the ring, onto the button, and springs back
  void push_over();
  /// The screen closes
  void stop_push();


 protected:
  static void push_step(void *pointer, int32_t ms);
  void show_pushed_(bool pushed);
  void show_(float level);
  float angle_(float level) const;
  void place_(lv_obj_t *arc, float middle, float half);

  ContainerOverlay &container_;
  lv_obj_t *before_, *gap_, *pointer_;
  lv_obj_t *front_gap_{nullptr}, *front_pointer_{nullptr};  ///< shown while it is pushed, above the button
  float push_{0}, push_from_{0};                            ///< degrees over the end
  Glide::Show on_move_;
  Glide glide_, before_glide_;
};

/// ring-level: how much a value is. The knob changes it.
class RingLevel final : public Part {
 public:
  RingLevel(ContainerOverlay &container, int hue);
  void set(float level, float before = NAN) { this->pointer_.set(level, before); }
  /// Turned past the end
  void flash_limit() { this->pointer_.flash_limit(); }
  /// Turned past the end, and the end moved with it: the ring is still full, but the value is more
  void push_over() { this->pointer_.push_over(); }
  void stop() override { this->pointer_.stop_push(); }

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
  /// `whole`: all around, for a UI without a button at the bottom
  RingProgress(ContainerOverlay &container, int hue, bool whole = false);
  void set(float level);

 protected:
  Canvas &canvas_;
  Palette palette_;
  lv_obj_t *arc_;
};

/// ring-spectrum: a place in a row of colours
class RingSpectrum final : public Part {
 public:
  enum class Colors : uint8_t { WARM_COOL, HUES };
  explicit RingSpectrum(ContainerOverlay &container, Colors colors = Colors::WARM_COOL);
  void set(float level, float before = NAN) { this->pointer_.set(level, before); }
  void flash_limit() { this->pointer_.flash_limit(); }

 protected:
  lv_obj_t *make_arc_();
  static void draw(lv_event_t *event);
  ContainerOverlay &container_;
  Colors colors_;
  lv_obj_t *arc_;  // below the pointer
  RingPointer pointer_;
};

/// ring-ticks: one tick for each value, for a number out of a few
class RingTicks final : public Part {
 public:
  RingTicks(ContainerOverlay &container, int hue);
  /// Every `major`-th tick is longer and brighter
  void set(int count, int current, int major);
  void flash_limit() { this->pointer_->flash_limit(); }

 protected:
  static void draw(lv_event_t *event);
  Canvas &canvas_;
  Palette palette_;
  int outer_, count_{0}, major_{1};
  lv_obj_t *ticks_;
  std::unique_ptr<RingPointer> pointer_;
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
  RingTrigger(ContainerOverlay &container, int hue);
  void stop() override;
  /// The thin ring: one step of the knob runs the action
  void set_waiting(bool waiting);
  /// The ring lights up and fades back to the thin one. Nothing moves, so it stays clean on a slow screen. Takes
  /// FLASH_MS.
  void play();

 protected:
  static void step(void *ring, int32_t ms);
  Palette palette_;
  lv_obj_t *waiting_, *light_;
};

/// ring-rotation: a pointer that goes all around with the knob, for something without a start and an end
class RingRotation final : public Part {
 public:
  RingRotation(ContainerOverlay &container, int hue);
  /// Glides there on the shorter way. With `now`, it appears there, for something that already moves evenly.
  void set(float degrees, bool now = false);

 protected:
  void show_(float degrees);
  Canvas &canvas_;
  int gap_deg_;
  lv_obj_t *gap_, *pointer_;
  Glide glide_;
};

/// ring-meters: two values beside each other, such as left and right. Both fill from the bottom.
class RingMeters final : public Part {
 public:
  RingMeters(ContainerOverlay &container, int hue);
  /// Both from 0 to 1
  void set(float left, float right);

 protected:
  Canvas &canvas_;
  lv_obj_t *arcs_[2];
};

/// ring-lights: one dot for each light of a ring, the first one at the top
class RingLights final : public Part {
 public:
  RingLights(ContainerOverlay &container, int hue, int count);
  void set(int index, bool on, lv_color_t color);

 protected:
  Palette palette_;
  std::vector<lv_obj_t *> lights_;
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
  enum class Size : uint8_t {
    LARGE,   ///< the options of a Select
    MEDIUM,  ///< the shade
    SMALL,   ///< Home, and the panels of a page
    CARD,    ///< the days of the weather, at the edge of the card
  };
  enum class Side : uint8_t { BOTTOM, TOP, LEFT, RIGHT };

  /// On any layer, for example on the button of a panel
  RingPage(Canvas &canvas, lv_obj_t *parent, Size size, Side side);
  /// In a full-screen UI
  RingPage(ContainerOverlay &container, Size size, Side side);
  ~RingPage() override;
  void stop() override;
  /// Without a second one, nothing is shown. `hues`: one for each page, or none for white and grey.
  void set(int count, int current, const std::vector<int> &hues = {});
  /// Another current one of the same pages, with an animation
  void move_to(int current);
  void flash_limit();

 protected:
  struct Tick {
    lv_obj_t *arc;
    float out{0};  ///< 0 to 1: how far it has moved out
    int page{-1};
  };
  static void step(void *ring, int32_t ms);
  float first_of_(int current) const;
  void place_();

  Canvas &canvas_;
  ContainerOverlay *container_{nullptr};
  lv_obj_t *parent_;
  Size size_;
  Side side_;
  std::vector<int> hues_;
  std::vector<Tick> ticks_;
  int count_{0}, current_{0};
  // The current page and the first one with a tick. Fractions while they move.
  float at_{0}, first_{0}, at_from_{0}, first_from_{0};
};

}  // namespace esphome::knob_ui
