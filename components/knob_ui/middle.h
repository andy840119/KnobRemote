#pragma once

#include <string>

#include "container.h"

// What is in the middle of the screen. Each part is described in design/device/ui-library/middle/, in the folder of its
// name. The colour behind them belongs to the container.

namespace esphome::knob_ui {

/// middle-value: a title and a large number
class MiddleValue final : public Part {
 public:
  struct Value {
    std::string title, value, unit;
  };
  explicit MiddleValue(ContainerOverlay &container);
  void set(const Value &value);

 protected:
  Canvas &canvas_;
  lv_obj_t *title_, *value_, *unit_;
};

/// middle-reading: something that can only be read. A small title, a large value, and up to two lines of details.
class MiddleReading final : public Part {
 public:
  struct Value {
    std::string title, value;
    std::string left, right;  ///< below the value, beside each other
    std::string text;         ///< below the value, or in its place when there is none
    std::string footer;       ///< scrolls when it is long
  };
  explicit MiddleReading(ContainerOverlay &container);
  /// Only what is different is drawn again
  void set(const Value &value);

 protected:
  Canvas &canvas_;
  lv_obj_t *title_, *value_, *left_, *right_, *text_, *footer_;
  bool has_value_{false};
};

/// middle-icon: a large icon and one line, for an action without a value
class MiddleIcon final : public Part {
 public:
  /// Where the icon and the text are
  enum class Kind : uint8_t {
    BUTTON,
    SWITCH,      ///< larger, with a title above
    PLUS_MINUS,  ///< with − and + beside it
  };
  struct Value {
    std::string icon;  ///< the character itself, see Canvas::glyph()
    std::string text, title;
    std::string hint;    ///< small, below the text of BUTTON
    bool off{false};     ///< the dark colour for the icon
    bool filled{false};  ///< black, on a container that is filled
  };
  MiddleIcon(ContainerOverlay &container, int hue, Kind kind);
  void stop() override;
  void set(const Value &value);
  /// Lights up − or +
  void flash(bool plus);

 protected:
  static void step(void *middle, int32_t lit);
  Palette palette_;
  lv_obj_t *icon_, *text_, *title_{nullptr}, *hint_{nullptr};
  lv_obj_t *sides_[2]{};
};

/// middle-status: what the device itself is doing
class MiddleStatus final : public Part {
 public:
  struct Value {
    int hue{style::HUE_SYSTEM};
    std::string icon;  ///< the character itself, see Canvas::glyph()
    std::string text;
  };
  explicit MiddleStatus(ContainerOverlay &container) : MiddleStatus(container.canvas(), container.middle()) {}
  /// On any layer. `radius` and `line`, the black line around it, are for the middle of a panel.
  MiddleStatus(Canvas &canvas, lv_obj_t *parent, int radius = style::STATUS_R, int line = 6);
  void set(const Value &value);

 protected:
  lv_obj_t *circle_, *icon_, *text_;
};

/// middle-check: a tap in the middle applies the change
class MiddleCheck final : public Part {
 public:
  explicit MiddleCheck(ContainerOverlay &container);
  void set(bool shown);

 protected:
  lv_obj_t *icon_;
};

}  // namespace esphome::knob_ui
