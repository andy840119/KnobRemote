#pragma once

#include <string>
#include <vector>

#include "container.h"

// middle-fields, see design/device/ui-library/middle/fields/

namespace esphome::knob_ui {

/// Numbers that are chosen one at a time, such as a date and a time. The selected one is filled, and arrows above and
/// below it blink, because the knob changes it.
class MiddleFields final : public Part {
 public:
  struct Row {
    float y;
    int size;  ///< of the text. 64 and 96 have only digits and ":".
    std::vector<std::string> parts;  ///< the numbers, and what is between them: "/" or ":"
    float space{1};  ///< around the numbers. Large ones need less to fit.
  };
  static constexpr int NOTHING = -1;

  MiddleFields(ContainerOverlay &container, int hue);
  void stop() override;
  /// `selected` counts the parts of all rows. With NOTHING, all of them look the same.
  /// `lit`: the title is in the colour of the control, for something that is only there for a moment.
  void set(const std::string &title, const std::vector<Row> &rows, int selected, bool lit = false);
  /// The knob has turned: the arrow of this side is white for a moment
  void turned(bool up);
  /// The number at this px of the screen, or NOTHING
  int field_at(int x, int y) const;
  int count() const { return this->fields_.size(); }  ///< of the parts of all rows

 protected:
  enum Arrows : uint8_t { HIDDEN, BOTH, UP, DOWN };
  static void blink_step(void *fields, int32_t half);
  static void turned_step(void *fields, int32_t left);
  static void draw_arrow(lv_event_t *event);
  void show_arrows_(Arrows arrows);

  Canvas &canvas_;
  Palette palette_;
  lv_obj_t *parent_, *title_, *selected_;
  lv_obj_t *arrows_[2];  ///< up, down
  struct Field {
    lv_obj_t *label;
    float x, y, width, height;  ///< x and y of the middle
    bool number;
  };
  std::vector<Field> fields_;
  bool turned_up_{false};
  bool selecting_{true};
};

}  // namespace esphome::knob_ui
