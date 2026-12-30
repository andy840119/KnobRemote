"""Writes the character lists of the device fonts to knobs/common/.

    pip install fonttools
    python dev/build_glyphs.py NotoSansTC.ttf

The font file is only read to leave out characters that it does not have.
Run it again after changing components/knob_remote/icons.json or shade-icons.json.
"""

import json
from pathlib import Path
import sys

from fontTools.ttLib import TTFont

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "knobs" / "common"
PUNCTUATION = "，。、：；！？（）「」～"


def level_1(encoding, rows, columns, last=0xFFFF):
    """The common characters of an old encoding come first, in what is called level 1."""
    for row in rows:
        for column in columns:
            if (row << 8 | column) <= last:
                try:
                    yield bytes([row, column]).decode(encoding)
                except UnicodeDecodeError:
                    pass


def chinese(font_path):
    traditional = level_1("big5", range(0xA4, 0xC7), [*range(0x40, 0x7F), *range(0xA1, 0xFF)], 0xC67E)
    simplified = level_1("gb2312", range(0xB0, 0xD8), range(0xA1, 0xFF))
    wanted = {*traditional, *simplified, *PUNCTUATION}
    available = {chr(code) for code in TTFont(font_path).getBestCmap()}
    chars = "".join(sorted(wanted & available))
    lines = [
        "# Common Chinese characters: level 1 of Big5 (traditional) and of GB 2312 (simplified).",
        f"# {len(chars)} characters, {len(wanted - available)} others are in glyphs-simplified.yaml.",
        "# Made by dev/build_glyphs.py",
        *(f'- "{chars[i : i + 50]}"' for i in range(0, len(chars), 50)),
    ]
    (OUT / "glyphs-chinese.yaml").write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(lines[1])
    # Characters that only simplified Chinese has come from its own font
    rest = "".join(sorted(wanted - available))
    lines = [
        f"# {len(rest)} common simplified characters that Noto Sans TC does not have. They come from Noto Sans SC.",
        "# Made by dev/build_glyphs.py",
        *(f'- "{rest[i : i + 50]}"' for i in range(0, len(rest), 50)),
    ]
    (OUT / "glyphs-simplified.yaml").write_text("\n".join(lines) + "\n", encoding="utf-8")


def icons():
    for name in ("icons", "shade-icons"):
        table = json.loads((ROOT / "components" / "knob_remote" / f"{name}.json").read_text())
        lines = [f"# The icons of components/knob_remote/{name}.json. Made by dev/build_glyphs.py"]
        lines += [f'- "\\U{int(icon["code"], 16):08X}"  # {icon_name}' for icon_name, icon in table.items()]
        (OUT / f"glyphs-{name}.yaml").write_text("\n".join(lines) + "\n", encoding="utf-8")


if __name__ == "__main__":
    chinese(sys.argv[1])
    icons()
