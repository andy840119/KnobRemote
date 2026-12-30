#pragma once

#include <lvgl.h>

#include <array>
#include <cmath>
#include <cstdint>
#include <utility>

// The look of every part: sizes, colours and what can be changed while the device runs. The numbers come from
// design/device/constants/README.md. Sizes are px on the 360 x 360 design canvas, see spec/device/canvas.md. Angles
// start at the top, clockwise.

namespace esphome::knob_ui {

/// A hue is 0-360, or this one: white and grey
static constexpr int HUE_NONE = -1;

// ---------------- What can be changed ----------------

/// What is between two parts of the ring, and between the ring and the middle
enum class Lines : uint8_t { THICK, THIN, NONE };

/// The middle of a full-screen UI. BY_VALUE gets lighter with the brightness of a light.
enum class MiddleFill : uint8_t { BY_VALUE, FIXED, BLACK };

/// Used by everything that is made from then on. The defaults are the style of design/device/.
struct Theme {
  Lines overlay_lines{Lines::THIN};
  Lines panel_lines{Lines::THIN};
  MiddleFill middle{MiddleFill::BLACK};
};

/// Sizes of the ring and what it leaves free, in design px and degrees
struct Look {
  Lines lines;
  // Panel, and the button at the bottom of every UI
  int ring_r, ring_w, center_r;
  // Full-screen UI. The ring takes what the button at the bottom leaves free.
  int arc_r, arc_w, arc_start, arc_sweep, middle_r;
  int pointer_w;
  int pointer_gap_w, pointer_gap_deg;  ///< the line around the pointer: px inwards, and degrees on each side
};

static constexpr Look LOOKS[] = {
    {Lines::THICK, 178, 64, 106, 178, 32, 211, 298, 140, 46, 4, 2},
    // The style of design/device/. The ring reaches the edge of the screen and the button at the bottom
    {Lines::THIN, 180, 66, 112, 180, 34, 210, 300, 144, 46, 2, 1},
    {Lines::NONE, 180, 66, 115, 180, 34, 210, 300, 147, 48, 0, 0},
};
inline const Look &look_of(Lines lines) { return LOOKS[static_cast<int>(lines)]; }

namespace style {

static constexpr int CANVAS = 360;
static constexpr int C = CANVAS / 2;

// ---------------- Ring ----------------

static constexpr int ARC_R = 180;
static constexpr int ARC_W = 34;
static constexpr int POINTER_W = 46;
static constexpr int POINTER_DEG = 8;
inline constexpr float PUSH_DEG = 9;  ///< how far the pointer goes over the end of the ring
static constexpr int SEAM_W = 2;      ///< of Lines::THIN
static constexpr int BEFORE_DEG = 2;  ///< the gap at the value from before the change
static constexpr int SPECTRUM_PARTS = 60;

static constexpr uint32_t GLIDE_MS = 100;  ///< the longest way to the next step, see Glide
inline constexpr uint32_t PUSH_OUT_MS = 60, PUSH_MS = 300;  ///< over the end of the ring, and with the way back

// ring-trigger
static constexpr int TRIGGER_W = 16;  ///< of the thin ring that waits

// ring-ticks
static constexpr int TICK_LENGTH = 18;
static constexpr float TICK_DEG = 1.6f, TICK_DEG_MANY = 0.8f;  ///< half the width, and with more than TICKS_FEW
static constexpr int TICKS_FEW = 31;

// ring-meters
static constexpr int METER_DEG = 160;  ///< length of each side

// ring-lights
static constexpr int LIGHT_R = 158;  ///< from the middle of the screen to each light
static constexpr int LIGHT_SIZE_R = 15;

// ring-waiting
static constexpr int WAITING_BARS = 36;
static constexpr int WAITING_TAIL = 8;  ///< bars behind the first one that get shorter
static constexpr int WAITING_W = 12;
static constexpr int WAITING_LOW = 14, WAITING_HIGH = 30;
static constexpr int WAITING_BRIGHT = 22;  ///< bars longer than this are bright
static constexpr uint32_t WAITING_TURN_MS = 2400;

// ring-page
static constexpr int PAGES_SHOWN = 10;
static constexpr int PAGES_AHEAD = 2;  ///< the row moves when only this many ticks are left after the current one
static constexpr int PAGES_OUT = 26;   ///< px: how far a tick without a place moves out over the edge

/// ring-bottom-button is centred here
static constexpr int BUTTON_ANGLE = 180;
static constexpr int BUTTON_DEG = 60;

// ---------------- Panel ----------------

static constexpr int GAP_DEG = 2;  ///< between two parts of the ring with Lines::THICK
static constexpr int FOCUS_W = 5;  ///< outline of the current control in Knob UX

// ---------------- Middle ----------------

static constexpr int STATUS_R = 112;
static constexpr int COLOR_R = 106;  ///< leaves room for the title above it
static constexpr int CHECK_X = 266;
static constexpr int CHECK_Y = 246;
static constexpr int SIDE_X = 106;  ///< − and +, from the centre

// middle-options. The lines are where they cross the middle of the screen, before and after the current item and its
// neighbours.
static constexpr float OPTION_LOW = 0.08f, OPTION_CURRENT = 0.30f;  ///< share of the vivid colour
static constexpr float OPTION_LINES_V[] = {-100, 79, 281, 460};     ///< from the top to the bottom
static constexpr float OPTION_LINES_H[] = {-150, 88, 272, 510};     ///< from left to right
static constexpr float OPTION_LEAN_V = 38 / 180.0f, OPTION_LEAN_H = 1 / 3.0f;
static constexpr int OPTION_STEP_V = 74, OPTION_STEP_H = 136;

// ---------------- Cards ----------------

static constexpr int CARD_R = 138;
static constexpr float CARD_DIM = 0.30f;  ///< what is left of the screen below it
static constexpr int SLIDE_STEP = 200;    ///< between two cards. Less than their width, so they fade on the way.
static constexpr int SLANT = 60;          ///< the line between two cards that slide, on each side of its middle

// ---------------- Shade ----------------

static constexpr int SHADE_H = 268;  ///< with the line below it
static constexpr int SHADE_TOP = 90;
static constexpr int SHADE_ROW = 92, SHADE_ROW_END = 266;
static constexpr int SHADE_TIME_Y = 62;
static constexpr float SHADE_DIM = 0.35f;  ///< what is left of the screen below it
static constexpr int INDICATOR_SIZE = 40, INDICATOR_GAP = 14;
static constexpr int LOW_BATTERY = 20;  ///< percent

// Share of the vivid colour in the middle of a full-screen UI
static constexpr float MIDDLE_LOW = 0.08f;
static constexpr float MIDDLE_HIGH = 0.40f;
static constexpr float MIDDLE_FIXED = 0.15f;

// ---------------- Times in ms ----------------

static constexpr uint32_t ENTER_MS = 150;
static constexpr uint32_t LEAVE_MS = 100;
static constexpr int ENTER_FROM = 50;           ///< px: how far outside of the screen the ring starts
static constexpr uint32_t FLASH_MS = 350;       ///< Button and Switch
static constexpr uint32_t FLASH_FULL_MS = 100;  ///< of these at full brightness, then it fades
static constexpr uint32_t SIDE_FLASH_MS = 150;  ///< − and +
static constexpr uint32_t LIMIT_FLASH_MS = 150;  ///< turned past the end
static constexpr uint32_t SLIDE_MS = 300;             ///< cards and options
static constexpr uint32_t SLIDE_BACKGROUND_MS = 600;  ///< their backgrounds, slow because the screen shows few pictures
static constexpr uint32_t SHADE_BACKGROUND_MS = 400;  ///< the same in the shade
static constexpr uint32_t PAGE_MS = 200;  ///< the ticks of ring-page
static constexpr uint32_t SHADE_OPEN_MS = 200, SHADE_CLOSE_MS = 150;
static constexpr uint32_t ARROW_BLINK_MS = 500, ARROW_TURNED_MS = 500;
static constexpr uint32_t ALERT_FLASH_MS = 500;  ///< on, and the same time off

// ---------------- Following a finger ----------------

static constexpr float DRAG_LIMIT = 0.3f;       ///< share of the way past the end
static constexpr float DRAG_FLICK = 0.3f;       ///< px/ms: from this speed on, the direction decides and not the way

// ---------------- Colours ----------------

/// The light theme instead of the dark one. Used by everything that is made from then on.
inline bool light = false;

inline lv_color_t bg() { return lv_color_hex(light ? 0xF4F5F7 : 0x000000); }
inline lv_color_t surface() { return lv_color_hex(light ? 0xD9DDE3 : 0x24282D); }
inline lv_color_t raised() { return lv_color_hex(light ? 0xBCC3CC : 0x3A4047); }
inline lv_color_t text() { return lv_color_hex(light ? 0x101317 : 0xFFFFFF); }
inline lv_color_t muted() { return lv_color_hex(light ? 0x48505A : 0xB4BAC2); }
inline lv_color_t black() { return lv_color_hex(0x000000); }

static constexpr int HUE_DANGER = 0;
static constexpr int HUE_SYSTEM = 210;
static constexpr int HUE_LIGHT = 45;
static constexpr int HUE_CHARGED = 150;

/// The background with a share of a colour in it
inline lv_color_t tint(lv_color_t color, float share) { return lv_color_mix(color, bg(), std::lround(share * 255)); }

/// Colour of light, from warm (0) to cool (1)
inline lv_color_t warm_cool(float level) {
  static constexpr uint8_t STOPS[3][3] = {{255, 160, 64}, {255, 240, 225}, {120, 180, 255}};
  const float t = std::fmin(level * 2, 1.999f);
  const uint8_t *a = STOPS[static_cast<int>(t)], *b = STOPS[static_cast<int>(t) + 1];
  const float f = t - static_cast<int>(t);
  auto mix = [&](int i) { return static_cast<uint8_t>(std::lround(a[i] + (b[i] - a[i]) * f)); };
  return lv_color_make(mix(0), mix(1), mix(2));
}

}  // namespace style

/// The shades of one hue. Parts only get the hue.
struct Palette {
  lv_color_t line;    ///< icons and lines
  lv_color_t active;  ///< large areas that are on
  lv_color_t ink;     ///< text and icons on `active`
  lv_color_t inactive, track;
  lv_color_t level;  ///< the filled part of a slider in a panel

  explicit Palette(int hue = HUE_NONE) {
    if (hue < 0) {
      this->line = this->active = style::text();
      this->ink = style::bg();
      this->inactive = style::surface();
      this->track = style::raised();
      this->level = lv_color_hex(style::light ? 0xA3ACB7 : 0x5A626C);
      return;
    }
    // Finding the colours takes long, and a picture needs the same few again and again
    static std::array<std::pair<int, Palette>, 16> known;  // the key is never 0, so that it starts without any
    static size_t oldest = 0;
    const int wanted = style::light ? -hue - 1 : hue + 1;
    for (const auto &[key, palette] : known) {
      if (key == wanted) {
        *this = palette;
        return;
      }
    }
    this->find_(hue);
    known[oldest++ % known.size()] = {wanted, *this};
  }

  /// Without lines, neighbours on a panel take turns with these two backgrounds instead of `inactive`
  static lv_color_t shade(int hue, bool light) {
    if (hue < 0)
      return style::light ? lv_color_hex(light ? 0xE2E5EA : 0xCDD3DA) : lv_color_hex(light ? 0x30363C : 0x1C2024);
    const float l = light ? 0.20f : 0.12f;
    return hsl(hue, 0.55f, style::light ? 1 - l : l);
  }

  /// The background of an option: `share` is OPTION_CURRENT or OPTION_LOW. Cards that can only be read are like the
  /// current option.
  static lv_color_t option(int hue, float share = style::OPTION_CURRENT) {
    return style::tint(hue < 0 ? style::muted() : Palette(hue).active, share);
  }

  static lv_color_t hsl(int hue, float s, float l) {
    const float a = s * std::fmin(l, 1 - l);
    auto channel = [&](int n) {
      const float k = std::fmod(n + hue / 30.0f, 12.0f);
      return static_cast<uint8_t>(std::lround(255 * (l - a * std::fmax(-1, std::fmin(std::fmin(k - 3, 9 - k), 1)))));
    };
    return lv_color_make(channel(0), channel(8), channel(4));
  }
  static float luminance(lv_color_t color) {
    auto linear = [](uint8_t value) {
      const float c = value / 255.0f;
      return c <= 0.04045f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f);
    };
    return 0.2126f * linear(color.red) + 0.7152f * linear(color.green) + 0.0722f * linear(color.blue);
  }

 private:
  void find_(int hue) {
    this->ink = style::black();
    this->inactive = hsl(hue, 0.55f, style::light ? 0.84f : 0.15f);
    this->track = hsl(hue, 0.45f, style::light ? 0.72f : 0.27f);
    // Lighter until the contrast with black is at least 7:1, so that blue and purple can be read
    for (float l = 0.55f; l < 1.0f; l += 0.005f) {
      this->active = hsl(hue, 0.95f, l);
      if ((luminance(this->active) + 0.05f) / 0.05f >= 7.0f)
        break;
    }
    this->line = this->active;
    if (style::light) {
      // Darker until the contrast with the background is at least 3:1, and lighter for black text on the filled part
      for (float l = 0.55f; l > 0; l -= 0.005f) {
        this->line = hsl(hue, 0.95f, l);
        if ((luminance(style::bg()) + 0.05f) / (luminance(this->line) + 0.05f) >= 3.0f)
          break;
      }
      for (float l = 0.6f; l < 1.0f; l += 0.005f) {
        this->level = hsl(hue, 0.8f, l);
        if ((luminance(this->level) + 0.05f) / (luminance(style::text()) + 0.05f) >= 5.0f)
          break;
      }
      return;
    }
    // Darker until the contrast with white text is at least 5:1
    for (float l = 0.4f; l > 0; l -= 1 / 300.0f) {
      this->level = hsl(hue, 0.8f, l);
      if (1.05f / (luminance(this->level) + 0.05f) >= 5.0f)
        break;
    }
  }
};

/// The hue as it is, not made lighter to be readable
inline lv_color_t color_of_hue(float hue) { return Palette::hsl(std::lround(hue), 1.0f, 0.55f); }

}  // namespace esphome::knob_ui
