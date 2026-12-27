"""Draws every device screen as an SVG on the 360 x 360 design canvas.

Text is converted to outlines, so the drawings look the same on every computer.
Only shapes that LVGL can draw are used: arcs, circles, rounded rectangles, labels and icons.

    pip install fonttools
    python build.py --fonts <folder> --icons <folder>

  --fonts  Barlow-SemiBold.ttf and NotoSansTC[wght].ttf from github.com/google/fonts (OFL)
  --icons  the svg folder of the npm package @mdi/svg 7.4.47 (Apache 2.0)
"""
import argparse
import colorsys
import math
import re
from functools import lru_cache
from pathlib import Path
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

# Panel ring and full-screen ring: outer radius, width
RING_R, RING_W = 178, 64
ARC_R, ARC_W = 176, 22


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


def track(hue):
    if hue is NONE:
        return T["raised"]
    light = T is THEMES["light"]
    return hexa(colorsys.hls_to_rgb(hue / 360, 0.72 if light else 0.27, 0.45))


ON_ACTIVE = "#000000"  # text and icons on an active colour


# ---------------------------------------------------------------- shapes


def polar(angle, r):
    a = math.radians(angle)
    return C + r * math.sin(a), C - r * math.cos(a)


def circle(x, y, r, fill="none", stroke=None, width=0, opacity=None):
    s = f' stroke="{stroke}" stroke-width="{width}"' if stroke else ""
    o = f' opacity="{opacity}"' if opacity else ""
    return f'<circle cx="{x:g}" cy="{y:g}" r="{r:g}" fill="{fill}"{s}{o}/>'


def pill(x, y, w, h, fill, stroke=None, width=0, r=None):
    s = f' stroke="{stroke}" stroke-width="{width}"' if stroke else ""
    r = h / 2 if r is None else r
    return f'<rect x="{x - w / 2:g}" y="{y - h / 2:g}" width="{w:g}" height="{h:g}" rx="{r:g}" fill="{fill}"{s}/>'


def arc(start, end, outer, width, color, rounded=False):
    """Same as lv_arc: start and end in degrees, clockwise from the top."""
    if end - start >= 360:
        return circle(C, C, outer - width / 2, stroke=color, width=width)
    r = outer - width / 2
    x0, y0 = polar(start, r)
    x1, y1 = polar(end, r)
    big = int(end - start > 180)
    cap = ' stroke-linecap="round"' if rounded else ""
    return (
        f'<path d="M{x0:.1f} {y0:.1f}A{r:g} {r:g} 0 {big} 1 {x1:.1f} {y1:.1f}" '
        f'fill="none" stroke="{color}" stroke-width="{width:g}"{cap}/>'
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


def number(x, y, value, unit, size, color, unit_color=None):
    """A large value with its unit on the same baseline, centred together."""
    if not unit:
        return text(x, y, value, size, color)
    small = M if size >= XL else S
    gap = size * 0.06
    a, b = text_width(value, size), text_width(unit, small)
    left = x - (a + gap + b) / 2
    dy = 0.355 * (size - small)
    if unit.startswith("°"):
        dy = -dy  # degrees sit at the top
    return text(left, y, value, size, color, "start") + text(
        left + a + gap, y + dy, unit, small, unit_color or T["muted"], "start"
    )


ICONS = Path()


@lru_cache(None)
def icon_path(name):
    return re.search(r' d="([^"]+)"', (ICONS / f"{name}.svg").read_text()).group(1)


def icon(x, y, name, size, color):
    k = size / 24
    return f'<path transform="translate({x - size / 2:.1f} {y - size / 2:.1f}) scale({k:.4g})" d="{icon_path(name)}" fill="{color}"/>'


def faded(content, opacity):
    return f'<g opacity="{opacity}">{content}</g>'


# ---------------------------------------------------------------- shared parts


def bottom_button(label):
    """OK or Back: a segment at the bottom edge, with the shape and place of the panel's back button."""
    return arc(151, 209, RING_R, RING_W, T["raised"]) + text(C, C + 146, label, S, T["text"])


def ok():
    return bottom_button("OK")


def apply_back(hue):
    return pill(C, 202, 148, 60, fill(hue)) + text(C, 202, "套用", S, ON_ACTIVE) + bottom_button("返回")


def dial(level, hue, before=None):
    """The ring of a full-screen slider: 270 degrees, open at the bottom for the button."""
    end = 225 + 270 * level
    out = arc(225, 495, ARC_R, ARC_W, track(hue), True)
    out += arc(225, end, ARC_R, ARC_W, active(hue), True)
    if before is not None:  # the value the device still has, while a change is not applied
        x, y = polar(225 + 270 * before, ARC_R - ARC_W / 2)
        out += circle(x, y, 6, T["text"])
    return out + thumb(end)


def thumb(angle):
    x, y = polar(angle, ARC_R - ARC_W / 2)
    return circle(x, y, 15, T["text"], T["bg"], 5)


def page_dots(count, current):
    out = ""
    step = min(7, 100 / count)
    for i in range(count):
        x, y = polar(180 - (i - (count - 1) / 2) * step, 164)
        out += circle(x, y, 6 if i == current else 3.5, active(HOME) if i == current else T["muted"])
    return out


# ---------------------------------------------------------------- Home


def info_card(name, icon_name, hue, value, unit, sub, page):
    out = icon(C, 70, icon_name, 56, active(hue)) + text(C, 118, name, S, T["muted"])
    if unit is None:
        out += text(C, 190, value, M, T["text"])
    else:
        out += number(C, 190, value, unit, XL, T["text"])
    if sub:
        out += text(C, 262, sub, S, T["muted"])
    return out + page_dots(6, page)


# ---------------------------------------------------------------- Panel


def segment(angle, width, hue, icon_name, value=None, level=None, on=False, swatch=None, current=False):
    a, b = angle - width / 2 + 1, angle + width / 2 - 1
    fg = ON_ACTIVE if on else T["text"]
    out = arc(a, b, RING_R, RING_W, fill(hue) if on else inactive(hue))
    r = RING_R - RING_W / 2
    if level is not None:
        out += arc(a, b, RING_R, 9, track(hue)) + arc(a, a + (b - a) * level, RING_R, 9, active(hue))
        r -= 4
    x, y = polar(angle, r)
    tint = fg if on else active(hue)
    if value is None and swatch is None:
        out += icon(x, y, icon_name, 36, tint)
    elif abs(math.cos(math.radians(angle))) > 0.7:
        w = 32 + 6 + text_width(value, S)
        out += icon(x - w / 2 + 16, y, icon_name, 32, tint) + text(x - w / 2 + 38, y, value, S, fg, "start")
    else:
        out += icon(x, y - 17, icon_name, 32, tint)
        out += circle(x, y + 18, 11, swatch, "#ffffff", 3) if swatch else text(x, y + 17, value, S, fg)
    if current:
        out += outline(a, b, RING_R, RING_W, T["text"], 5)
    return out


def back(panels=1, shown=0):
    out = arc(151, 209, RING_R, RING_W, T["surface"])
    if panels == 1:
        return out + icon(C, C + 146, "home-variant", 36, T["text"])
    out += icon(C, C + 140, "home-variant", 32, T["text"])
    for i in range(panels):
        out += circle(C + (i - (panels - 1) / 2) * 16, C + 167, 4.5, T["text"] if i == shown else T["muted"])
    return out


CENTER_R = 106


def center(hue, on, content, current=False):
    out = circle(C, C, CENTER_R, fill(hue) if on else inactive(hue))
    if current:
        out += circle(C, C, CENTER_R - 2.5, stroke=T["text"], width=5)
    return out + content


def center_switch(hue, on, name, icon_on, icon_off, current=False):
    fg = ON_ACTIVE if on else T["text"]
    content = (
        icon(C, 126, icon_on if on else icon_off, 60, fg if on else active(hue))
        + text(C, 188, "開啟" if on else "關閉", M, fg)
        + text(C, 230, name, S, fg)
    )
    return center(hue, on, content, current)


def lights_panel(on=True, current=None):
    lv = (0.8, 0.35) if on else (0, 0)
    return (
        segment(0, 100, LIGHT, "brightness-6", "80%" if on else "—", lv[0], current=current == 0)
        + segment(100, 100, LIGHT, "palette", swatch="#ff8a3d" if on else T["raised"], current=current == 3)
        + segment(260, 100, LIGHT, "thermometer", "4000" if on else "—", lv[1], current=current == 2)
        + back()
        + center_switch(LIGHT, on, "臥室燈", "lightbulb-on", "lightbulb-off", current == 1)
    )


def climate_panel():
    c = text(C, 134, "目前溫度", S, T["muted"]) + number(C, 192, "27.5", "°C", L, T["text"])
    return (
        segment(0, 100, CLIMATE, "thermometer", "26°", 0.6)
        + segment(100, 100, CLIMATE, "fan", "自動")
        + segment(260, 100, CLIMATE, "snowflake", "冷氣", on=True)
        + back()
        + center(NONE, False, c)
    )


def remote_panel(shown=0):
    c = icon(C, 134, "brightness-6", 52, active(LIGHT)) + text(C, 230, "亮度", S, T["text"])
    c += icon(C - 48, 186, "minus", 56, T["text"]) + icon(C + 48, 186, "plus", 56, T["text"])
    return (
        segment(240, 60, LIGHT, "lightbulb-on")
        + segment(300, 60, LIGHT, "lightbulb-off")
        + segment(0, 60, LIGHT, "lightbulb-night")
        + segment(60, 60, LIGHT, "sync")
        + segment(120, 60, LIGHT, "thermometer")
        + back(2, shown)
        + center(LIGHT, False, c)
    )


# ---------------------------------------------------------------- full-screen UI


def slider(name, value, unit, level, hue, applied=True, before=None, ring=None):
    out = ring or dial(level, hue, before)
    if applied:
        return out + text(C, 84, name, S, T["muted"]) + number(C, 170, value, unit, XL, T["text"]) + ok()
    return out + text(C, 66, name, S, T["muted"]) + number(C, 122, value, unit, L, T["text"]) + apply_back(hue)


def warm_cool_ring(level):
    stops = [(255, 160, 64), (255, 240, 225), (120, 180, 255)]
    out, n = "", 54
    for i in range(n):
        t = i / (n - 1) * 2
        a, b = stops[int(min(t, 1.999))], stops[int(min(t, 1.999)) + 1]
        f = t - int(min(t, 1.999))
        color = hexa([(p + (q - p) * f) / 255 for p, q in zip(a, b)])
        start = 225 + 270 * i / n
        if i in (0, n - 1):  # round ends
            out += arc(start + (0 if i == 0 else 4.9), start + (0.1 if i == 0 else 5), ARC_R, ARC_W, color, True)
        out += arc(start, start + 270 / n + (0.4 if i < n - 1 else 0), ARC_R, ARC_W, color)
    return out + thumb(225 + 270 * level)


def color_screen(name, hue, applied=True):
    # All hues from 0 to 360, squeezed into 270 degrees to leave room for the button.
    shades = [hexa(colorsys.hls_to_rgb(h / 360, 0.55, 1)) for h in range(0, 361, 5)]
    size = 270 / len(shades)
    out = arc(225, 225.1, ARC_R, ARC_W, shades[0], True) + arc(494.9, 495, ARC_R, ARC_W, shades[-1], True)
    for i, shade in enumerate(shades):
        out += arc(225 + i * size, min(225 + (i + 1) * size + 0.4, 495), ARC_R, ARC_W, shade)
    here = hexa(colorsys.hls_to_rgb(hue / 360, 0.55, 1))
    out += circle(*polar(225 + 270 * hue / 360, ARC_R - ARC_W / 2), 12, here, "#ffffff", 5)
    if applied:
        return out + text(C, 72, name, S, T["muted"]) + circle(C, 168, 62, here) + ok()
    return out + text(C, 66, name, S, T["muted"]) + circle(C, 122, 36, here) + apply_back(hue)


def select(name, options, at, hue, applied=True):
    n = len(options)
    size = 270 / n
    out = "".join(
        arc(225 + i * size + 1.5, 225 + (i + 1) * size - 1.5, ARC_R, ARC_W, active(hue) if i == at else track(hue))
        for i in range(n)
    )
    prev = options[at - 1] if at else ""
    after = options[at + 1] if at + 1 < n else ""
    if applied:
        out += text(C, 66, name, S, T["muted"])
        return out + text(C, 118, prev, S, T["muted"]) + text(C, 170, options[at], M, T["text"]) + text(
            C, 222, after, S, T["muted"]
        ) + ok()
    # Apply is in the middle, so the neighbours move to the sides of the current option.
    out += text(C, 66, name, S, T["muted"]) + text(C, 122, options[at], M, T["text"])
    half = text_width(options[at], M) / 2 + 20
    out += text(C - half, 122, prev, S, T["muted"], "end") + text(C + half, 122, after, S, T["muted"], "start")
    return out + apply_back(hue)


def plus_minus(name, hue, turned=0):
    out = text(C, 84, name, S, T["muted"])
    for side, sign, start, end in ((-1, "minus", 225, 355), (1, "plus", 5, 135)):
        lit = side == turned
        out += arc(start, end, ARC_R, ARC_W, active(hue) if lit else track(hue), True)
        out += circle(C + side * 66, 176, 56, fill(hue) if lit else inactive(hue))
        out += icon(C + side * 66, 176, sign, 72, ON_ACTIVE if lit else T["text"])
    return out + ok()


def fields(y, parts, size, selected, hue):
    """Numbers that are picked one at a time. The selected one has a filled background."""
    widths = [text_width(p, size) for p in parts]
    pad = [size * (0.08 if p in "/:" else 0.13) for p in parts]
    x = C - (sum(widths) + 2 * sum(pad)) / 2
    out = ""
    for i, part in enumerate(parts):
        w = widths[i] + 2 * pad[i]
        if i == selected:
            out += pill(x + w / 2, y, w, size * 1.12, fill(hue), r=12)
        color = ON_ACTIVE if i == selected else T["muted"] if part in "/:" else T["text"]
        out += text(x + w / 2, y, part, size, color)
        x += w
    return out


def picker(name, rows, level, hue):
    out = dial(level, hue) + text(C, 60, name, S, T["muted"]) if len(rows) == 1 else dial(level, hue)
    for y, parts, size, selected in rows:
        out += fields(y, parts, size, selected, hue)
    return out + (text(C, 48, name, S, T["muted"]) if len(rows) > 1 else "") + apply_back(hue)


def button_hold(name, icon_name, hue):
    out = circle(C, C, 174, stroke=track(hue), width=8)
    out += icon(C, 128, icon_name, 96, active(hue)) + text(C, 208, name, M, T["text"])
    return out + text(C, 264, "轉動旋鈕觸發", S, T["muted"])


def button_flash(name, icon_name, hue):
    out = circle(C, C, 170, stroke=active(hue), width=16)
    out += circle(C, C, 146, stroke=active(hue), width=10, opacity=0.45)
    out += circle(C, C, 126, stroke=active(hue), width=6, opacity=0.2)
    return out + icon(C, 142, icon_name, 96, active(hue)) + text(C, 222, name, M, T["text"])


def switch(name, on, hue, icon_on, icon_off):
    fg = ON_ACTIVE if on else T["text"]
    out = circle(C, C, 180, fill(hue)) if on else circle(C, C, 174, stroke=track(hue), width=8)
    out += text(C, 66, name, S, fg if on else T["muted"])
    out += icon(C, 160, icon_on if on else icon_off, 120, fg if on else track(hue))
    return out + text(C, 264, "開啟" if on else "關閉", M, fg)


def read_only(content):
    """A card over the dimmed panel. The dimmed ring is the area outside, which closes the card."""
    return faded(climate_panel(), 0.3) + circle(C, C, 138, T["surface"], T["raised"], 3) + content


def reading(name, icon_name, hue, value, unit=None, sub=None):
    y = C if sub else C + 18  # two lines sit a little lower than three
    out = icon(C, y - 82, icon_name, 56, active(hue)) + text(C, y - 34, name, S, T["muted"])
    out += number(C, y + 20, value, unit, L, T["text"]) if unit else text(C, y + 14, value, M, T["text"])
    return read_only(out + (text(C, y + 64, sub, S, T["muted"]) if sub else ""))


def weather():
    out = icon(136, 94, "weather-partly-cloudy", 72, active(LIGHT))
    out += number(222, 96, "28", "°", L, T["text"]) + text(C, 144, "多雲", S, T["muted"])
    days = (("四", "31°", "weather-sunny", LIGHT), ("五", "24°", "weather-rainy", CLIMATE), ("六", "27°", "weather-cloudy", NONE))
    for i, (day, high, name, hue) in enumerate(days):
        x = C + (i - 1) * 70
        out += text(x, 182, day, S, T["muted"]) + icon(x, 214, name, 36, active(hue)) + text(x, 246, high, S, T["text"])
    return read_only(out)


# ---------------------------------------------------------------- settings and tools


def settings(selected=None):
    out = ""
    rows = ((92, 228, "brightness-6", "亮度", "70%"), (172, 304, "volume-high", "聲音", "開"), (252, 264, "timer-outline", "倒數", "05:00"))
    for i, (y, w, name, label, value) in enumerate(rows):
        out += pill(C, y, w, 68, T["surface"], T["text"] if i == selected else None, 5)
        out += icon(C - w / 2 + 36, y, name, 32, active(HOME)) + text(C - w / 2 + 62, y, label, S, T["text"], "start")
        out += text(C + w / 2 - 24, y, value, S, T["muted"], "end")
    return out + icon(C, 320, "chevron-up", 40, T["muted"])


def countdown(value, level, state):
    hue = LIGHT if state == "paused" else HOME
    label = {"set": "倒數計時", "running": "倒數中", "paused": "已暫停"}[state]
    out = arc(0, 360, ARC_R, ARC_W, track(hue)) + arc(0, 360 * level, ARC_R, ARC_W, active(hue), True)
    if state == "set":
        out += thumb(360 * level)
    out += text(C, 84, label, S, T["muted"]) + text(C, 166, value, XL, T["text"])
    out += circle(C, 268, 36, fill(hue) if state != "running" else T["raised"])
    fg = T["text"] if state == "running" else ON_ACTIVE
    return out + icon(C, 268, "pause" if state == "running" else "play", 48, fg)


def alert():
    out = circle(C, C, 180, fill(DANGER)) + icon(C, 118, "bell-ring", 112, ON_ACTIVE)
    return out + text(C, 212, "時間到", M, ON_ACTIVE) + text(C, 264, "碰一下停止", S, ON_ACTIVE)


# ---------------------------------------------------------------- system


def offline_home():
    """The value is left out, because it may be out of date."""
    out = faded(icon(C, 70, "lightbulb-on", 56, active(LIGHT)) + text(C, 118, "臥室燈", S, T["text"]), 0.5)
    out += pill(C, 190, 214, 72, fill(DANGER)) + icon(106, 190, "wifi-off", 44, ON_ACTIVE)
    return out + text(138, 190, "已斷線", M, ON_ACTIVE, "start") + page_dots(6, 0)


def offline_panel():
    """Controls are dimmed. The back button still works."""
    out = faded(lights_panel(False), 0.35) + arc(151, 209, RING_R, RING_W, T["bg"]) + back()
    out += circle(C, C, CENTER_R, fill(DANGER)) + icon(C, 146, "wifi-off", 72, ON_ACTIVE)
    return out + text(C, 216, "已斷線", M, ON_ACTIVE)


def connecting():
    out = arc(0, 360, ARC_R, ARC_W, track(HOME)) + arc(0, 90, ARC_R, ARC_W, active(HOME), True)
    return out + icon(C, 144, "wifi-sync", 96, active(HOME)) + text(C, 230, "連線中", M, T["text"])


def empty():
    out = icon(C, 84, "monitor-dashboard", 72, active(HOME)) + text(C, 150, "尚未設定", M, T["text"])
    out += text(C, 206, "用瀏覽器開啟", S, T["muted"])
    return out + text(C, 246, "knobremote.local", S, T["text"])


# ---------------------------------------------------------------- files

SCREENS = {
    "home/light": ("Home，燈光的 info card", lambda: info_card("臥室燈", "lightbulb-on", LIGHT, "80", "%", "4000 K", 0)),
    "home/light-off": ("Home，燈光關閉", lambda: info_card("臥室燈", "lightbulb-off", NONE, "關閉", None, None, 0)),
    "home/climate": ("Home，冷氣的 info card", lambda: info_card("冷氣", "snowflake", CLIMATE, "26", "°C", "目前 27.5°", 1)),
    "home/button": ("Home，情境的 info card", lambda: info_card("情境", "movie-open", SCENE, "電影模式", None, None, 3)),
    "panel/lights": ("Lights panel，燈光開啟", lambda: lights_panel()),
    "panel/lights-off": ("Lights panel，燈光關閉", lambda: lights_panel(False)),
    "panel/lights-knob-ux": ("Lights panel，Knob UX，目前的 control 是亮度", lambda: lights_panel(current=0)),
    "panel/lights-knob-ux-center": ("Lights panel，Knob UX，目前的 control 是開關", lambda: lights_panel(current=1)),
    "panel/climate": ("Climate panel", climate_panel),
    "panel/ceiling-light-remote": ("吸頂燈遙控器 panel，共兩個 panel", remote_panel),
    "control/slider": ("Slider，勾選 Immediately-Apply", lambda: slider("亮度", "80", "%", 0.8, LIGHT)),
    "control/slider-apply": ("Slider，不勾選 Immediately-Apply", lambda: slider("亮度", "80", "%", 0.8, LIGHT, False, 0.45)),
    "control/slider-temperature": ("Slider，目標溫度", lambda: slider("目標溫度", "26", "°C", 0.6, CLIMATE)),
    "control/slider-color-temperature": ("Slider，色溫", lambda: slider("色溫", "4000", "K", 0.35, LIGHT, ring=warm_cool_ring(0.35))),
    "control/plus-minus": ("Plus / Minus Slider，還沒轉動", lambda: plus_minus("亮度", LIGHT)),
    "control/plus-minus-increase": ("Plus / Minus Slider，往右轉一格", lambda: plus_minus("亮度", LIGHT, 1)),
    "control/switch-on": ("Switch，開啟", lambda: switch("臥室燈", True, LIGHT, "lightbulb-on", "lightbulb-off")),
    "control/switch-off": ("Switch，關閉", lambda: switch("臥室燈", False, LIGHT, "lightbulb-on", "lightbulb-off")),
    "control/button-hold": ("Button，按住時", lambda: button_hold("電影模式", "movie-open", SCENE)),
    "control/button-trigger": ("Button，觸發時光圈擴散", lambda: button_flash("電影模式", "movie-open", SCENE)),
    "control/select": ("Select 和 Text-select，勾選 Immediately-Apply", lambda: select("模式", ["關閉", "冷氣", "除濕", "送風", "暖氣"], 1, CLIMATE)),
    "control/select-apply": ("Select 和 Text-select，不勾選 Immediately-Apply", lambda: select("模式", ["關閉", "冷氣", "除濕", "送風", "暖氣"], 1, CLIMATE, False)),
    "control/color": ("Color，勾選 Immediately-Apply", lambda: color_screen("顏色", 24)),
    "control/color-apply": ("Color，不勾選 Immediately-Apply", lambda: color_screen("顏色", 24, False)),
    "control/date": ("Date，選到月", lambda: picker("日期", [(116, ["2026", "/", "12", "/", "31"], 44, 2)], 1, FAN)),
    "control/time": ("Time，選到小時", lambda: picker("時間", [(118, ["07", ":", "30"], 60, 0)], 7 / 23, FAN)),
    "control/datetime": ("Datetime，選到分鐘", lambda: picker("日期時間", [(84, ["2026", "/", "12", "/", "31"], 32, None), (132, ["07", ":", "30"], 48, 2)], 30 / 59, FAN)),
    "control/sensor": ("Sensor", lambda: reading("濕度", "water-percent", SENSOR, "58", "%")),
    "control/binary-sensor": ("Binary Sensor", lambda: reading("窗戶", "window-closed-variant", SENSOR, "關閉")),
    "control/event": ("Event", lambda: reading("床頭按鍵", "gesture-tap-button", SENSOR, "按一下", sub="3 分鐘前")),
    "control/device-tracker": ("Device tracker", lambda: reading("手機", "home-account", SENSOR, "在家")),
    "control/weather": ("Weather", weather),
    "settings/list": ("設定與小工具", settings),
    "settings/list-knob-ux": ("設定與小工具，Knob UX，選到亮度", lambda: settings(0)),
    "settings/brightness": ("螢幕亮度", lambda: slider("螢幕亮度", "70", "%", 0.7, HOME)),
    "settings/countdown-set": ("倒數計時，設定時間", lambda: countdown("05:00", 5 / 60, "set")),
    "settings/countdown-running": ("倒數計時，倒數中", lambda: countdown("03:20", 200 / 300, "running")),
    "settings/countdown-paused": ("倒數計時，暫停", lambda: countdown("03:20", 200 / 300, "paused")),
    "settings/countdown-alert": ("倒數計時，時間到", alert),
    "system/offline-home": ("Home，已斷線", offline_home),
    "system/offline-panel": ("Panel，已斷線", offline_panel),
    "system/connecting": ("開機連線中", connecting),
    "system/not-configured": ("還沒有任何 page", empty),
}

LIGHT_THEME = [
    "home/light", "panel/lights", "panel/climate", "control/slider", "control/slider-apply",
    "control/plus-minus-increase", "control/switch-on", "control/button-trigger",
]


def write(path, title, draw):
    body = draw()
    svg = (
        f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="-8 -8 376 376" role="img" aria-label={quoteattr(title)}>\n'
        f"<title>{title}</title>\n"
        '<circle cx="180" cy="180" r="184" fill="#0b0c0e" stroke="#6b737d" stroke-width="2"/>\n'
        '<clipPath id="screen"><circle cx="180" cy="180" r="180"/></clipPath>\n'
        f'<g clip-path="url(#screen)">\n{circle(C, C, 180, T["bg"])}\n{body}\n</g>\n</svg>\n'
    ).replace("><", ">\n<")
    file = OUT / f"{path}.svg"
    file.parent.mkdir(parents=True, exist_ok=True)
    file.write_text(svg, encoding="utf-8")


if __name__ == "__main__":
    args = argparse.ArgumentParser()
    args.add_argument("--fonts", required=True)
    args.add_argument("--icons", required=True)
    args = args.parse_args()
    FONTS.load(args.fonts)
    ICONS = Path(args.icons)
    for path, (title, draw) in SCREENS.items():
        write(path, title, draw)
    T = THEMES["light"]
    for path in LIGHT_THEME:
        title, draw = SCREENS[path]
        write("light-theme/" + path.replace("/", "-"), title + "，淺色", draw)
