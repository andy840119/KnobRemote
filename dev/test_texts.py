"""Checks the texts of the device: the languages have the same keys, the fonts have every character, and texts_table.h is up to date."""

from pathlib import Path
import re
import sys

import yaml

from build_texts import FOLDER, LANGUAGES, constant, header, load

ROOT = Path(__file__).resolve().parent.parent
failures = []
# Options that people name in Home Assistant. They are compared, not shown.
NAMES_IN_HA = {"關閉", "关闭", "關", "关"}
glyphs = {char for name in ("chinese", "simplified")
          for char in "".join(yaml.safe_load((ROOT / f"knobs/common/glyphs-{name}.yaml").read_text(encoding="utf-8")))}
sources = {path.name: re.sub(r"//.*", "", path.read_text(encoding="utf-8"))
           for path in sorted(FOLDER.iterdir()) if path.suffix in (".h", ".cpp") and path.name != "texts_table.h"}

languages = {language: load(language) for language in LANGUAGES}
main = languages[LANGUAGES[0]]
for language, texts in languages.items():
    if list(texts) != list(main):
        failures.append(f"{language}: other keys than {LANGUAGES[0]}: {sorted(set(texts) ^ set(main)) or 'the order'}")
    for key, text in texts.items():
        lost = {char for char in text if char > "\u2e7f" and char not in glyphs}
        if lost:
            failures.append(f"{language}, {key}: the fonts do not have {''.join(sorted(lost))}")
        if re.findall(r"\{\w+\}", text) != re.findall(r"\{\w+\}", main.get(key, "")):
            failures.append(f"{language}, {key}: other values in it than {LANGUAGES[0]}")
        if language == "en" and any(char > "\u2e7f" for char in text):
            failures.append(f"{language}, {key}: Chinese in it")
for key in main:
    if not re.fullmatch(r"[a-z][a-z0-9_]*(\.[a-z0-9_]+)+", key):
        failures.append(f"{key}: not in snake_case")
    if not any(re.search(rf"\bText::{constant(key)}\b", source) for source in sources.values()):
        failures.append(f"{key}: not used")
if len({constant(key) for key in main}) != len(main):
    failures.append("two keys have the same name in C++")
for name, source in sources.items():
    for text in re.findall(r'"((?:[^"\\\n]|\\.)*)"', source):
        if text not in NAMES_IN_HA and any("\u4e00" <= char <= "\u9fff" for char in text):
            failures.append(f"{name}: {text} belongs in locales/")
if not failures and (FOLDER / "texts_table.h").read_text(encoding="utf-8") != header():
    failures.append("texts_table.h is old. Run dev/build_texts.py")

for failure in failures:
    print("FAIL", failure)
print(f"{len(failures)} failed" if failures else "All passed")
sys.exit(bool(failures))
