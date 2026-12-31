"""The characters and icons that the fonts of the device have. ESPHome runs this every time it compiles the component.

knobs/common/ui.yaml only says which fonts there are. The icons are names from Material Design Icons in icons.json and
shade-icons.json, and the font knows the code of each name.
"""

import json
from pathlib import Path

HERE = Path(__file__).resolve().parent
PUNCTUATION = "，。、：；！？（）「」～"


def _level_1(encoding, rows, columns, last=0xFFFF):
    """The common characters of an old encoding come first, in what is called level 1."""
    for row in rows:
        for column in columns:
            if (row << 8 | column) <= last:
                try:
                    yield bytes([row, column]).decode(encoding)
                except UnicodeDecodeError:
                    pass


def common_chinese():
    """Level 1 of Big5 (traditional) and of GB 2312 (simplified)"""
    traditional = _level_1("big5", range(0xA4, 0xC7), [*range(0x40, 0x7F), *range(0xA1, 0xFF)], 0xC67E)
    simplified = _level_1("gb2312", range(0xB0, 0xD8), range(0xA1, 0xFF))
    return {*traditional, *simplified, *PUNCTUATION}


def split_chinese(font):
    """The characters that this font (a freetype Face) has, and the ones that have to come from another one"""
    wanted = common_chinese()
    has = {char for char in wanted if font.get_char_index(char)}
    return sorted(has), sorted(wanted - has)


def icon_names(group):
    """The group is icons, or shade_icons: the ones that are only drawn in the pull-down shade"""
    return json.loads((HERE / f"{group.replace('_', '-')}.json").read_text(encoding="utf-8"))


def icon_characters(font, names):
    """{"play": "\\U000F040A"} from the names in the font of Material Design Icons (a freetype Face)"""
    codes = {}
    for code, glyph in font.get_chars():
        codes.setdefault(glyph, code)  # a few icons have two codes
    result = {name: chr(codes.get(font.get_name_index(name.encode()), 0)) for name in names}
    if unknown := [name for name, char in result.items() if char == "\0"]:
        raise ValueError(f"The font has no icon with the name {', '.join(unknown)}")
    return result
