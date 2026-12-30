"""Draws every device screen as an SVG on the 360 x 360 design canvas.

Text is converted to outlines, so the drawings look the same on every computer.
Only shapes that LVGL can draw are used: arcs, circles, rounded rectangles, labels and icons.

    pip install fonttools
    python build.py                  draws everything and updates the documents
    python build.py --out <folder>   draws into another folder, to compare versions with preview.py

The first run downloads the fonts, Barlow and Noto Sans TC from github.com/google/fonts (OFL), and the
icons, the npm package @mdi/svg 7.4.47 (Apache 2.0), into .assets next to this file.
"""
import argparse
import colorsys
import math
import os
import re
import tarfile
import urllib.request
from functools import lru_cache
from pathlib import Path, PurePosixPath
from xml.sax.saxutils import quoteattr

from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont

OUT = Path(__file__).resolve().parent.parent
C = 180  # centre of the canvas

# ---------------------------------------------------------------- tokens

THEMES = {
    "dark": dict(bg="#000000", surface="#24282d", raised="#3a4047", text="#ffffff", muted="#b4bac2"),
    "light": dict(bg="#f4f5f7", surface="#d9dde3", raised="#bcc3cc", text="#101317", muted="#48505a"),
}
T = THEMES["dark"]

# Text sizes. Chinese only uses S and M, because each size needs its own Chinese font.
S, M, L, XL = 24, 40, 64, 96

# Example hues. Users pick the hue; the shades below are derived from it.
LIGHT, CLIMATE, SCENE, FAN, SENSOR, HOME, DANGER = 45, 200, 280, 150, 175, 210, 0
NONE = None  # "no colour"

# Style: hard edges. Bars have square ends, blocks run to the edge of the screen or of the ring,
# and neighbours are separated by a thin line. No rounded bars, round thumbs or pills.
LINE = 2  # px, everywhere

# Panel ring and full-screen ring: outer radius, width
RING_R, RING_W = 180, 66
ARC_R, ARC_W = 180, 34
INNER_R = ARC_R - ARC_W - LINE  # blocks inside the full-screen ring end here
# The full-screen ring fills everything the button at the bottom (150 to 210) leaves free.
ARC_START, ARC_SWEEP = 210, 300

# The middle of a full-screen UI is black, only the items of a wheel have colours. These are the shares
# of the vivid colour in them: its neighbours, and the current item.
ITEM_LOW, ITEM_CURRENT = 0.08, 0.30


def luminance(rgb):
    f = [c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4 for c in rgb]
    return 0.2126 * f[0] + 0.7152 * f[1] + 0.0722 * f[2]


def hexa(rgb):
    return "#" + "".join(f"{round(c * 255):02x}" for c in rgb)


def active(hue):
    """The hue as a vivid colour, made lighter (dark theme) or darker (light theme) until it is
    readable: contrast of at least 7 on black, or 3 on the light background."""
    if hue is NONE:
        return T["text"]
    light = T is THEMES["light"]
    bg = luminance([int(T["bg"][i : i + 2], 16) / 255 for i in (1, 3, 5)])
    for step in range(100):
        rgb = colorsys.hls_to_rgb(hue / 360, 0.55 + (-1 if light else 1) * step / 200, 0.95)
        a, b = sorted((luminance(rgb) + 0.05, bg + 0.05))
        if b / a >= (3 if light else 7):
            return hexa(rgb)


def fill(hue):
    """Large areas with black text on them. The light theme keeps these vivid, because the darker
    shade that lines and icons need would look muddy."""
    if T is THEMES["dark"] or hue is NONE:
        return active(hue)
    for step in range(100):
        rgb = colorsys.hls_to_rgb(hue / 360, 0.55 + step / 200, 0.95)
        if (luminance(rgb) + 0.05) / 0.05 >= 7:
            return hexa(rgb)


def inactive(hue):
    if hue is NONE:
        return T["surface"]
    light = T is THEMES["light"]
    return hexa(colorsys.hls_to_rgb(hue / 360, 0.84 if light else 0.15, 0.55))


def level_fill(hue):
    """The filled part of a slider in a panel: between inactive and active, so that a full slider
    does not look like a switch that is on. Text on it keeps a contrast of at least 5."""
    light = T is THEMES["light"]
    ink = luminance([int(T["text"][i : i + 2], 16) / 255 for i in (1, 3, 5)]) + 0.05
    for step in range(100):
        rgb = colorsys.hls_to_rgb(hue / 360, 0.6 + step / 200 if light else 0.4 - step / 300, 0.8)
        a, b = sorted((luminance(rgb) + 0.05, ink))
        if b / a >= 5:
            return hexa(rgb)


def track(hue):
    if hue is NONE:
        return T["raised"]
    light = T is THEMES["light"]
    return hexa(colorsys.hls_to_rgb(hue / 360, 0.72 if light else 0.27, 0.45))


def tint(color, share):
    """The background with a share of a vivid colour in it."""
    pairs = [(int(T["bg"][i : i + 2], 16), int(color[i : i + 2], 16)) for i in (1, 3, 5)]
    return hexa([(a + (b - a) * share) / 255 for a, b in pairs])


def item_color(hue, share):
    return tint(T["muted"] if hue is NONE else fill(hue), share)


ON_ACTIVE = "#000000"  # text and icons on an active colour


# ---------------------------------------------------------------- shapes


def polar(angle, r):
    a = math.radians(angle)
    return C + r * math.sin(a), C - r * math.cos(a)


def circle(x, y, r, fill="none", stroke=None, width=0, opacity=None):
    s = f' stroke="{stroke}" stroke-width="{width}"' if stroke else ""
    o = f' opacity="{opacity}"' if opacity else ""
    return f'<circle cx="{x:g}" cy="{y:g}" r="{r:g}" fill="{fill}"{s}{o}/>'


def rect(x, y, w, h, fill):
    return f'<rect x="{x - w / 2:g}" y="{y - h / 2:g}" width="{w:g}" height="{h:g}" fill="{fill}"/>'


def band(top, bottom, r, color):
    """A block that runs from one side of a circle with radius r to the other."""
    a, b = (math.sqrt(max(r * r - (y - C) ** 2, 0)) for y in (top, bottom))
    return (
        f'<path d="M{C - a:.1f} {top:g}H{C + a:.1f}A{r:g} {r:g} 0 0 1 {C + b:.1f} {bottom:g}'
        f'H{C - b:.1f}A{r:g} {r:g} 0 0 1 {C - a:.1f} {top:g}Z" fill="{color}"/>'
    )


def arc(start, end, outer, width, color):
    """Same as lv_arc: start and end in degrees, clockwise from the top."""
    if end - start >= 360:
        return circle(C, C, outer - width / 2, stroke=color, width=width)
    r = outer - width / 2
    x0, y0 = polar(start, r)
    x1, y1 = polar(end, r)
    big = int(end - start > 180)
    return (
        f'<path d="M{x0:.1f} {y0:.1f}A{r:g} {r:g} 0 {big} 1 {x1:.1f} {y1:.1f}" '
        f'fill="none" stroke="{color}" stroke-width="{width:g}"/>'
    )


def block(start, end, outer, width, color, line_start=LINE / 2, line_end=LINE / 2):
    """A part of a ring whose ends leave room for a line of the same width everywhere. The lines are how
    many px of it are on this side of start and end. Below 0 the block is larger."""
    inner = outer - width
    big = int(end - start > 180)

    def at(angle, r, px):
        return "{:.1f} {:.1f}".format(*polar(angle + math.degrees(math.asin(px / r)), r))

    return (
        f'<path d="M{at(start, outer, line_start)}A{outer:g} {outer:g} 0 {big} 1 {at(end, outer, -line_end)}'
        f'L{at(end, inner, -line_end)}A{inner:g} {inner:g} 0 {big} 0 {at(start, inner, line_start)}Z" fill="{color}"/>'
    )


def outline(start, end, outer, width, color, line):
    ro, ri = outer - line / 2, outer - width + line / 2
    (a, b), (c, d), (e, f), (g, h) = polar(start, ro), polar(end, ro), polar(end, ri), polar(start, ri)
    big = int(end - start > 180)
    return (
        f'<path d="M{a:.1f} {b:.1f}A{ro:g} {ro:g} 0 {big} 1 {c:.1f} {d:.1f}L{e:.1f} {f:.1f}'
        f'A{ri:g} {ri:g} 0 {big} 0 {g:.1f} {h:.1f}Z" fill="none" stroke="{color}" '
        f'stroke-width="{line}" stroke-linejoin="round"/>'
    )


class Fonts:
    def load(self, folder):
        cjk = TTFont(next(Path(folder).glob("NotoSansTC*.ttf")))
        self.faces = [
            TTFont(Path(folder) / "Barlow-SemiBold.ttf"),
            instantiateVariableFont(cjk, {"wght": 600}),
        ]
        self.sets = [(f, f.getBestCmap(), f.getGlyphSet(), f["head"].unitsPerEm) for f in self.faces]

    @lru_cache(None)
    def find(self, char):
        for face in self.sets:
            if ord(char) in face[1]:
                return face
        raise ValueError(f"no glyph for {char!r}")


FONTS = Fonts()


def text_width(s, size):
    return sum(f[2][f[1][ord(c)]].width * size / f[3] for c, f in ((c, FONTS.find(c)) for c in s))


def text(x, y, s, size, color, anchor="middle"):
    """y is the visual middle of the line."""
    x -= {"start": 0, "middle": 0.5, "end": 1}[anchor] * text_width(s, size)
    base = y + 0.355 * size
    path = ""
    for c in s:
        _, cmap, glyphs, upm = FONTS.find(c)
        k = size / upm
        glyph = glyphs[cmap[ord(c)]]
        pen = SVGPathPen(glyphs, ntos=lambda v: f"{v:.1f}".removesuffix(".0"))
        glyph.draw(TransformPen(pen, (k, 0, 0, -k, x, base)))
        path += pen.getCommands()
        x += glyph.width * k
    return f'<path d="{path}" fill="{color}"/>'


def number_width(value, unit, size):
    return text_width(value, size) + size * 0.06 + text_width(unit, M if size >= XL else S)


def number(x, y, value, unit, size, color, unit_color=None, anchor="middle"):
    """A large value with its unit on the same baseline, placed together."""
    if not unit:
        return text(x, y, value, size, color, anchor)
    small = M if size >= XL else S
    left = x - (number_width(value, unit, size) / 2 if anchor == "middle" else 0)
    dy = 0.355 * (size - small)
    if unit.startswith("°"):
        dy = -dy  # degrees sit at the top
    return text(left, y, value, size, color, "start") + text(
        left + text_width(value, size) + size * 0.06, y + dy, unit, small, unit_color or T["muted"], "start"
    )


def fit(s, size, width):
    """Cuts a name that is too long."""
    if text_width(s, size) <= width:
        return s
    while text_width(s + "…", size) > width:
        s = s[:-1]
    return s + "…"


ICONS = Path()


@lru_cache(None)
def icon_path(name):
    return re.search(r' d="([^"]+)"', (ICONS / f"{name}.svg").read_text()).group(1)


def icon(x, y, name, size, color, outline=None):
    """outline: the colour of a 6 px edge around the icon, for an icon that lies on several colours."""
    k = size / 24
    edge = f' stroke="{outline}" stroke-width="{12 / k:.3g}" paint-order="stroke"' if outline else ""
    return f'<path transform="translate({x - size / 2:.1f} {y - size / 2:.1f}) scale({k:.4g})" d="{icon_path(name)}" fill="{color}"{edge}/>'


def faded(content, opacity):
    return f'<g opacity="{opacity}">{content}</g>'


# ---------------------------------------------------------------- hardware test
#
# The screens of the hardware test, as components/knob_remote/ui.cpp draws them. They only use colours
# and sizes of the design, not its shared patterns.

TEST_URL = "knobremote.local"
LEDS = 12


def test_screen(title, content):
    return content + text(C, 82, title, S, T["muted"]) + text(C, 272, TEST_URL, S, T["muted"])


def test_ring():
    return arc(0, 360, ARC_R, ARC_W, track(HOME))


def test_number(value):
    return text(C, 162, value, XL, T["text"])


def test_sides(left, right):
    return text(C - 60, 236, f"左 {left}", S, T["text"]) + text(C + 60, 236, f"右 {right}", S, T["text"])


def test_pointer(angle):
    return arc(angle - 5, angle + 5, ARC_R, 46 + LINE, T["bg"]) + arc(angle - 4, angle + 4, ARC_R, 46, T["text"])


def test_knob():
    return test_screen("旋鈕", test_ring() + test_pointer(48) + test_number("4") + test_sides(2, 6))


def test_touch():
    return test_screen("觸控", text(C, C, "按住", S, T["text"]) + circle(236, 132, 20, active(HOME)))


def test_message(title, message):
    return test_screen(title, text(C, C, message, S, T["text"]))


def test_microphone():
    meters = arc(190, 350, ARC_R, ARC_W, track(HOME)) + arc(10, 170, ARC_R, ARC_W, track(HOME))
    meters += arc(190, 286, ARC_R, ARC_W, active(HOME)) + arc(90, 170, ARC_R, ARC_W, active(HOME))
    return test_screen("麥克風", meters + test_number("-36") + test_sides(-36, -45))


def test_lights(colors, content):
    leds = "".join(circle(*polar(i * 360 / LEDS, 158), 15, color) for i, color in enumerate(colors))
    return test_screen("燈環", leds + content)


def one_light(at):
    return ["#ffffff" if i == at else track(HOME) for i in range(LEDS)]


def test_battery():
    return test_screen("電池", test_ring() + arc(0, 60 * 3.59, ARC_R, ARC_W, active(HOME)) + test_number("3.87") + text(C, 236, "約 60%", S, T["text"]))


def test_fps():
    return rect(C, 272, text_width("60 fps", S), 28, T["bg"]) + text(C, 272, "60 fps", S, T["text"])


def test_indicator():
    return test_ring() + test_pointer(96) + test_number("96") + test_fps()


def test_bar(sideways):
    return (rect(90, C, 36, 360, T["text"]) if sideways else rect(C, 90, 360, 36, T["text"])) + test_fps()


def test_checker():
    return "".join(rect(x * 20 + 10, y * 20 + 10, 20, 20, "#ffffff") for y in range(18) for x in range(y % 2, 18, 2))


def test_lines():
    rows = "".join(f"M0 {y}h360v1H0z" for y in range(0, C, 2))
    return f'<path d="{rows}{"".join(f"M{x} {C}h1v{C}h-1z" for x in range(0, 360, 2))}" fill="#ffffff"/>'


def test_gradient():
    out = ""
    for band_at, color in enumerate(("#ff0000", "#00ff00", "#0000ff", "#ffffff")):
        out += (
            f'<linearGradient id="gradient-{band_at}"><stop offset="0" stop-color="#000000"/><stop offset="1" stop-color="{color}"/></linearGradient>'
            f'<rect x="0" y="{band_at * 90}" width="360" height="90" fill="url(#gradient-{band_at})"/>'
        )
    return out


# ---------------------------------------------------------------- shared patterns
#
# Every full-screen UI has an outer ring, a middle and a bottom. The ring and the bottom come from
# the patterns below, so a change here changes every screen that uses the pattern. The documents in
# ui-library/ describe them. The names in quotes are also the names to use in the firmware.

CURRENT = None  # the screen being drawn
USES = {}  # screen: the patterns it uses, in the order of drawing


def pattern(name):
    """Marks a function as a shared pattern and records which screens use it."""

    def wrap(draw):
        def draw_and_record(*args, **options):
            if CURRENT and name not in USES.setdefault(CURRENT, []):
                USES[CURRENT].append(name)
            return draw(*args, **options)

        return draw_and_record

    return wrap


SHIFT = 0  # how far the ring is outside its place, while it enters or leaves
ENTER_MS, ENTER_FROM = 150, 50


def ring_arc(start, end, width, color):
    return arc(start, end, ARC_R + SHIFT, width, color)


def disc(color):
    """The middle of a full-screen UI, with the line around it."""
    return circle(C, C, INNER_R, color)


ONLY = None  # draws one part of a full-screen UI: "ring", "middle" or "bottom"


@pattern("container-overlay")
def overlay(ring, content, bottom, check=""):
    """Puts a full-screen UI together. ring: what is behind the middle, and what is in front of it."""
    behind, front = ring
    if ONLY:
        return {"ring": behind + disc(T["bg"]) + front, "middle": disc(T["bg"]) + content + check, "bottom": bottom}[ONLY]
    return behind + disc(T["bg"]) + front + content + check + (moved(bottom, 0, SHIFT * 1.5) if SHIFT else bottom)


def moved(content, x, y=0):
    return f'<g transform="translate({x:.1f} {y:.1f})">{content}</g>'


def pointer(level, limit=False, pad=0):
    """A wide straight block across the ring that reaches into the middle. Turning the knob moves it.
    It flashes red when the knob is turned past the end."""
    angle = min(max(ARC_START + pad + (ARC_SWEEP - 2 * pad) * level, ARC_START + 4), ARC_START + ARC_SWEEP - 4)
    color = active(DANGER) if limit else T["text"]
    return ring_arc(angle - 5, angle + 5, 46 + LINE, T["bg"]) + ring_arc(angle - 4, angle + 4, 46, color)


@pattern("ring-level")
def ring_level(level, hue, before=None, limit=False):
    out = ring_arc(ARC_START, ARC_START + ARC_SWEEP, ARC_W, track(hue))
    out += ring_arc(ARC_START, ARC_START + ARC_SWEEP * level, ARC_W, active(hue))
    if before is not None:  # the value the device still has, while a change is not applied
        at = ARC_START + ARC_SWEEP * before
        out += ring_arc(at - 1.2, at + 1.2, ARC_W, T["bg"])
    return out, pointer(level, limit)


@pattern("ring-spectrum")
def ring_spectrum(shades, level, limit=False):
    size, stop = ARC_SWEEP / len(shades), ARC_START + ARC_SWEEP
    out = "".join(
        ring_arc(ARC_START + i * size, min(ARC_START + (i + 1) * size + 0.4, stop), ARC_W, shade)
        for i, shade in enumerate(shades)
    )
    return out, pointer(level, limit)


@pattern("ring-ticks")
def ring_ticks(count, at, major, hue, limit=False):
    """One tick per value. Every major-th tick is longer and brighter."""
    out, pad = "", 5
    half = 1.6 if count <= 31 else 0.8
    for i in range(count):
        angle = ARC_START + pad + (ARC_SWEEP - 2 * pad) * i / (count - 1)
        big = i % major == 0
        if i != at:
            out += ring_arc(angle - half, angle + half, ARC_W if big else 18, active(hue) if big else track(hue))
    return out, pointer(at / (count - 1), limit, pad)


PAGES_SHOWN, PAGES_AHEAD = 10, 2


def page_first(at, count):
    """The first page that has a tick, after turning from the first page to this one. The ticks start
    to move when only PAGES_AHEAD ticks are left after the current one."""
    return max(0, min(at - (PAGES_SHOWN - 1 - PAGES_AHEAD), count - PAGES_SHOWN))


# Where the row of ticks is: the angle of its middle, and the direction of the next page. Left to
# right at the top and the bottom, downwards at the sides.
PAGE_PLACES = {"top": (0, 1), "right": (90, 1), "bottom": (180, -1), "left": (270, -1)}
# Degrees between two ticks, then length and half the width in degrees of the others and of the current one
PAGE_LARGE, PAGE_MEDIUM = (11, 20, 2.2, 40, 4), (9, 18, 1.6, 32, 3)
# Small ones for Home and the panels of a page, and for the days of the weather at the edge of the card
PAGE_SMALL, PAGE_CARD = (9, 10, 1.6, 16, 3), (10, 8, 1.6, 16, 3)


@pattern("ring-page")
def ring_page(pages, at, place="bottom", size=PAGE_MEDIUM, radius=ARC_R, first=None, limit=False):
    """One tick per page, option or day. The current one is longer and brighter.
    pages: how many there are, or the hue of each one. Without hues the ticks are white and grey.
    at and first are fractions during a change. A tick that has no place left moves out over the edge."""
    hues = None if isinstance(pages, int) else pages
    count = len(hues) if hues else pages
    first = page_first(at, count) if first is None else first
    last = min(count, PAGES_SHOWN) - 1
    (middle, direction), (step, short, thin, long, thick) = PAGE_PLACES[place], size
    out = ""
    for i in range(count):
        spot, near = i - first, max(0, 1 - abs(i - at))
        away = max(0, -spot, spot - last)
        if away >= 1:
            continue
        angle, half = middle + direction * (spot - last / 2) * step, thin + (thick - thin) * near
        color = tint(active(hues[i]), 0.6 + 0.4 * near) if hues else T["text"] if near > 0.5 else T["muted"]
        if limit and near == 1:
            color = active(DANGER)
        out += arc(angle - half, angle + half, radius + away * 26, short + (long - short) * near, color)
    return out


@pattern("ring-spin-direction")
def ring_spin_direction(hue, turned=0):
    """turned: -1 for one step to the left, 1 for one step to the right."""
    r = ARC_R + SHIFT
    left = block(ARC_START, 360, r, ARC_W, active(hue) if turned < 0 else track(hue))
    return left + block(360, ARC_START + ARC_SWEEP, r, ARC_W, active(hue) if turned > 0 else track(hue)), ""


@pattern("ring-trigger")
def ring_trigger(hue, light=0):
    """A thin ring while waiting. After the trigger the whole ring lights up and fades out. Nothing moves,
    because the screen does not show that well. light: 1 is fully lit."""
    out = ring_arc(0, 360, 16, track(hue))
    return out + (faded(ring_arc(0, 360, ARC_W, active(hue)), light) if light else "")


@pattern("ring-progress")
def ring_progress(level, hue):
    """Has no pointer, because the knob does not change it."""
    out = ring_arc(ARC_START, ARC_START + ARC_SWEEP, ARC_W, track(hue))
    return out + ring_arc(ARC_START, ARC_START + ARC_SWEEP * level, ARC_W, active(hue)), ""


WAIT_BARS, WAIT_TAIL, WAIT_LOW, WAIT_HIGH, WAIT_MS = 36, 8, 14, 30, 2400


def wait_height(bar, turn):
    """The tallest bar leads and the ones behind it get shorter. The next one rises within one step."""
    behind = (turn * WAIT_BARS - bar) % WAIT_BARS
    rise = behind - (WAIT_BARS - 1)
    return WAIT_LOW + (WAIT_HIGH - WAIT_LOW) * (rise if rise > 0 else max(0, 1 - behind / WAIT_TAIL))


def wait_color(height, hue):
    return active(hue) if height > (WAIT_LOW + WAIT_HIGH) / 2 else track(hue)


@pattern("ring-waiting")
def ring_waiting(hue, turn=0, animated=False):
    out = ""
    for i in range(WAIT_BARS):
        h = wait_height(i, turn)
        out += f'<rect x="{C - 6}" y="{C - ARC_R - SHIFT}" width="12" height="{h:.1f}" fill="{wait_color(h, hue)}" '
        out += f'transform="rotate({360 * i / WAIT_BARS:g} {C} {C})"'
        if animated:
            heights = [wait_height(i, k / WAIT_BARS) for k in range(WAIT_BARS + 1)]
            for name, values, mode in (
                ("height", [f"{h:.1f}" for h in heights], "linear"),
                ("fill", [wait_color(h, hue) for h in heights], "discrete"),
            ):
                out += ">" if name == "height" else ""
                out += f'<animate attributeName="{name}" values="{";".join(values)}" calcMode="{mode}" dur="{WAIT_MS / 1000:g}s" repeatCount="indefinite"/>'
            out += "</rect>"
        else:
            out += "/>"
    return out


@pattern("ring-alert")
def ring_alert(hue, lit=True):
    """60 ticks like a clock. All of them flash together."""
    color = active(hue) if lit else track(hue)
    return "".join(ring_arc(i * 6 - 1.2, i * 6 + 1.2, 20 if i % 5 else ARC_W, color) for i in range(60))


@pattern("ring-bottom-button")
def button_block(content, color=None):
    """The one button at the bottom. It has the shape and place of the panel's back button."""
    edge = LINE / 2
    around = block(150, 210, RING_R, RING_W + LINE, T["bg"], -edge, -edge)
    return around + block(150, 210, RING_R, RING_W, color or T["raised"]) + content


def text_button(label):
    return button_block(text(C, C + 146, label, S, T["text"]))


def icon_button(name, hue=None):
    """hue: fills the button, for an action that has not started yet."""
    return button_block(icon(C, C + 146, name, 48, ON_ACTIVE if hue else T["text"]), fill(hue) if hue else None)


def play_button(running, hue):
    return icon_button("pause") if running else icon_button("play", hue)


def home_button(y=146, size=36):
    return button_block(icon(C, C + y, "home-variant", size, T["text"]), T["surface"])


def panel_bottom(panels, shown):
    """The button of a panel, with ring-page over its lower edge if the page has several panels."""
    return home_button() if panels == 1 else home_button(135, 32) + ring_page(panels, shown, size=PAGE_SMALL)


def bottom(applied):
    return text_button("OK" if applied else "返回")


CHECK_X, CHECK_Y = 266, 246


@pattern("middle-check")
def check_mark(outline=None):
    """It only says what a tap in the middle does, so it has no block of its own. It only appears after
    the value has changed."""
    return icon(CHECK_X, CHECK_Y, "check-bold", 60, T["text"], outline)


@pattern("middle-value")
def middle_value(title, value, unit=None):
    return text(C, 84, title, S, T["text"]) + number(C, 170, value, unit, XL, T["text"], T["text"])


@pattern("middle-icon")
def middle_icon(icon_name, label, color, label_color, y=128, label_y=208, size=96):
    return icon(C, y, icon_name, size, color) + text(C, label_y, label, M, label_color)


COLOR_R = 106


@pattern("middle-color")
def middle_color(title, color):
    """The chosen colour is a disc, small enough to leave room for the title above it."""
    return text(C, 56, title, S, T["text"]) + circle(C, C, COLOR_R, color)


@pattern("middle-status")
def status(hue, icon_name, label):
    """The middle of a screen that tells what the device is doing. Red needs attention, blue is under
    way. It has the size of the centre of a panel, and one line of text."""
    out = circle(C, C, CENTER_R + LINE, T["bg"]) + circle(C, C, CENTER_R, fill(hue))
    return out + icon(C, 146, icon_name, 72, ON_ACTIVE) + text(C, 216, label, M, ON_ACTIVE)


@pattern("container-overlay")
def backdrop(color=None):
    """A full-screen UI whose middle reaches the edge of the screen."""
    return circle(C, C, 180, color or T["bg"])


# ---------------------------------------------------------------- Home


@pattern("container-info-card")
def card_content(name, icon_name, hue, value, unit, sub, on=True, left=False):
    """The content is centred as one group, however many lines it has. The icon is above it or at its left."""
    size = XL if unit else M
    # Per line: visible height, space above it, and what it draws around its middle
    rows = [] if left else [(56, 0, lambda y: icon(C, y, icon_name, 56, active(hue) if on else T["text"]))]
    x, anchor = C, "middle"
    if left:
        wide = max(number_width(value, unit, size) if unit else text_width(value, size), text_width(name, S), text_width(sub or "", S))
        x, anchor = C - (72 + 18 + wide) / 2 + 90, "start"
    rows.append((22, 14, lambda y: text(x, y, name, S, T["muted"], anchor)))
    rows.append((size * 0.72, 20 if unit else 18, lambda y: number(x, y, value, unit, size, T["text"], anchor=anchor)))
    if sub:
        rows.append((20, 24, lambda y: text(x, y, sub, S, T["muted"], anchor)))
    y = C - (sum(h + gap for h, gap, _ in rows) - rows[0][1]) / 2 - rows[0][1]
    out = icon(x - 54, C, icon_name, 72, active(hue) if on else T["text"]) if left else ""
    for h, gap, draw in rows:
        out += draw(y + gap + h / 2)
        y += gap + h
    return out


def info_card(name, icon_name, hue, value, unit, sub, page, on=True, left=False):
    """The background is the dark shade of the page's colour, on or off."""
    content = card_content(name, icon_name, hue, value, unit, sub, on, left)
    return circle(C, C, 180, inactive(hue)) + content + ring_page(6, page, size=PAGE_SMALL)


CARD_A = ("臥室燈", "lightbulb-on", LIGHT, "80", "%", "4000 K")
CARD_B = ("冷氣", "snowflake", CLIMATE, "26", "°C", "目前 27.5°")
CARD_OFF = ("臥室燈", "lightbulb-off", LIGHT, "關閉", None, None)
CARD_SCENE = ("情境", "movie-open", SCENE, "電影模式", None, None)

# Switching info cards. The line between the two backgrounds leans by SLANT px on each side of its middle and
# arrives after the content does. The cards are closer to each other than the screen is wide, so they fade on the way.
SWITCH_MS, SWITCH_BACKGROUND_MS, SLANT, SWITCH_STEP = 300, 600, 60, 200


def slanted_background(color):
    """Everything to the left of the line, for a line whose middle is at x = 0."""
    return f'<path d="M-520 0H{SLANT}L{-SLANT} 360H-520Z" fill="{color}"/>'


def ease_out(t):
    return 1 - (1 - min(t, 1)) ** 3


def slide(ms, colors, contents):
    """One moment of the change from one coloured background and its content to the next one."""
    line = 360 + SLANT - (360 + 2 * SLANT) * ease_out(ms / SWITCH_BACKGROUND_MS)
    t = ease_out(ms / SWITCH_MS)
    out = circle(C, C, 180, colors[1]) + moved(slanted_background(colors[0]), line)
    if t < 1:
        out += moved(faded(contents[0], 1 - t) if t else contents[0], -SWITCH_STEP * t)
    return out + (moved(faded(contents[1], t) if t < 1 else contents[1], SWITCH_STEP * (1 - t)) if t else "")


def switch_frame(ms):
    colors = inactive(CARD_A[2]), inactive(CARD_B[2])
    return slide(ms, colors, (card_content(*CARD_A), card_content(*CARD_B))) + ring_page(6, int(ms > 0), size=PAGE_SMALL)


def switch_animated():
    """Real speed: hold the first card, switch, hold the second card, switch back."""
    total, hold = 3600, 1200

    def animated(attribute, values, ms):
        a, b = values
        times = [0, hold, hold + ms, 2 * hold + SWITCH_MS, 2 * hold + SWITCH_MS + ms, total]
        keys = ";".join(f"{t / total:.4f}" for t in times)
        splines = ";".join(["0 0 1 1", "0.22 0.61 0.36 1"] * 2 + ["0 0 1 1"])
        return (
            f'{attribute} values="{a};{a};{b};{b};{a};{a}" keyTimes="{keys}" calcMode="spline" keySplines="{splines}" '
            f'dur="{total / 1000:g}s" repeatCount="indefinite"/>'
        )

    def slide(content, a, b, ms):
        move = animated('<animateTransform attributeName="transform" type="translate"', (a, b), ms)
        return f'<g transform="translate({a})">{content}{move}</g>'

    def card(content, a, b):
        """Fades while it is not in the middle."""
        near = int(a == 0), int(b == 0)
        fade = animated('<animate attributeName="opacity"', near, SWITCH_MS)
        return slide(f'<g opacity="{near[0]}">{content}{fade}</g>', a, b, SWITCH_MS)

    def shown(content, a, b):
        return (
            f'<g opacity="{a}">{content}<animate attributeName="opacity" values="{a};{b};{a}" calcMode="discrete" '
            f'keyTimes="0;{hold / total:g};{(2 * hold + SWITCH_MS) / total:g}" dur="{total / 1000:g}s" repeatCount="indefinite"/></g>'
        )

    out = circle(C, C, 180, inactive(CARD_B[2]))
    out += slide(slanted_background(inactive(CARD_A[2])), 360 + SLANT, -SLANT, SWITCH_BACKGROUND_MS)
    out += card(card_content(*CARD_A), 0, -SWITCH_STEP) + card(card_content(*CARD_B), SWITCH_STEP, 0)
    return out + shown(ring_page(6, 0, size=PAGE_SMALL), 1, 0) + shown(ring_page(6, 1, size=PAGE_SMALL), 0, 1)


# ---------------------------------------------------------------- Panel


@pattern("panel-segment")
def segment(angle, width, hue, icon_name, value=None, level=None, on=False, swatch=None, current=False, steps=False, accent=None, lines=None):
    a, b = angle - width / 2, angle + width / 2
    fg = ON_ACTIVE if on else T["text"]
    out = block(a, b, RING_R, RING_W, fill(hue) if on else inactive(hue))
    r = RING_R - RING_W / 2
    if level is not None:
        at = a + (b - a) * level
        out += block(a, at, RING_R, RING_W, level_fill(hue), line_end=LINE / 2 if level == 1 else 0)
    x, y = polar(angle, r)
    if value and abs(math.cos(math.radians(angle))) <= 0.7 and text_width(value, S) > RING_W:
        value = None  # too long for the side of the ring, so only the icon is left
    color = accent or (fg if on or level is not None else active(hue))
    if lines:
        out += text(x, y - 15, lines[0], S, fg) + text(x, y + 15, lines[1], S, fg)
    elif steps:
        out += icon(x, y - 12, icon_name, 36, color) + icon(x, y + 19, "plus-minus-variant", 22, T["muted"])
    elif value is None and swatch is None:
        out += icon(x, y, icon_name, 36, color)
    elif abs(math.cos(math.radians(angle))) > 0.7 and swatch:
        out += icon(x - 18, y, icon_name, 32, color) + circle(x + 18, y, 11, swatch, "#ffffff", 3)
    elif abs(math.cos(math.radians(angle))) > 0.7:
        w = 32 + 6 + text_width(value, S)
        out += icon(x - w / 2 + 16, y, icon_name, 32, color) + text(x - w / 2 + 38, y, value, S, fg, "start")
    else:
        out += icon(x, y - 17, icon_name, 32, color)
        out += circle(x, y + 18, 11, swatch, "#ffffff", 3) if swatch else text(x, y + 17, value, S, fg)
    if current:
        out += outline(a + 0.4, b - 0.4, RING_R, RING_W, T["text"], 5)
    return out


CENTER_R = RING_R - RING_W - LINE
STEPS_SIGN = (C + 62, 120)  # at the upper right of the icon


@pattern("panel-center")
def center(hue, on, content, current=False):
    out = circle(C, C, CENTER_R, fill(hue) if on else inactive(hue))
    if current:
        out += circle(C, C, CENTER_R - 2.5, stroke=T["text"], width=5)
    return out + content


def center_label(hue, on, icon_name, label, current=False, accent=None):
    """The centre shows a large icon and one line: the name or the state, never both."""
    fg = ON_ACTIVE if on else T["text"]
    content = icon(C, 150, icon_name, 80, accent or (fg if on else active(hue))) + text(C, 222, fit(label, M, 180), M, fg)
    return center(hue, on, content, current)


def center_number(icon_name, value, unit, accent=None):
    """The same for a value with a unit."""
    return icon(C, 138, icon_name, 64, accent or T["text"]) + number(C, 206, value, unit, L, T["text"], T["text"])


@pattern("panel-layout")
def lights_panel(on=True, current=None):
    lv = (0.8, 0.35) if on else (None, None)
    return (
        segment(0, 100, LIGHT, "brightness-6", "80%" if on else "—", lv[0], current=current == 0)
        + segment(100, 100, LIGHT, "palette", swatch="#ff8a3d" if on else T["raised"], current=current == 3)
        + segment(260, 100, LIGHT, "thermometer", "4000" if on else "—", lv[1], current=current == 2)
        + home_button()
        + center_label(LIGHT, on, "lightbulb-on" if on else "lightbulb-off", "臥室燈", current == 1)
    )


def labelled_panel(names):
    """The same panel with every control set to show its name, or its state."""
    color = dict(value="顏色") if names else dict(swatch="#ff8a3d")
    return (
        segment(0, 100, LIGHT, "brightness-6", "亮度" if names else "80%", 0.8)
        + segment(100, 100, LIGHT, "palette", **color)
        + segment(260, 100, LIGHT, "thermometer", "色溫" if names else "4000", 0.35)
        + home_button()
        + center_label(LIGHT, True, "lightbulb-on", "臥室燈" if names else "開啟")
    )


@pattern("panel-layout")
def climate_panel():
    return (
        segment(0, 100, CLIMATE, "thermometer", "26°", 0.6)
        + segment(100, 100, CLIMATE, "fan", "自動")
        + segment(260, 100, CLIMATE, "snowflake", "冷氣", on=True)
        + home_button()
        + center(NONE, False, center_number("home-thermometer", "27.5", "°C"))
    )


@pattern("panel-layout")
def remote_panel(shown=0):
    # One button: the small plus-minus sign only says that the knob changes it step by step.
    return (
        segment(240, 60, LIGHT, "lightbulb-on")
        + segment(300, 60, LIGHT, "lightbulb-off")
        + segment(0, 60, LIGHT, "lightbulb-night")
        + segment(60, 60, LIGHT, "sync")
        + segment(120, 60, LIGHT, "thermometer", steps=True)
        + panel_bottom(2, shown)
        + center_label(LIGHT, False, "brightness-6", "亮度")
        + icon(*STEPS_SIGN, "plus-minus-variant", 28, T["muted"])
    )


# ---------------------------------------------------------------- full-screen UI


def slider(name, value, unit, level, hue, applied=True, before=None, ring=None, changed=True, limit=False):
    return overlay(ring or ring_level(level, hue, before, limit), middle_value(name, value, unit), bottom(applied), "" if applied or not changed else check_mark())


def brightness(name, percent, applied=True, before=None, changed=True):
    return slider(name, str(percent), "%", percent / 100, LIGHT, applied, before, None, changed)


def warm_cool(level):
    stops = [(255, 160, 64), (255, 240, 225), (120, 180, 255)]
    t = min(level * 2, 1.999)
    a, b = stops[int(t)], stops[int(t) + 1]
    return hexa([(p + (q - p) * (t - int(t))) / 255 for p, q in zip(a, b)])


WARM_COOL_SHADES = 60


def color_temperature(name, value, level):
    ring = ring_spectrum([warm_cool(i / (WARM_COOL_SHADES - 1)) for i in range(WARM_COOL_SHADES)], level)
    return slider(name, value, "K", level, LIGHT, ring=ring)


def color_screen(name, hue, applied=True, changed=True):
    # All hues from 0 to 360, squeezed into the ring.
    ring = ring_spectrum([hexa(colorsys.hls_to_rgb(h / 360, 0.55, 1)) for h in range(0, 361, 5)], hue / 360)
    here = hexa(colorsys.hls_to_rgb(hue / 360, 0.55, 1))
    # The check mark is partly on the disc, so it has an edge.
    return overlay(ring, middle_color(name, here), bottom(applied), "" if applied or not changed else check_mark(T["bg"]))


# Select uses the wheel: the ring has one tick per item, and the
# middle shows the current item with its neighbours above and below it. Every item has its own colour.
# Slanted lines part the colours. They rest at 15 % and 85 % of the middle.
WHEEL_TOP, WHEEL_BOTTOM = C - INNER_R * 0.7, C + INNER_R * 0.7
WHEEL_SLANT = 38  # each line is this much lower at the left edge of the canvas, and higher at the right edge
WHEEL_MS, WHEEL_BACKGROUND_MS, WHEEL_TICKS_MS = 300, 600, 200


@pattern("middle-options")
def wheel(items, at, below, item, checked=False, move=None):
    """items: (name, hue). item(i, y) draws the current item. move: (next index, ms) during a change."""
    n = len(items)
    to, ms = move or (at, 0)
    def rest(i, current):  # where the line above item i rests
        if i == current:
            return WHEEL_TOP
        return WHEEL_BOTTOM if i == current + 1 else -100 if i < current else 460

    back = at + (to - at) * ease_out(ms / WHEEL_BACKGROUND_MS)
    front = at + (to - at) * ease_out(ms / WHEEL_MS)
    first, first_to = page_first(at, n), page_first(to, n)
    ticks = ease_out(ms / WHEEL_TICKS_MS)
    ring = ring_page([hue for _, hue in items], at + (to - at) * ticks, "right", PAGE_LARGE, ARC_R + SHIFT, first + (first_to - first) * ticks), ""
    middle = disc(T["bg"])  # shown above the first item and below the last one
    for i in range(n + 1):
        y = rest(i, at) + (rest(i, to) - rest(i, at)) * ease_out(ms / WHEEL_BACKGROUND_MS)
        if y > 400:
            continue
        near = max(0, 1 - abs(i - back))
        color = item_color(items[i][1], ITEM_LOW + (ITEM_CURRENT - ITEM_LOW) * near) if i < n else T["bg"]
        middle += f'<path d="M0 {y + WHEEL_SLANT:.1f}L360 {y - WHEEL_SLANT:.1f}V400H0Z" fill="{color}"/>'
    for i, (name, _) in enumerate(items):
        y = C + (i - front) * 74
        if abs(i - front) < 0.5:
            middle += item(i, y)
        elif abs(i - front) < 1.5:
            # The check mark is at the right of the next name.
            middle += text(C, y, fit(name, S, 110 if checked and i > front else 170), S, T["muted"])
    content = f'<clipPath id="middle"><circle cx="{C}" cy="{C}" r="{INNER_R}"/></clipPath><g clip-path="url(#middle)">{middle}</g>'
    return overlay(ring, content, below, check_mark() if checked else "")


# Home Assistant only sends the names of the options, so the device picks the colours by order.
# Options that mean "off" have no colour.
OPTION_HUES = (200, 165, 95, 15, 280, 45, 330, 240)
MODES = (("關閉", NONE),) + tuple(zip(("冷氣", "除濕", "送風", "暖氣"), OPTION_HUES))


def select(options, at, applied=True, move=None, changed=True):
    def item(i, y):
        return text(C, y, fit(options[i][0], M, 250), M, T["text"])

    return wheel(options, at, bottom(applied), item, not applied and changed, move)


EFFECTS = ("單色", "呼吸", "彩虹", "火焰", "極光", "海浪", "星空", "煙火", "燭光", "閃電", "日出", "派對")
MANY = tuple((name, OPTION_HUES[i % len(OPTION_HUES)]) for i, name in enumerate(EFFECTS))


def select_frame(ms):
    return select(MODES, 1, move=(2, ms))


def many_frame(ms):
    return select(MANY, 7, move=(8, ms))


def plus_minus(name, icon_name, hue, turned=0):
    """The signs have no background, because a tap anywhere means OK."""
    content = middle_icon(icon_name, name, active(hue), T["text"], 140, 214, 80)
    for side, sign in ((-1, "minus"), (1, "plus")):
        content += icon(C + side * 106, C, sign, 56, active(hue) if side == turned else T["muted"])
    return overlay(ring_spin_direction(hue, turned), content, bottom(True))


ARROWS, NO_ARROWS, UP_ARROW, DOWN_ARROW = (1, 1), (0, 0), (2, 0), (0, 2)


def arrow(x, y, up, color):
    side = -1 if up else 1
    return f'<path d="M{x - 15:.1f} {y - side * 7:.1f}H{x + 15:.1f}L{x:.1f} {y + side * 8:.1f}Z" fill="{color}"/>'


@pattern("middle-fields")
def fields(y, parts, size, selected, hue, arrows, space=1):
    """Numbers that are picked one at a time. The selected one has a filled background, and arrows that
    say that the knob changes it. arrows: for up and down, 0 is hidden, 1 is lit, 2 has just been turned."""
    widths = [text_width(p, size) for p in parts]
    pad = [size * space * (0.08 if p in "/:" else 0.13) for p in parts]
    x = C - (sum(widths) + 2 * sum(pad)) / 2
    out = ""
    for i, part in enumerate(parts):
        w = widths[i] + 2 * pad[i]
        if i == selected:
            out += rect(x + w / 2, y, w, size * 1.12, fill(hue))
            for up, state in zip((True, False), arrows):
                if state:
                    away = size * 0.56 + 16
                    out += arrow(x + w / 2, y - away if up else y + away, up, active(hue) if state == 1 else T["text"])
        color = ON_ACTIVE if i == selected else T["muted"] if part in "/:" else T["text"]
        out += text(x + w / 2, y, part, size, color)
        x += w
    return out


def picker(name, rows, ring, hue=None, changed=True, arrows=ARROWS):
    """ring: how many values the selected number has, which one it is, and how often a tick is longer."""
    hue = hue or FAN
    content = text(C, 84 if len(rows) == 1 else 66, name, S, T["text"])
    for y, parts, size, selected in rows:
        content += fields(y, parts, size, selected, hue, arrows)
    return overlay(ring_ticks(*ring, hue), content, bottom(False), check_mark() if changed else "")


def date(month="12", day="31", selected=2, changed=True, arrows=ARROWS):
    # Years go on without an end, 20 at a time
    ring = {0: (20, 2026 % 20, 5), 2: (12, int(month) - 1, 3), 4: (31, int(day) - 1, 5)}[selected]
    return picker("日期", [(172, ["2026", "/", month, "/", day], 44, selected)], ring, None, changed, arrows)


def button_hold(name, icon_name, hue):
    out = backdrop() + ring_trigger(hue)
    out += middle_icon(icon_name, name, active(hue), T["text"])
    return out + text(C, 264, "轉動旋鈕觸發", S, T["muted"])


def button_flash(name, icon_name, hue, light=1):
    out = backdrop() + ring_trigger(hue, light)
    return out + middle_icon(icon_name, name, active(hue), T["text"])


def switch(name, on, hue, icon_on, icon_off):
    fg = ON_ACTIVE if on else T["text"]
    out = backdrop(fill(hue) if on else None)
    if not on:
        out += ring_trigger(hue)
    out += text(C, 66, name, S, fg if on else T["muted"])
    return out + middle_icon(icon_on if on else icon_off, "開啟" if on else "關閉", fg if on else track(hue), fg, 160, 264, 120)


CARD_R = 138


@pattern("container-card")
def read_only(content, hue=None):
    """A card over the dimmed panel. The dimmed ring is the area outside, which closes the card.
    Its background is that of the current item of a Select, so that it stands out without being bright."""
    global CURRENT
    screen, CURRENT = CURRENT, None  # the dimmed panel is not part of this screen
    panel = faded(climate_panel(), 0.3)
    CURRENT = screen
    return panel + circle(C, C, CARD_R + LINE, T["bg"]) + circle(C, C, CARD_R, item_color(hue, ITEM_CURRENT)) + content


def heading(y, icon_name, title, hue, size=40):
    """A small icon and a title, centred together."""
    title = fit(title, S, 150)
    left = C - (size + 10 + text_width(title, S)) / 2
    return icon(left + size / 2, y, icon_name, size, active(hue)) + text(left + size + 10, y, title, S, T["text"], "start")


@pattern("middle-reading")
def reading(name, icon_name, hue, value, unit=None):
    if unit:
        size = XL if number_width(value, unit, XL) <= 240 else L
        return read_only(heading(116, icon_name, name, hue) + number(C, 200, value, unit, size, T["text"]), hue)
    return read_only(heading(116, icon_name, name, hue) + text(C, 196, fit(value, M, 240), M, T["text"]), hue)


# The states of Home Assistant's weather entities: name, icon, colour
WEATHER = {
    "sunny": ("晴", "weather-sunny", 45),
    "partlycloudy": ("多雲", "weather-partly-cloudy", 200),
    "cloudy": ("陰", "weather-cloudy", NONE),
    "fog": ("霧", "weather-fog", NONE),
    "rainy": ("雨", "weather-rainy", 222),
    "pouring": ("大雨", "weather-pouring", 222),
    "lightning": ("閃電", "weather-lightning", 280),
    "lightning-rainy": ("雷雨", "weather-lightning-rainy", 280),
    "snowy": ("雪", "weather-snowy", 178),
    "snowy-rainy": ("雨夾雪", "weather-snowy-rainy", 178),
    "hail": ("冰雹", "weather-hail", 178),
    "windy": ("強風", "weather-windy", 145),
    "windy-variant": ("強風多雲", "weather-windy-variant", 145),
    "clear-night": ("晴朗的夜晚", "weather-night", 250),
    "exceptional": ("劇烈天氣", "weather-cloudy-alert", 0),
}
# Day, weather, current or highest temperature, the rest
FORECAST = (
    ("今天", "partlycloudy", "28", "24° / 31°"),
    ("週一", "sunny", "31", "最低 24°"),
    ("週二", "rainy", "24", "最低 21°"),
    ("週三", "lightning-rainy", "26", "最低 22°"),
    ("週四", "cloudy", "25", "最低 20°"),
)


@pattern("middle-reading")
def day_content(day, condition, degrees, rest=None):
    name, icon_name, hue = WEATHER[condition]
    out = heading(96, icon_name, day, hue, 48) + number(C, 168, degrees, "°", XL, T["text"])
    if not rest:
        return out + text(C, 236, name, S, T["muted"])
    left = C - (text_width(name, S) + 24 + text_width(rest, S)) / 2
    return out + text(left, 236, name, S, T["muted"], "start") + text(left + text_width(name, S) + 24, 236, rest, S, T["muted"], "start")


def on_card(content):
    """Keeps the content inside the round card."""
    return read_only(f'<clipPath id="card"><circle cx="{C}" cy="{C}" r="{CARD_R}"/></clipPath><g clip-path="url(#card)">{content}</g>')


def weather(day=0):
    return on_card(circle(C, C, 180, item_color(WEATHER[FORECAST[day][1]][2], ITEM_CURRENT)) + day_content(*FORECAST[day]) + ring_page(5, day, size=PAGE_CARD, radius=CARD_R - 6))


def weather_color(condition):
    return on_card(circle(C, C, 180, item_color(WEATHER[condition][2], ITEM_CURRENT)) + day_content("今天", condition, "24") + ring_page(5, 0, size=PAGE_CARD, radius=CARD_R - 6))


def weather_frame(ms):
    now, then = FORECAST[1:3]
    colors = [item_color(WEATHER[day[1]][2], ITEM_CURRENT) for day in (now, then)]
    return on_card(slide(ms, colors, (day_content(*now), day_content(*then))) + ring_page(5, 2 if ms else 1, size=PAGE_CARD, radius=CARD_R - 6))


# ---------------------------------------------------------------- settings and tools


SETTINGS = (
    ("亮度", LIGHT, "brightness-6", "70%"),
    ("倒數計時", HOME, "timer-outline", "05:00"),
    ("設定", NONE, "cog", "設定"),
)
# The list that the item 設定 opens, with the hue of each setting
SETTINGS_LIST = (("亮度 70%", LIGHT), ("關螢幕 1 分鐘", 250), ("震動 開啟", 320), ("音量 70%", SENSOR), ("後台網址", 130))
SCREEN_OFF_TIMES = ("15 秒", "30 秒", "1 分鐘", "5 分鐘", "永不")


# The shade slides down over the page. Two blocks: the time, and the items next to each other.
SHADE_H, SHADE_TOP = 266, 90
SHADE_LINES = (-150, 88, 272, 510)  # x of the lines between the items at y = 180
SHADE_LEAN = 1 / 3  # x per y, about 18 degrees, as between two info cards
SHADE_MS, SHADE_BACKGROUND_MS = 200, 400


@pattern("middle-options")
def option_row(items, at, move=None):
    """Like wheel, but from left to right. items: (name, hue, icon, value). move: (next index, ms) during a change."""
    to, ms = move or (at, 0)

    def rest(i, current):  # where the line at the left of item i rests
        return SHADE_LINES[max(0, min(3, i - current + 1))]

    back = at + (to - at) * ease_out(ms / SHADE_BACKGROUND_MS)
    front = at + (to - at) * ease_out(ms / WHEEL_MS)
    top, end = SHADE_TOP + LINE, SHADE_H
    out = rect(C, (top + end) / 2, 360, end - top, T["bg"])  # shown before the first item and after the last one
    for i in range(len(items) + 1):
        x = rest(i, at) + (rest(i, to) - rest(i, at)) * ease_out(ms / SHADE_BACKGROUND_MS)
        near = max(0, 1 - abs(i - back))
        color = item_color(items[i][1], ITEM_LOW + (ITEM_CURRENT - ITEM_LOW) * near) if i < len(items) else T["bg"]
        out += f'<path d="M{x + (C - top) * SHADE_LEAN:.1f} {top}H700V{end}H{x + (C - end) * SHADE_LEAN:.1f}Z" fill="{color}"/>'
    for i, (_, hue, icon_name, value) in enumerate(items):
        x = C + (i - front) * 136
        if abs(i - front) < 0.5:
            out += icon(x, 148, icon_name, 76, active(hue)) + text(x, 220, value, M, T["text"])
        elif abs(i - front) < 1.5:
            out += icon(x, C, icon_name, 44, T["muted"])
    return out


LOW_BATTERY = 20  # percent
CHARGED = 150  # hue: green
INDICATOR_SIZE = 40
INDICATOR_GAP = 14


def battery_width(level, charging=False, percent=False):
    """What the eye sees: the icon has empty space at its sides."""
    return INDICATOR_SIZE * (0.8 if charging else 0.5) + (8 + text_width(f"{level}%", S) if percent else 0)


@pattern("indicator-battery")
def battery(left, y, level, charging=False, percent=False):
    """level: 0 to 100, shown in steps of 10. Green while it charges and when it is full, red when it is low."""
    step = round(level / 10) * 10
    if charging:
        name = f"battery-charging-{max(step, 10)}"
    else:
        name = "battery-outline" if step == 0 else "battery" if step == 100 else f"battery-{step}"
    color = active(CHARGED) if charging or step == 100 else active(DANGER) if level <= LOW_BATTERY else T["text"]
    # The charging icon has its battery further to the left.
    out = icon(left + INDICATOR_SIZE * (0.375 if charging else 0.25), y, name, INDICATOR_SIZE, color)
    if percent:
        out += text(left + battery_width(level, charging) + 8, y, f"{level}%", S, color, "start")
    return out


@pattern("container-shade")
def shade(page, color, content, ms=SHADE_MS, power=None):
    """page: the drawing of the page below it. It stays visible, but dimmed.
    power: the battery level and whether it is charging, for a device with a battery."""
    left = C - (text_width("14:30", M) + (INDICATOR_GAP + battery_width(*power) if power else 0)) / 2
    time = rect(C, SHADE_TOP / 2, 360, SHADE_TOP, color) + text(left, 62, "14:30", M, T["text"], "start")
    if power:
        time += battery(left + text_width("14:30", M) + INDICATOR_GAP, 62, *power)
    panel = rect(C, (SHADE_H + LINE) / 2, 360, SHADE_H + LINE, T["bg"]) + time + content
    return faded(page, 0.35) + moved(panel, 0, (SHADE_H + LINE) * (ease_out(ms / SHADE_MS) - 1))


def page_below(draw):
    """A page under the shade does not count as a user of the parts of the shade's screen."""
    global CURRENT
    screen, CURRENT = CURRENT, None
    out = draw()
    CURRENT = screen
    return out


def settings(at, page=None, move=None, ms=SHADE_MS, power=None):
    to, moment = move or (at, 0)
    hues = [row[1] for row in SETTINGS]
    ticks = ring_page(len(SETTINGS), to if moment else at, "top")
    content = option_row(SETTINGS, at, move) + ticks
    return shade(page_below(page or lights_panel), inactive(hues[to if moment else at]), content, ms, power)


def shade_frame(ms):
    return settings(0, ms=ms)


def settings_frame(ms):
    return settings(0, move=(1, ms))


def settings_list(at):
    def item(i, y):
        return text(C, y, SETTINGS_LIST[i][0], M, T["text"])

    return wheel(SETTINGS_LIST, at, text_button("返回"), item)


def address():
    """The IP address is the larger one, because not every phone finds a name that ends in .local."""
    middle = icon(C, 74, "monitor-dashboard", 56, active(130)) + text(C, 124, "後台網址", S, T["muted"])
    middle += text(C, 172, "192.168.1.23", M, T["text"]) + text(C, 222, "knobremote.local", S, T["text"])
    return overlay(("", ""), middle, bottom(True))


TIME_TICKS = 34  # one for each time that can be chosen


def countdown(value, level, state, held=None, added=None, first=None, push=0):
    """level: how much is left, or the index of the chosen time. held: the number under the finger. added: what the
    last step added. first: where the time is that was set before, only while the knob turns. push: how many degrees
    the pointer is over the end."""
    hue = LIGHT if state == "paused" else HOME
    label = {"set": "倒數計時", "running": "倒數中", "paused": "已暫停"}[state]
    ring = ring_ticks(TIME_TICKS, level, 5, hue) if state == "set" else ring_level(level, hue, first)
    below = home_button() if state == "running" else text_button({"set": "返回", "paused": "取消"}[state])
    if held is not None:
        parts = value.replace(":", " : ").split()
        hours = len(parts) == 5 and held == 0
        ring = ring_ticks(24 if hours else 60, int(parts[held]), 6 if hours else 5, hue)
        return overlay(ring, fields(170, parts, XL if len(parts) < 5 else 68, held, hue, ARROWS, 0.12 if len(parts) < 5 else 0.3), below)
    size = XL if len(value) < 6 else 68
    middle = text(C, 84, added or label, S, active(hue) if added else T["text"]) + text(C, 170, value, size, T["text"])
    if push:  # above the button
        at = ARC_START + ARC_SWEEP - 4 + push
        ring = ring[0], ""
        below += ring_arc(at - 5, at + 5, 46 + LINE, T["bg"]) + ring_arc(at - 4, at + 4, 46, T["text"])
    return overlay(ring, middle + icon(C, 250, "pause" if state == "running" else "play", 56, active(hue)), below)


def timer_left(value, hue):
    """On Home, at the top: how much time a timer has left."""
    return block(-32, 32, 180, 36, fill(hue)) + text(C, 20, value, S, ON_ACTIVE)


def time_is_up(lit=True):
    return backdrop() + ring_alert(DANGER, lit) + status(DANGER, "bell-ring", "時間到")


# ---------------------------------------------------------------- system


def offline_home():
    """The value is left out, because it may be out of date."""
    out = circle(C, C, 180, inactive(LIGHT)) + text(C, 44, "臥室燈", S, T["muted"])
    return out + status(DANGER, "wifi-off", "已斷線") + ring_page(6, 0, size=PAGE_SMALL)


def offline_panel():
    """Controls are dimmed. The back button still works."""
    out = faded(lights_panel(False), 0.35) + block(150, 210, RING_R, RING_W, T["bg"]) + home_button()
    return out + status(DANGER, "wifi-off", "已斷線")


def connecting(turn=0, animated=False):
    return backdrop() + ring_waiting(HOME, turn, animated) + status(HOME, "wifi-sync", "連線中")


def not_configured():
    out = backdrop() + status(HOME, "monitor-dashboard", "尚未設定")
    return out + text(C, 318, "knobremote.local", S, T["text"])


# ---------------------------------------------------------------- one control at a time

# Where a control can be in a panel: name, angle, width. The centre has no angle.
AREAS = (("中心", None, None), ("上方，寬 100°", 0, 100), ("右側，寬 100°", 100, 100), ("上方，寬 60°", 0, 60), ("右側，寬 60°", 90, 60))
TOP = AREAS[1]


def placed(area, control):
    """A panel with only this control. The rest is a plain dark grey. control: (segment options, centre)."""
    options, middle = control
    _, angle, width = area
    free = tint(T["surface"], 0.5)
    if angle is None:
        return block(210, 510, RING_R, RING_W, free) + home_button() + middle()
    out = block(angle + width / 2, 150, RING_R, RING_W, free) + block(210 - 360, angle - width / 2, RING_R, RING_W, free)
    return out + segment(angle, width, **options) + home_button() + circle(C, C, CENTER_R, free)


def middle_number(color, icon_name, value, unit, accent=None):
    return circle(C, C, CENTER_R, color) + center_number(icon_name, value, unit, accent)


def slider_control(percent):
    def middle():
        # Filled from the bottom up
        y = C + CENTER_R - 2 * CENTER_R * percent / 100
        out = circle(C, C, CENTER_R, inactive(LIGHT)) + band(y, C + CENTER_R, CENTER_R, level_fill(LIGHT))
        return out + middle_number("none", "brightness-6", str(percent), "%")

    return dict(hue=LIGHT, icon_name="brightness-6", value=f"{percent}%", level=percent / 100), middle


def switch_control(on):
    options = dict(hue=LIGHT, icon_name="lightbulb-on" if on else "lightbulb-off", value="臥室燈", on=on)
    return options, lambda: center_label(LIGHT, on, options["icon_name"], "臥室燈")


def button_control():
    return dict(hue=SCENE, icon_name="movie-open"), lambda: center_label(SCENE, False, "movie-open", "電影模式")


def plus_minus_control():
    def middle():
        return center_label(LIGHT, False, "brightness-6", "亮度") + icon(*STEPS_SIGN, "plus-minus-variant", 28, T["muted"])

    return dict(hue=LIGHT, icon_name="brightness-6", steps=True), middle


MODE_ICONS = ("power", "snowflake", "water-percent", "fan", "fire")


def select_control(at):
    on = at > 0
    options = dict(hue=CLIMATE, icon_name=MODE_ICONS[at], value=MODES[at][0], on=on)
    return options, lambda: center_label(CLIMATE, on, MODE_ICONS[at], MODES[at][0])


def color_control(hue):
    rgb = colorsys.hls_to_rgb(hue / 360, 0.55, 1)
    ink = "#000000" if luminance(rgb) > 0.18 else "#ffffff"
    return dict(hue=LIGHT, icon_name="palette", swatch=hexa(rgb)), lambda: (
        circle(C, C, CENTER_R, hexa(rgb)) + icon(C, C, "palette", 96, ink)
    )


def date_control(icon_name, value, second=None):
    def middle():
        if not second:
            return center_label(FAN, False, icon_name, value)
        out = circle(C, C, CENTER_R, inactive(FAN)) + icon(C, 122, icon_name, 56, active(FAN))
        return out + text(C, 184, value, M, T["text"]) + text(C, 230, second, M, T["text"])

    options = dict(hue=FAN, icon_name=icon_name, value=value)
    if second:
        options["lines"] = (value, second)
    return options, middle


def read_only_control(icon_name, value, short=None, unit=None, hue=SENSOR):
    """Grey, because a tap only shows more. short: the value for the ring, where there is little room."""
    options = dict(hue=NONE, icon_name=icon_name, value=short or value + (unit or ""), accent=active(hue))
    if unit:
        return options, lambda: middle_number(T["surface"], icon_name, value, unit, active(hue))
    return options, lambda: center_label(NONE, False, icon_name, value, accent=active(hue))


def everywhere(control):
    return [(area[0], placed(area, control)) for area in AREAS]


def on_top(control):
    return placed(TOP, control)


def steps():
    """The pictures of the documents about each control: file, title, and a caption for every screen."""
    s40, s80 = slider_control(40), slider_control(80)
    off, on = switch_control(False), switch_control(True)
    scene, plus = button_control(), plus_minus_control()
    cool, dry = select_control(1), select_control(2)
    orange, blue = color_control(24), color_control(220)
    day31, day28 = date_control("calendar", "12/31"), date_control("calendar", "12/28")
    flash = ("電影模式", "movie-open", SCENE)
    lamp = ("臥室燈", LIGHT, "lightbulb-on", "lightbulb-off")
    light = lambda is_on: switch(lamp[0], is_on, *lamp[1:])
    pm = lambda turned: plus_minus("亮度", "brightness-6", LIGHT, turned)
    return {
        "control/slider/panel": ("Slider 在 panel 的各個區域", everywhere(s80)),
        "control/slider/steps": ("Slider，勾選 Immediately-Apply 的操作過程", [
            ("操作前", on_top(s40)), ("打開", brightness("亮度", 40)), ("轉動，立即送出", brightness("亮度", 80)), ("關閉後", on_top(s80))]),
        "control/slider/steps-apply": ("Slider，不勾選 Immediately-Apply 的操作過程", [
            ("打開", brightness("亮度", 40, False, changed=False)), ("轉動，還沒送出", brightness("亮度", 80, False, 0.4)),
            ("點中間：送出", on_top(s80)), ("點返回：不送出", on_top(s40))]),
        "control/select/panel": ("Select 在 panel 的各個區域", everywhere(cool)),
        "control/select/panel-off": ("Select 在 panel 的各個區域，選到「關閉」", everywhere(select_control(0))),
        "control/select/steps": ("Select，勾選 Immediately-Apply 的操作過程", [
            ("操作前", on_top(cool)), ("打開", select(MODES, 1)), ("轉一格，立即送出", select(MODES, 2)), ("關閉後", on_top(dry))]),
        "control/select/steps-apply": ("Select，不勾選 Immediately-Apply 的操作過程", [
            ("打開", select(MODES, 1, False, changed=False)), ("轉一格，還沒送出", select(MODES, 2, False)),
            ("點中間：送出", on_top(dry)), ("點返回：不送出", on_top(cool))]),
        "control/color/panel": ("Color 在 panel 的各個區域", everywhere(orange)),
        "control/color/steps": ("Color，勾選 Immediately-Apply 的操作過程", [
            ("操作前", on_top(orange)), ("打開", color_screen("顏色", 24)), ("轉動，立即送出", color_screen("顏色", 220)), ("關閉後", on_top(blue))]),
        "control/color/steps-apply": ("Color，不勾選 Immediately-Apply 的操作過程", [
            ("打開", color_screen("顏色", 24, False, False)), ("轉動，還沒送出", color_screen("顏色", 220, False)),
            ("點中間：送出", on_top(blue)), ("點返回：不送出", on_top(orange))]),
        "control/switch/panel": ("Switch 在 panel 的各個區域，開啟", everywhere(on)),
        "control/switch/panel-off": ("Switch 在 panel 的各個區域，關閉", everywhere(off)),
        "control/switch/steps": ("Switch，點一下的過程", [("操作前", on_top(off)), ("點一下，立即送出", light(True)), ("自動關閉後", on_top(on))]),
        "control/switch/steps-hold": ("Switch，按住並轉旋鈕的過程", [
            ("按住", light(False)), ("往右轉，還沒送出", light(True)), ("放開，送出並關閉", on_top(on))]),
        "control/button/panel": ("Button 在 panel 的各個區域", everywhere(scene)),
        "control/button/steps": ("Button，點一下的過程", [
            ("點一下，立即送出", on_top(scene)), ("外圈亮起", button_flash(*flash)), ("淡出中", button_flash(*flash, 0.5)),
            ("回到細圈", button_flash(*flash, 0)), ("自動關閉後", on_top(scene))]),
        "control/button/steps-hold": ("Button，按住並轉旋鈕的過程", [
            ("按住", button_hold(*flash)), ("轉一格，觸發", button_flash(*flash)), ("放開後", on_top(scene))]),
        "control/plus-minus/panel": ("Plus / Minus Slider 在 panel 的各個區域", everywhere(plus)),
        "control/plus-minus/steps": ("Plus / Minus Slider 的操作過程", [
            ("打開", pm(0)), ("往右轉一格：增", pm(1)), ("往左轉一格：減", pm(-1)), ("關閉後", on_top(plus))]),
        "control/date-time/date-panel": ("Date 在 panel 的各個區域", everywhere(day31)),
        "control/date-time/time-panel": ("Time 在 panel 的各個區域", everywhere(date_control("clock-outline", "07:30"))),
        "control/date-time/datetime-panel": ("Datetime 在 panel 的各個區域", everywhere(date_control("calendar-clock", "12/31", "07:45"))),
        "control/date-time/date-steps": ("Date 的操作過程", [
            ("打開，先選到月", date(changed=False)), ("選日", date(selected=4, changed=False)),
            ("轉動，還沒送出", date(day="28", selected=4)), ("點中間：送出", on_top(day28)), ("點返回：不送出", on_top(day31))]),
        "control/date-time/date-arrows": ("選到的數字上下的箭頭", [
            ("箭頭亮", date("10", changed=False)), ("箭頭暗，輪流閃爍", date("10", changed=False, arrows=NO_ARROWS)),
            ("往右轉一格", date("11", arrows=UP_ARROW)), ("往左轉一格", date("09", arrows=DOWN_ARROW))]),
        "control/sensor/panel": ("Sensor 在 panel 的各個區域", everywhere(read_only_control("water-percent", "58", unit="%"))),
        "control/sensor/states": ("Sensor 的全螢幕 UI", [
            ("數值", reading("濕度", "water-percent", SENSOR, "58", "%")), ("文字", reading("洗衣機", "washing-machine", SENSOR, "脫水中"))]),
        "control/binary-sensor/panel": ("Binary Sensor 在 panel 的各個區域", everywhere(read_only_control("window-closed-variant", "關閉"))),
        "control/binary-sensor/states": ("Binary Sensor 的全螢幕 UI", [
            ("關", reading("窗戶", "window-closed-variant", SENSOR, "關閉")), ("開", reading("窗戶", "window-open-variant", SENSOR, "開啟"))]),
        "control/event/panel": ("Event 在 panel 的各個區域", everywhere(read_only_control("gesture-tap-button", "按一下", "3 分"))),
        "control/event/states": ("Event 的全螢幕 UI", [
            ("剛發生", reading("剛剛", "gesture-tap-button", SENSOR, "按一下")),
            ("過了一段時間", reading("3 分鐘前", "gesture-tap-button", SENSOR, "按兩下"))]),
        "control/device-tracker/panel": ("Device tracker 在 panel 的各個區域", everywhere(read_only_control("home-account", "在家"))),
        "control/device-tracker/states": ("Device tracker 的全螢幕 UI", [
            ("在家", reading("手機", "home-account", SENSOR, "在家")), ("不在家", reading("手機", "map-marker", SENSOR, "外出"))]),
        "control/weather/panel": ("Weather 在 panel 的各個區域", everywhere(
            read_only_control("weather-partly-cloudy", "28", unit="°", hue=CLIMATE))),
        "control/weather/days": ("Weather 的全螢幕 UI，轉旋鈕換天", [("今天", weather(0)), *((f"第 {i + 1} 天", weather(i)) for i in range(1, 5))]),
        "control/weather/colors": ("Weather 的背景顏色", [
            (label, weather_color(key)) for label, key in (
                ("晴", "sunny"), ("多雲", "partlycloudy"), ("陰、霧", "cloudy"), ("雨、大雨", "rainy"), ("閃電、雷雨", "lightning"))]),
        "control/weather/colors-2": ("Weather 的背景顏色，其餘的天氣", [
            (label, weather_color(key)) for label, key in (
                ("雪、冰雹", "snowy"), ("強風", "windy"), ("晴朗的夜晚", "clear-night"), ("劇烈天氣", "exceptional"))]),
        "panel/name-or-state": ("Panel 上的 control 顯示名稱或狀態", [
            ("預設", lights_panel()), ("全部顯示狀態", labelled_panel(False)), ("全部顯示名稱", labelled_panel(True))]),
    }


# ---------------------------------------------------------------- files

def pattern_demos():
    """The states of every shared part: the picture in its folder in ui-library/."""
    hue = HOME

    def show(caption, ring, below=None):
        def middle(note):
            return text(C, C, note, M, T["text"])

        body = overlay(ring, middle(caption), below or bottom(True)) if isinstance(ring, tuple) else (
            backdrop() + ring + middle(caption)
        )
        return caption, body

    shades = [warm_cool(i / (WARM_COOL_SHADES - 1)) for i in range(WARM_COOL_SHADES)]
    parts = OPTION_HUES[:5]

    def below(caption, content):
        return caption, backdrop() + content

    def middle(caption, draw):
        return caption, part("middle", draw)

    def days(at):
        return on_card(circle(C, C, 180, item_color(hue, ITEM_CURRENT)) + ring_page(5, at, size=PAGE_CARD, radius=CARD_R - 6))

    # A part of a panel in all its states. The first screen of a placed control is the centre.
    controls = (
        ("關閉", switch_control(False)), ("開啟", switch_control(True)), ("依數值填滿", slider_control(60)), ("用轉的", plus_minus_control()),
    )
    lamp = ("臥室燈", LIGHT, "lightbulb-on", "lightbulb-off")

    return {
        "ring-level": ("外圈：量", [show("查看", ring_level(0.4, hue)), show("轉動", ring_level(0.7, hue)),
                                  show("還沒套用", ring_level(0.7, hue, 0.4), bottom(False)), show("到底", ring_level(1, hue, limit=True))]),
        "ring-spectrum": ("外圈：光譜", [show("查看", ring_spectrum(shades, 0.35)), show("轉動", ring_spectrum(shades, 0.7)), show("到底", ring_spectrum(shades, 1, True))]),
        "ring-ticks": ("外圈：刻度", [show("查看", ring_ticks(24, 7, 6, hue)), show("轉動", ring_ticks(24, 9, 6, hue)), show("到底", ring_ticks(24, 23, 6, hue, True))]),
        "ring-spin-direction": ("外圈：旋轉方向", [show("等待", ring_spin_direction(hue)), show("往右一格", ring_spin_direction(hue, 1)), show("往左一格", ring_spin_direction(hue, -1))]),
        "ring-trigger": ("外圈：觸發", [show("等待", ring_trigger(hue)), show("亮起", ring_trigger(hue, 1)), show("淡出中", ring_trigger(hue, 0.5))]),
        "ring-progress": ("外圈：進度", [show("剩很多", ring_progress(0.8, hue), play_button(True, hue)), show("剩一點", ring_progress(0.2, hue), play_button(True, hue))]),
        "ring-waiting": ("外圈：等待，四個瞬間", [(f"{round(WAIT_MS * i / 8)} ms", connecting(i / 8)) for i in range(4)]),
        "ring-alert": ("外圈：提醒", [("亮", time_is_up()), ("暗", time_is_up(False))]),
        "ring-page": ("外圈：page", [
            below("在下方，用在 Home", ring_page(6, 2, size=PAGE_SMALL)), below("在上方", ring_page(6, 2, "top")), below("在左側", ring_page(6, 2, "left")), below("在右側", ring_page(6, 2, "right")),
            below("每個 page 的色調", ring_page(parts, 1)), below("大的，用在 Select", ring_page(parts, 1, "right", PAGE_LARGE)),
            below("到底", ring_page(parts, 4, "right", PAGE_LARGE, limit=True)),
            below("超過 10 個", ring_page([OPTION_HUES[i % 8] for i in range(16)], 9, "right", PAGE_LARGE)),
            ("在卡片裡", days(1)), below("疊在按鈕上", panel_bottom(3, 1))]),
        "ring-bottom-button": ("外圈下方：按鈕", [
            below("OK", bottom(True)), below("返回", bottom(False)), below("開始", play_button(False, hue)), below("暫停", play_button(True, hue)),
            below("回 Home", home_button())]),
        "middle-value": ("中間：數值", [
            middle("有單位", lambda: brightness("亮度", 80)), middle("時間", lambda: countdown("05:00", 15, "set"))]),
        "middle-options": ("中間：選項", [
            middle("第一個", lambda: select(MODES, 0)), middle("中間", lambda: select(MODES, 2)), middle("最後一個", lambda: select(MODES, 4)),
            ("左右排列，用在下拉欄", settings(1))]),
        "middle-fields": ("中間：欄位", [
            middle("日期", date), middle("時間", SCREENS["control/date-time/time"][1]), middle("日期和時間", SCREENS["control/date-time/datetime"][1])]),
        "middle-icon": ("中間：大圖示", [
            ("Button", backdrop() + middle_icon("movie-open", "電影模式", active(SCENE), T["text"])),
            ("Switch，關閉", part("middle", lambda: switch(lamp[0], False, *lamp[1:]))), ("Switch，開啟", switch(lamp[0], True, *lamp[1:])),
            middle("加上 − 和 ＋", lambda: plus_minus("亮度", "brightness-6", LIGHT))]),
        "middle-color": ("中間：色塊", [middle("橘色", lambda: color_screen("顏色", 24)), middle("藍色", lambda: color_screen("顏色", 220))]),
        "middle-status": ("中間：狀態", [
            ("需要注意", backdrop() + status(DANGER, "wifi-off", "已斷線")), ("正在進行", backdrop() + status(HOME, "wifi-sync", "連線中"))]),
        "middle-reading": ("中間：讀數", [
            ("數值", reading("濕度", "water-percent", SENSOR, "58", "%")), ("文字", reading("窗戶", "window-closed-variant", SENSOR, "關閉")), ("天氣", weather())]),
        "middle-check": ("中間：打勾", [
            middle("改變後", lambda: brightness("亮度", 80, False)), middle("壓在色塊上，加外框", lambda: color_screen("顏色", 24, False))]),
        "panel-segment": ("Panel：區塊", [(caption, on_top(control)) for caption, control in controls] + [
            ("目前的 control", placed(TOP, ({**switch_control(False)[0], "current": True}, None)))]),
        "panel-center": ("Panel：中心", [(caption, placed(AREAS[0], control)) for caption, control in controls] + [
            ("目前的 control", placed(AREAS[0], (None, lambda: center_label(LIGHT, False, "lightbulb-off", "臥室燈", True))))]),
        "container-shade": ("容器：下拉欄", [
            ("在 Home 上", settings(0, lambda: info_card(*CARD_B, 1))), ("在 panel 上", settings(0)),
            ("有電池", settings(0, power=(80,)))]),
        "indicator-battery": ("狀態圖示：電量", [
            (caption, backdrop() + battery(C - battery_width(*power) / 2, C, *power)) for caption, power in (
                ("一般", (80,)), ("20% 以下", (15,)), ("充電中", (60, True)), ("滿電", (100,)), ("加上數字", (80, False, True)))]),
        "container-card": ("容器：卡片", [("唯讀元件", reading("濕度", "water-percent", SENSOR, "58", "%")), ("天氣", weather(2))]),
    }


def part(name, draw):
    """One part of a full-screen UI, without the others."""
    global ONLY
    ONLY = name
    out = draw()
    ONLY = None
    return out


def overviews(demos):
    """The pictures in the README of ui-library/: how the parts fit together, and one state of every part."""
    dim = lambda: brightness("亮度", 80, False, 0.45)
    chosen = {"ring-level": 1, "ring-trigger": 1, "middle-options": 1}

    def every(kind):
        return [(PATTERN_NAMES[name], screens[chosen.get(name, 0)][1]) for name, (_, screens) in demos.items() if folder_of(name)[0] == kind]

    return {
        "parts": ("全螢幕 UI 的三個部分", [
            ("外圈", part("ring", dim)), ("中間", part("middle", dim)), ("按鈕", part("bottom", dim)), ("組合後", dim())]),
        "ring/overview": ("外圈的元件", every("ring")),
        "middle/overview": ("中間的元件", every("middle")),
    }


def enter_frame(ms):
    global SHIFT
    SHIFT = ENTER_FROM * (1 - ease_out(ms / ENTER_MS))
    out = brightness("亮度", 80)
    SHIFT = 0
    return out


def flashing():
    out = time_is_up(False).replace(ring_alert(DANGER, False), ring_alert(DANGER, False) + (
        f'<g>{ring_alert(DANGER)}<animate attributeName="opacity" values="1;0" calcMode="discrete" dur="1s" repeatCount="indefinite"/></g>'
    ))
    return out


# The folders of the screens. The README of a folder describes its screens.
OWNERS = (
    ("control/slider/", "Slider"),
    ("control/select/", "Select、Text-select"),
    ("control/color/", "Color"),
    ("control/switch/", "Switch"),
    ("control/button/", "Button"),
    ("control/plus-minus/", "Plus / Minus Slider"),
    ("control/date-time/", "Date、Time、Datetime"),
    ("control/sensor/", "Sensor"),
    ("control/binary-sensor/", "Binary Sensor"),
    ("control/event/", "Event"),
    ("control/device-tracker/", "Device tracker"),
    ("control/weather/", "Weather"),
    ("home/", "Home"),
    ("panel/", "Panel"),
    ("settings/", "設定與小工具"),
    ("apps/countdown/", "倒數計時"),
    ("system/offline/", "已斷線"),
    ("system/connecting/", "連線中"),
    ("system/not-configured/", "尚未設定"),
)
PATTERN_NAMES = {
    "ring-level": "量", "ring-spectrum": "光譜", "ring-ticks": "刻度", "ring-page": "Page", "ring-spin-direction": "旋轉方向",
    "ring-trigger": "觸發", "ring-progress": "進度", "ring-waiting": "等待", "ring-alert": "提醒",
    "ring-bottom-button": "按鈕",
    "middle-value": "數值", "middle-options": "選項", "middle-fields": "欄位", "middle-icon": "大圖示", "middle-color": "色塊",
    "middle-status": "狀態", "middle-reading": "讀數", "middle-check": "打勾",
    "panel-layout": "整個 panel", "panel-segment": "區塊", "panel-center": "中心",
    "container-overlay": "全螢幕 UI", "container-shade": "下拉欄", "indicator-battery": "電量", "container-card": "卡片", "container-info-card": "Info card",
}
CATEGORIES = {"container": "容器", "ring": "外圈", "ring-bottom": "外圈下方", "middle": "中間", "panel": "Panel", "indicator": "狀態圖示"}


def folder_of(name):
    """ring-bottom-button is in ring-bottom/button, ring-level is in ring/level."""
    category = "ring-bottom" if name.startswith("ring-bottom-") else name.split("-")[0]
    return category, name[len(category) + 1:]


def used_by(name, link):
    """The screens that use a pattern, by document."""
    rows = []
    for folder, title in OWNERS:
        screens = [path for path, patterns in USES.items() if path.startswith(folder) and name in patterns]
        if screens:
            links = "、".join(f"[{SCREENS[path][0]}]({link(path + '.svg')})" for path in screens)
            rows.append(f"| [{title}]({link(folder + 'README.md')}) | {links} |")
    return "| 使用者 | 畫面 |\n| --- | --- |\n" + "\n".join(rows)


def patterns_of(folder, link):
    """The patterns that the screens of one folder use."""
    names = {name for path, patterns in USES.items() if path.startswith(folder) for name in patterns}
    rows = []
    for category, title in CATEGORIES.items():
        links = [
            f"[{label}]({link('/'.join(('ui-library', *folder_of(name), 'README.md')))}) `{name}`"
            for name, label in PATTERN_NAMES.items() if name in names and folder_of(name)[0] == category
        ]
        if links:
            rows.append(f"| {title} | {'、'.join(links)} |")
    return "| 分類 | 共用元件 |\n| --- | --- |\n" + "\n".join(rows)


SCREEN_WIDTH = 160  # how wide one screen is shown in the documents


def same_size(file, tag):
    """Gives a drawing the width at which its screens are as large as in every other document."""
    source = file.parent / re.search(r'src="([^"]+)"', tag)[1]
    if OUT not in source.resolve().parents:
        return tag
    width = float(re.search(r'viewBox="\S+ \S+ (\S+)', source.read_text(encoding="utf-8"))[1])
    return re.sub(r' width="[^"]*"', "", tag).replace(" alt=", f' width="{round(width / 376 * SCREEN_WIDTH)}" alt=')


def fill_documents():
    """Writes the lists between <!-- used-by NAME --> or <!-- patterns-of FOLDER --> and <!-- end -->,
    and the size of every drawing."""
    repository = OUT.parent.parent
    for file in (*OUT.glob("**/*.md"), *repository.glob("spec/**/*.md"), repository / "README.md"):
        old = file.read_text(encoding="utf-8")

        def link(target):
            return Path(os.path.relpath(OUT / target, file.parent)).as_posix()

        new = re.sub(
            r"(<!-- (used-by|patterns-of) (\S+) -->\n).*?(<!-- end -->)",
            lambda m: m[1] + "\n" + (used_by if m[2] == "used-by" else patterns_of)(m[3], link) + "\n\n" + m[4],
            old, flags=re.S,
        )
        new = re.sub(r"<img [^>]+>", lambda m: same_size(file, m[0]), new)
        if new != old:
            file.write_text(new, encoding="utf-8")


SCREENS = {
    "home/light": ("燈光", lambda: info_card(*CARD_A, 0)),
    "home/light-off": ("燈光關閉", lambda: info_card(*CARD_OFF, 0, on=False)),
    "home/climate": ("冷氣", lambda: info_card(*CARD_B, 1)),
    "home/button": ("情境", lambda: info_card(*CARD_SCENE, 3)),
    "home/light-icon-left": ("燈光，圖示在左", lambda: info_card(*CARD_A, 0, left=True)),
    "home/light-off-icon-left": ("燈光關閉，圖示在左", lambda: info_card(*CARD_OFF, 0, on=False, left=True)),
    "home/climate-icon-left": ("冷氣，圖示在左", lambda: info_card(*CARD_B, 1, left=True)),
    "home/button-icon-left": ("情境，圖示在左", lambda: info_card(*CARD_SCENE, 3, left=True)),
    "home/switch": ("切換 info card，實際速度", switch_animated),
    "panel/lights": ("Lights panel，燈光開啟", lambda: lights_panel()),
    "panel/lights-off": ("Lights panel，燈光關閉", lambda: lights_panel(False)),
    "panel/lights-knob-ux": ("Lights panel，Knob UX，目前的 control 是亮度", lambda: lights_panel(current=0)),
    "panel/lights-knob-ux-center": ("Lights panel，Knob UX，目前的 control 是開關", lambda: lights_panel(current=1)),
    "panel/climate": ("Climate panel", climate_panel),
    "panel/ceiling-light-remote": ("吸頂燈遙控器 panel，共兩個 panel", remote_panel),
    "control/slider/full-screen": ("Slider，勾選 Immediately-Apply", lambda: brightness("亮度", 80)),
    "control/slider/apply": ("Slider，不勾選 Immediately-Apply", lambda: brightness("亮度", 80, False, 0.45)),
    "control/slider/temperature": ("Slider，目標溫度", lambda: slider("目標溫度", "26", "°C", 0.6, CLIMATE)),
    "control/slider/color-temperature": ("Slider，色溫", lambda: color_temperature("色溫", "4000", 0.35)),
    "control/plus-minus/full-screen": ("Plus / Minus Slider，還沒轉動", lambda: plus_minus("亮度", "brightness-6", LIGHT)),
    "control/plus-minus/increase": ("Plus / Minus Slider，往右轉一格", lambda: plus_minus("亮度", "brightness-6", LIGHT, 1)),
    "control/switch/on": ("Switch，開啟", lambda: switch("臥室燈", True, LIGHT, "lightbulb-on", "lightbulb-off")),
    "control/switch/off": ("Switch，關閉", lambda: switch("臥室燈", False, LIGHT, "lightbulb-on", "lightbulb-off")),
    "control/button/hold": ("Button，按住時", lambda: button_hold("電影模式", "movie-open", SCENE)),
    "control/button/trigger": ("Button，觸發時", lambda: button_flash("電影模式", "movie-open", SCENE)),
    "control/select/full-screen": ("Select 和 Text-select，勾選 Immediately-Apply", lambda: select(MODES, 2)),
    "control/select/first": ("Select，第一個選項", lambda: select(MODES, 0)),
    "control/select/last": ("Select，最後一個選項", lambda: select(MODES, 4)),
    "control/select/many": ("Select，選項超過 10 個", lambda: select(MANY, 8)),
    "control/select/apply": ("Select 和 Text-select，不勾選 Immediately-Apply", lambda: select(MODES, 2, False)),
    "control/color/full-screen": ("Color，勾選 Immediately-Apply", lambda: color_screen("顏色", 24)),
    "control/color/apply": ("Color，不勾選 Immediately-Apply", lambda: color_screen("顏色", 24, False)),
    "control/date-time/date": ("Date，選到月", date),
    "control/date-time/year": ("Date，改年份", lambda: date(selected=0)),
    "control/date-time/time": ("Time，選到小時", lambda: picker("時間", [(172, ["07", ":", "30"], 68, 0)], (24, 7, 6))),
    "control/date-time/datetime": ("Datetime，選到分鐘", lambda: picker("日期時間", [(128, ["2026", "/", "12", "/", "31"], 32, None), (196, ["07", ":", "45"], 48, 2)], (60, 45, 5))),
    "control/sensor/full-screen": ("Sensor", lambda: reading("濕度", "water-percent", SENSOR, "58", "%")),
    "control/binary-sensor/full-screen": ("Binary Sensor", lambda: reading("窗戶", "window-closed-variant", SENSOR, "關閉")),
    "control/event/full-screen": ("Event", lambda: reading("3 分鐘前", "gesture-tap-button", SENSOR, "按一下")),
    "control/device-tracker/full-screen": ("Device tracker", lambda: reading("手機", "home-account", SENSOR, "在家")),
    "control/weather/full-screen": ("Weather", weather),
    "settings/list": ("設定與小工具，亮度", lambda: settings(0)),
    "settings/list-countdown": ("設定與小工具，倒數計時", lambda: settings(1, lambda: info_card(*CARD_B, 1))),
    "settings/list-settings": ("設定與小工具，設定", lambda: settings(2)),
    "settings/list-battery": ("設定與小工具，有電池", lambda: settings(0, power=(80,))),
    "settings/menu": ("設定清單，亮度", lambda: settings_list(0)),
    "settings/menu-volume": ("設定清單，音量", lambda: settings_list(3)),
    "settings/brightness": ("螢幕亮度", lambda: brightness("螢幕亮度", 70)),
    "settings/volume": ("音量", lambda: slider("音量", "70", "%", 0.7, SENSOR)),
    "settings/screen-off": ("關閉螢幕", lambda: select(tuple(zip(SCREEN_OFF_TIMES, OPTION_HUES)), 2)),
    "settings/address": ("後台網址", address),
    "apps/countdown/set": ("倒數計時，設定時間", lambda: countdown("05:00", 15, "set")),
    "apps/countdown/set-long": ("倒數計時，設定長時間", lambda: countdown("1:00:00", 25, "set")),
    "apps/countdown/running": ("倒數計時，倒數中", lambda: countdown("03:20", 200 / 300, "running")),
    "apps/countdown/paused": ("倒數計時，暫停", lambda: countdown("03:20", 200 / 300, "paused")),
    "apps/countdown/held": ("倒數計時，精確調整分鐘", lambda: countdown("03:20", 200 / 300, "running", 0)),
    "apps/countdown/more": ("倒數計時，從 1 分鐘加到 2 分鐘", lambda: countdown("02:00", 1, "running", added="+1 分鐘", first=1 / 2, push=9)),
    "apps/countdown/more-again": ("倒數計時，下次再加到 3 分鐘", lambda: countdown("03:00", 1, "running", added="+1 分鐘", first=2 / 3, push=9)),
    "apps/countdown/home": ("倒數計時，在 Home 上方", lambda: info_card(*CARD_A, 0) + timer_left("03:20", HOME)),
    "apps/countdown/alert": ("倒數計時，時間到", time_is_up),
    "system/offline/home": ("Home，已斷線", offline_home),
    "system/offline/panel": ("Panel，已斷線", offline_panel),
    "system/connecting/full-screen": ("開機連線中", connecting),
    "system/not-configured/full-screen": ("還沒有任何 page", not_configured),
}

HARDWARE_TEST = {
    "knob": ("硬體測試，旋鈕", test_knob),
    "touch": ("硬體測試，觸控", test_touch),
    "vibration": ("硬體測試，震動", lambda: test_message("震動", "短震動")),
    "speaker": ("硬體測試，喇叭", lambda: test_message("喇叭", "播放中")),
    "microphone": ("硬體測試，麥克風", test_microphone),
    "lights": ("硬體測試，燈環，單一顏色", lambda: test_lights(["#00ff00"] * LEDS, text(C, C, "綠色", S, T["text"]))),
    "lights-one-by-one": ("硬體測試，燈環，逐顆", lambda: test_lights(one_light(2), test_number("3"))),
    "battery": ("硬體測試，電池", test_battery),
    "sd-card": ("硬體測試，SD 卡", lambda: test_message("SD 卡", "讀寫正常")),
    "screen-indicator": ("硬體測試，螢幕，轉動的指標", test_indicator),
    "screen-bar-x": ("硬體測試，螢幕，直條左右移動", lambda: test_bar(True)),
    "screen-bar-y": ("硬體測試，螢幕，橫條上下移動", lambda: test_bar(False)),
    "screen-checker": ("硬體測試，螢幕，棋盤格", test_checker),
    "screen-lines": ("硬體測試，螢幕，細線", test_lines),
    "screen-gradient": ("硬體測試，螢幕，漸層", test_gradient),
}

# Moments of an animation, side by side in one file.
FRAMES = {
    "home/switch-frames": ("切換 info card 的五個瞬間：0、60、150、300、600 ms", [0, 60, 150, 300, 600], switch_frame),
    "ui-library/container/overlay/enter-frames": ("外圈的進場：0、50、100、150 ms", [0, 50, 100, 150], enter_frame),
    "control/select/frames": ("切換選項的五個瞬間：0、60、150、300、600 ms", [0, 60, 150, 300, 600], select_frame),
    "control/select/many-frames": ("選項超過 10 個時，刻度跟著移動的五個瞬間：0、60、150、300、600 ms", [0, 60, 150, 300, 600], many_frame),
    "settings/open-frames": ("下拉欄打開的四個瞬間：0、50、100、200 ms", [0, 50, 100, 200], shade_frame),
    "settings/frames": ("切換項目的五個瞬間：0、60、150、300、400 ms", [0, 60, 150, 300, 400], settings_frame),
    "control/weather/frames": ("換到下一天的五個瞬間：0、60、150、300、600 ms", [0, 60, 150, 300, 600], weather_frame),
}

LIGHT_THEME = [
    "home/light", "panel/lights", "panel/climate", "control/slider/full-screen", "control/slider/apply",
    "control/plus-minus/increase", "control/switch/on", "control/button/trigger", "control/select/full-screen",
    "settings/list", "control/date-time/date", "control/color/apply", "control/weather/full-screen", "system/connecting/full-screen",
]


CAPTION = "#7d8590"  # readable on the light and on the dark page of GitHub


COLUMNS = 5  # more screens continue on the next row


def write(path, title, *screens, captions=()):
    row = 392 + (32 if captions else 0)
    columns, rows = min(len(screens), COLUMNS), math.ceil(len(screens) / COLUMNS)
    svg = (
        f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="-8 -8 {columns * 392 - 16} {rows * row - (0 if captions else 16)}" role="img" aria-label={quoteattr(title)}>\n'
        f"<title>{title}</title>\n"
        '<clipPath id="screen"><circle cx="180" cy="180" r="180"/></clipPath>\n'
    )
    for i, body in enumerate(screens):
        x, y = i % COLUMNS * 392, i // COLUMNS * row
        svg += (
            f'<g transform="translate({x}{f" {y}" if y else ""})">\n'
            '<circle cx="180" cy="180" r="184" fill="#0b0c0e" stroke="#6b737d" stroke-width="2"/>\n'
            f'<g clip-path="url(#screen)">\n{circle(C, C, 180, T["bg"])}\n{body}\n</g>\n</g>\n'
        )
        if captions:
            svg += text(C + x, y + 392, captions[i], 28, CAPTION) + "\n"
    file = OUT / f"{path}.svg"
    file.parent.mkdir(parents=True, exist_ok=True)
    file.write_text((svg + "</svg>\n").replace("><", ">\n<"), encoding="utf-8")


ASSETS = Path(__file__).resolve().parent / ".assets"
FONT_FILES = {
    "Barlow-SemiBold.ttf": "https://raw.githubusercontent.com/google/fonts/main/ofl/barlow/Barlow-SemiBold.ttf",
    "NotoSansTC.ttf": "https://raw.githubusercontent.com/google/fonts/main/ofl/notosanstc/NotoSansTC%5Bwght%5D.ttf",
}
ICON_PACKAGE = "https://registry.npmjs.org/@mdi/svg/-/svg-7.4.47.tgz"


def download(url, file):
    """Only leaves the file behind when it is complete."""
    print("Downloading", url)
    part = file.with_name(file.name + ".part")
    with urllib.request.urlopen(url) as answer:
        part.write_bytes(answer.read())
    part.replace(file)


def get_assets():
    """Downloads the fonts and icons that are missing."""
    ASSETS.mkdir(exist_ok=True)
    for name, url in FONT_FILES.items():
        if not (ASSETS / name).exists():
            download(url, ASSETS / name)
    icons = ASSETS / "icons"
    if not icons.exists():
        package, unpacked = ASSETS / "icons.tgz", ASSETS / "icons.part"
        download(ICON_PACKAGE, package)
        unpacked.mkdir(exist_ok=True)
        with tarfile.open(package) as archive:
            for item in archive:
                path = PurePosixPath(item.name)
                if item.isfile() and path.suffix == ".svg":
                    (unpacked / path.name).write_bytes(archive.extractfile(item).read())
        unpacked.rename(icons)
        package.unlink()
    return ASSETS, icons


if __name__ == "__main__":
    args = argparse.ArgumentParser()
    args.add_argument("--out", type=Path, help="write the drawings here and leave the documents alone")
    args = args.parse_args()
    fonts, ICONS = get_assets()
    FONTS.load(fonts)
    documents = not args.out
    OUT = args.out or OUT
    for CURRENT, (title, draw) in SCREENS.items():
        write(CURRENT, title, draw())
    CURRENT = None
    for path, (title, draw) in HARDWARE_TEST.items():
        write("hardware-test/" + path, title, draw())
    demos = pattern_demos()
    pictures = {"/".join((*folder_of(name), "states")): demo for name, demo in demos.items()} | overviews(demos)
    for path, (title, screens) in pictures.items():
        write("ui-library/" + path, title, *(body for _, body in screens), captions=[caption for caption, _ in screens])
    write("ui-library/ring/waiting/animated", "外圈：等待，實際速度", connecting(animated=True))
    write("ui-library/ring/alert/animated", "外圈：提醒，實際速度", flashing())
    for path, (title, times, draw) in FRAMES.items():
        write(path, title, *map(draw, times))
    for path, (title, screens) in steps().items():
        write(path, title, *(body for _, body in screens), captions=[caption for caption, _ in screens])
    T = THEMES["light"]
    for path in LIGHT_THEME:
        title, draw = SCREENS[path]
        write("light-theme/" + path.replace("/", "-"), title + "，淺色", draw())
    if documents:
        fill_documents()
