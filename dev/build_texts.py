"""Writes the texts of the device from components/knob_remote/locales/*.json to texts_table.h.

    python dev/build_texts.py

Run it again after changing a text. test_texts.py checks that this was done.
"""

import json
from pathlib import Path

FOLDER = Path(__file__).resolve().parent.parent / "components" / "knob_remote"
LANGUAGES = ("zh-TW", "zh-CN", "en")  # in the order of Language in texts.h


def flat(texts, prefix=""):
    """{"timer": {"paused": "…"}} becomes {"timer.paused": "…"}"""
    result = {}
    for key, text in texts.items():
        result |= flat(text, f"{prefix}{key}.") if isinstance(text, dict) else {prefix + key: text}
    return result


def load(language):
    return flat(json.loads((FOLDER / "locales" / f"{language}.json").read_text(encoding="utf-8")))


def constant(key):
    """timer.paused is Text::TIMER_PAUSED"""
    return key.replace(".", "_").upper()


def header():
    tables = [load(language) for language in LANGUAGES]
    lines = ["// Made by dev/build_texts.py from locales/*.json. Do not edit it by hand.", "#pragma once", "", "#include <cstdint>", "",
             "namespace esphome::knob_remote {", "", "enum class Text : uint16_t {"]
    lines += [f"  {constant(key)}," for key in tables[0]]
    lines += ["};", "", f"inline constexpr const char *const TRANSLATIONS[{len(LANGUAGES)}][{len(tables[0])}] = {{"]
    for language, texts in zip(LANGUAGES, tables):
        lines += [f"    {{  // {language}", *(f"        {json.dumps(texts[key], ensure_ascii=False)}," for key in tables[0]), "    },"]
    return "\n".join([*lines, "};", "", "}  // namespace esphome::knob_remote", ""])


if __name__ == "__main__":
    (FOLDER / "texts_table.h").write_text(header(), encoding="utf-8")
