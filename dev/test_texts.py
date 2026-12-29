"""Checks that the fonts have every character of the texts on the device."""

from pathlib import Path
import re
import sys

import yaml

ROOT = Path(__file__).resolve().parent.parent
glyphs = {char for name in ("chinese", "simplified")
          for char in "".join(yaml.safe_load((ROOT / f"knobs/common/glyphs-{name}.yaml").read_text(encoding="utf-8")))}
missing = {}
for name in ("texts.h", "states.cpp", "style.h"):
    source = re.sub(r"//.*", "", (ROOT / "components/knob_remote" / name).read_text(encoding="utf-8"))
    for text in re.findall(r'"((?:[^"\\]|\\.)*)"', source):
        lost = {char for char in text if char > "\u2e7f" and char not in glyphs}
        if lost:
            missing[text] = "".join(sorted(lost))
for text, lost in missing.items():
    print(f"FAIL {text}: the fonts do not have {lost}")
print("All passed" if not missing else f"{len(missing)} failed")
sys.exit(bool(missing))
