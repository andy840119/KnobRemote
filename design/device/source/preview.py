"""Puts the drawings of one situation on one picture, to look at a style before and while changing it.

    python preview.py                          lists the situations
    python preview.py slider ring-level        draws them, numbered, one picture per situation
    python preview.py slider --compare         the drawings that differ from the last commit, before and after
    python preview.py --compare                the same for every drawing
    python preview.py slider --version A=<folder> --version B=<folder>
                                               compares versions that build.py --out has written

A situation is a name from SITUATIONS, a folder (control/slider, or just slider), or a component
(ring-level). A component also shows every screen that uses it.

Every picture is an SVG. If Chrome or Chromium is found, there is a PNG too. Set CHROME to its path if
it is not found. Nothing in design/ is changed.
"""
import argparse
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path
from xml.sax.saxutils import escape, unescape

OUT = Path(__file__).resolve().parent.parent
SCREEN = 160  # width of one screen, as in the documents
GAP, LINE, SHEET = 16, 16, 5 * SCREEN + 80

# name: title, drawings. A * stands for any part of a file name, ** for any folder.
SITUATIONS = {
    "overview": ("一眼看完整體風格", [
        "home/light", "panel/lights", "panel/climate", "control/slider/full-screen", "control/select/full-screen",
        "control/color/full-screen", "control/date-time/date", "control/switch/on", "control/button/trigger", "control/plus-minus/full-screen",
        "control/sensor/full-screen", "control/weather/full-screen", "settings/list", "apps/countdown/running", "system/connecting/full-screen"]),
    "adjust": ("轉旋鈕調整數值", [
        "control/slider/full-screen", "control/slider/low", "control/slider/temperature", "control/slider/color-temperature", "control/color/full-screen",
        "control/plus-minus/full-screen", "control/plus-minus/increase", "control/date-time/date", "settings/brightness", "apps/countdown/set"]),
    "choose": ("從幾個選項裡選一個", ["control/select/full-screen", "control/select/first", "control/select/last", "control/select/many", "settings/list*"]),
    "trigger": ("執行動作、開和關", ["control/button/hold", "control/button/trigger", "control/switch/on", "control/switch/off"]),
    "apply": ("要按套用才送出", ["control/*/apply", "control/date-time/date", "control/date-time/time", "control/date-time/datetime", "control/*/steps-apply"]),
    "read-only": ("只能看的內容", ["control/sensor/states", "control/binary-sensor/states", "control/event/states", "control/device-tracker/states", "control/weather/days"]),
    "status": ("裝置狀態和提醒", ["system/*/*", "apps/countdown/alert"]),
    "panels": ("所有 panel，以及每種 control 在 panel 的樣子", ["panel/*", "control/*/*panel*"]),
    "combinations": ("外圈、中間、按鈕怎麼組合", ["ui-library/parts", "ui-library/ring/overview", "ui-library/middle/overview", "ui-library/ring-bottom/button/states"]),
    "animations": ("動畫的分格圖", ["**/*frames"]),
    "light-theme": ("淺色", ["light-theme/*"]),
}


def matching(pattern):
    """The drawings that match, without the icons and previews in source/."""
    return sorted(file for file in OUT.glob(pattern + ".svg") if file.relative_to(OUT).parts[0] != "source")


def drawings(patterns):
    """Existing drawings, in the order of the patterns, without repeats."""
    found = {}
    for pattern in patterns:
        files = matching(pattern)
        if not files:
            sys.exit(f"No drawing matches {pattern}")
        found.update(dict.fromkeys(file.relative_to(OUT).as_posix()[:-4] for file in files))
    return list(found)


def folders():
    """Every folder with drawings, except those in SITUATIONS."""
    return sorted({file.parent.relative_to(OUT).as_posix() for file in matching("**/*")} - {"."} - set(SITUATIONS))


def title_of(folder):
    readme = OUT / folder / "README.md"
    return readme.read_text(encoding="utf-8").split("\n", 1)[0].lstrip("# ") if readme.exists() else folder


def users(folder):
    """The screens in the list of users that build.py writes into the README of a component."""
    readme = OUT / folder / "README.md"
    part = re.search(r"<!-- used-by .*?<!-- end -->", readme.read_text(encoding="utf-8"), re.S) if readme.exists() else None
    links = re.findall(r"\]\(([^)]+)\.svg\)", part[0]) if part else []
    return [Path(os.path.normpath(readme.parent / link)).relative_to(OUT).as_posix() for link in links]


def situation(name):
    """The title and the drawings."""
    if name in SITUATIONS:
        title, patterns = SITUATIONS[name]
        return title, drawings(patterns)
    known = folders()
    matches = [f for f in known if f == name.strip("/")] or [f for f in known if f in ("control/" + name, component_folder(name))] or [f for f in known if f.endswith("/" + name)]
    if not matches:
        sys.exit(f"Unknown situation: {name}. Run preview.py without arguments for the list.")
    if len(matches) > 1:
        sys.exit(f"{name} can be: {', '.join(matches)}")
    folder = matches[0]
    # A category of components has its overview, and the drawings of every component in it
    own = drawings([folder + "/*"])
    if folder.count("/") == 1 and folder.startswith("ui-library/"):
        own = drawings([folder + "/**/*"])
    return title_of(folder), list(dict.fromkeys(own + users(folder)))


def component_folder(name):
    """ring-bottom-button is in ui-library/ring-bottom/button."""
    for category in sorted((p.name for p in (OUT / "ui-library").iterdir() if p.is_dir()), key=len, reverse=True):
        if name == category:
            return "ui-library/" + category
        if name.startswith(category + "-"):
            return f"ui-library/{category}/{name[len(category) + 1:]}"
    return None


def read(source, path):
    """The drawing in a folder, or in a commit. None if it is not there."""
    if source is None:
        source = OUT
    if Path(source).is_dir():
        file = Path(source) / f"{path}.svg"
        return file.read_text(encoding="utf-8") if file.exists() else None
    result = subprocess.run(["git", "show", f"{source}:./{path}.svg"], cwd=OUT, capture_output=True)
    return result.stdout.decode("utf-8") if result.returncode == 0 else None


def placed(svg, x, y):
    """The drawing at this place of the sheet, with its width and height."""
    left, top, width, height = map(float, re.search(r'viewBox="([^"]+)"', svg)[1].split())
    scale = SCREEN / 376
    tag = f'<svg x="{x:g}" y="{y:g}" width="{width * scale:.1f}" height="{height * scale:.1f}" viewBox="{left:g} {top:g} {width:g} {height:g}">'
    return re.sub(r"<svg [^>]*>", tag, svg, count=1), width * scale, height * scale


def text(x, y, content, size=13, color="#57606a"):
    return f'<text x="{x:g}" y="{y:g}" font-size="{size}" fill="{color}">{escape(content)}</text>\n'


def lines(content, width, size=12):
    """Splits a label, so that it is not wider than its drawing. Chinese has no spaces to split at."""
    parts, used = [""], 0
    for word in re.findall(r"[ -~]+?(?:\s|(?=[^ -~])|$)|.", content):
        wide = sum(size * (0.56 if char < "\x7f" else 1) for char in word)
        if used + wide > width and parts[-1] and word not in "，。、：）」":
            parts.append("")
            used = 0
        parts[-1] += word
        used += wide
    return parts


def title_in(svg):
    return unescape(re.search(r"<title>(.*?)</title>", svg)[1])


def sheet(title, blocks):
    """blocks: rows of (label or None, drawing). Blocks follow each other from left to right."""
    body, x, y, tallest = text(GAP, 34, title, 20, "#1f2328"), GAP, 56, 0
    for number, rows in enumerate(blocks, 1):
        wide = max(placed(svg, 0, 0)[1] for _, svg in rows)
        label = lines(f"{number}. {title_in(rows[-1][1])}", wide)
        drawn = "".join(text(0, 12 + LINE * i, line, 12) for i, line in enumerate(label))
        below = LINE * max(len(label), 3 if wide < SCREEN + 1 else 1) + 4  # single screens stay in line
        for row_label, svg in rows:
            if row_label:
                drawn += text(0, below + 12, row_label, 13, "#1f2328")
                below += 20
            picture, _, height = placed(svg, 0, below)
            drawn, below = drawn + picture, below + height + 6
        if x > GAP and x + wide > SHEET:
            x, y, tallest = GAP, y + tallest + GAP, 0
        body += f'<g transform="translate({x:g} {y:g})">{drawn}</g>\n'
        x, tallest = x + wide + 6.8, max(tallest, below)
    width, height = SHEET + GAP, round(y + tallest + GAP)
    return (
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" viewBox="0 0 {width} {height}" '
        f'font-family="\'Noto Sans TC\', \'PingFang TC\', \'Microsoft JhengHei\', sans-serif">\n'
        f'<rect width="{width}" height="{height}" fill="#ffffff"/>\n{body}</svg>\n'
    ), width, height


def browser():
    names = ("google-chrome", "chromium", "chromium-browser", "chrome", "msedge")
    places = ("/opt/pw-browsers/chromium", "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome", "C:/Program Files/Google/Chrome/Application/chrome.exe")
    return os.environ.get("CHROME") or next(filter(None, map(shutil.which, names)), None) or next((p for p in places if Path(p).is_file()), None)


def save(folder, name, picture):
    svg, width, height = picture
    folder.mkdir(parents=True, exist_ok=True)
    file = folder / f"{name.strip('/').replace('/', '-')}.svg"
    file.write_text(svg, encoding="utf-8")
    chrome = browser()
    if chrome:
        png = file.with_suffix(".png")
        png.unlink(missing_ok=True)
        subprocess.run([
            chrome, "--headless", "--no-sandbox", "--disable-background-networking", "--disable-component-update", "--hide-scrollbars", "--force-device-scale-factor=2",
            f"--window-size={width},{height}", f"--screenshot={png}", file.as_uri(),
        ], capture_output=True)
        if png.exists():
            file = png
    print(file)


def show_list():
    print("Situations:")
    for name, (title, _) in SITUATIONS.items():
        print(f"  {name:14}{title}")
    print("\nFolders and components:")
    for folder in folders():
        name = folder.removeprefix("ui-library/").replace("/", "-") if folder.startswith("ui-library/") else folder
        print(f"  {name:26}{title_of(folder)}")


def main():
    args = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    args.add_argument("situations", nargs="*")
    args.add_argument("--compare", action="store_true", help="show what differs from the last commit")
    args.add_argument("--version", action="append", default=[], metavar="LABEL=SOURCE", help="a folder or a commit to compare with; can be repeated")
    args.add_argument("--save", type=Path, default=OUT / "source" / "preview", help="where the pictures go")
    args = args.parse_args()
    versions = [tuple(v.split("=", 1)) for v in args.version]
    if any(len(v) != 2 for v in versions):
        sys.exit("--version needs LABEL=SOURCE")
    if args.compare:
        versions += [("修改後", None)]
    if versions:
        versions.insert(0, ("修改前", "HEAD"))
    if not args.situations and not versions:
        return show_list()
    for name in args.situations or ["changed"]:
        title, paths = ("所有改變的圖", drawings(["**/*"])) if name == "changed" else situation(name)
        found = []
        for path in paths:
            rows = [(label, read(source, path)) for label, source in versions or [(None, None)]]
            if not versions or len({svg for _, svg in rows}) > 1:
                found.append((path, [(label, svg) for label, svg in rows if svg]))
        if not found:
            print(f"{name}: nothing differs")
            continue
        found.sort(key=lambda item: placed(item[1][0][1], 0, 0)[1] > SCREEN + 1)  # single screens first, side by side
        save(args.save, name + ("-compare" if versions else ""), sheet(title, [rows for _, rows in found]))
        for number, (path, _) in enumerate(found, 1):
            print(f"  {number}. {path}")


if __name__ == "__main__":
    main()
