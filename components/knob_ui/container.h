#pragma once

#include <functional>
#include <memory>
#include <utility>
#include <vector>

#include "canvas.h"

namespace esphome::knob_ui {

/// One ring, middle or button in a container. It is made once and then only gets new values.
class Part {
 public:
  Part() = default;
  Part(const Part &) = delete;  // its animations and objects point to it
  Part &operator=(const Part &) = delete;
  virtual ~Part() = default;
  /// The screen closes: end the animations. Nothing is set any more.
  virtual void stop() {}
};

/// What a tap on a full-screen UI hits
enum class OverlayPart : uint8_t { OUTSIDE, MIDDLE, BUTTON };

/// container-overlay: puts one ring, one middle and one button in the right place, moves the ring in and out, and tells
/// what a tap hits. It does not decide what a tap means.
///
///   overlay.open();
///   auto *ring = overlay.add<RingLevel>(45);
///   auto *middle = overlay.add<MiddleValue>();
///   overlay.add<RingBottomButton>()->set({.text = "OK"});
///   ring->set(0.8f);
///   middle->set({.title = "亮度", .value = "80", .unit = "%"});
///   overlay.enter();
class ContainerOverlay {
 public:
  /// The colour behind the middle
  struct Tone {
    int hue{HUE_NONE};
    float brightness{NAN};   ///< 0 to 1: for a light, shown with MiddleFill::BY_VALUE
    float temperature{NAN};  ///< 0 warm to 1 cool: the colour of light instead of the hue
    bool filled{false};      ///< the vivid colour, for something that is on
  };

  explicit ContainerOverlay(Canvas &canvas) : canvas_(canvas) {}
  ~ContainerOverlay() { this->clear_(); }

  void setup(lv_obj_t *screen);
  /// Called with true when the screens below are covered and need no drawing, and with false when they are seen again
  void set_on_cover(std::function<void(bool covered)> on_cover) { this->on_cover_ = std::move(on_cover); }

  /// Starts an empty UI, and removes the one before with all of its parts. `to_edge`: the middle goes up to the edge of
  /// the screen, for a ring that is thin or goes all around.
  void open(bool to_edge = false);
  /// The container keeps the part until the next open(), or until it is closed
  template<typename T, typename... Args> T *add(Args &&...args) {
    auto part = std::make_unique<T>(*this, std::forward<Args>(args)...);
    T *pointer = part.get();
    this->parts_.push_back(std::move(part));
    return pointer;
  }
  void set_tone(const Tone &tone);
  /// For a black middle on a black screen: the circle behind it is not drawn
  void hide_background() { lv_obj_set_hidden(this->fill_, true); }
  /// Shows it. The ring comes in from the edge.
  void enter();
  /// Shows it at once, for another state of the same UI
  void show();
  /// The middle disappears at once, the ring moves out over the screen below. Do not use the parts any more.
  void close();
  bool is_open() const { return this->open_; }

  /// x and y are px of the screen
  OverlayPart part_at(int x, int y) const;

  // --- For the parts ---
  Canvas &canvas() { return this->canvas_; }
  const Look &look() const { return this->look_; }
  lv_obj_t *middle() { return this->middle_; }
  lv_obj_t *ring() { return this->ring_; }
  lv_obj_t *bottom() { return this->bottom_; }
  lv_obj_t *front() { return this->front_; }  ///< above everything
  /// Remembers a part of the ring, so that it moves when the ring enters or leaves
  lv_obj_t *ring_part(lv_obj_t *obj, int outer) {
    this->ring_parts_.push_back({obj, outer});
    return obj;
  }

 protected:
  void clear_();
  void set_ring_shift_(float shift);
  static void ring_shift_step(void *container, int32_t tenths);

  struct RingPart {
    lv_obj_t *obj;
    int outer;
  };

  Canvas &canvas_;
  Look look_{look_of(Lines::THICK)};
  std::function<void(bool covered)> on_cover_;
  lv_obj_t *root_{nullptr};
  lv_obj_t *middle_{nullptr}, *ring_{nullptr}, *bottom_{nullptr}, *front_{nullptr};
  lv_obj_t *fill_{nullptr};
  std::vector<std::unique_ptr<Part>> parts_;
  std::vector<RingPart> ring_parts_;  // move together when the ring enters or leaves
  float ring_shift_{0};
  bool open_{false};
};

}  // namespace esphome::knob_ui
