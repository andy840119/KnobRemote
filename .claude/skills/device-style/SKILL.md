---
name: device-style
description: Use when someone wants to look at or change how the device screens look (a control, a UI library component, a panel, Home, colours, sizes, animation frames). Shows the matching drawings first, then before and after, and updates the documents and the spec only after the change is approved.
---

# Change the style of the device screens

The drawings in `design/device/` come from `design/device/source/build.py`. Never edit an SVG.
`design/device/source/README.md` explains the scripts. Run them in `design/device/source/`, after
`pip install fonttools`.

## 1. Show the current drawings

- If it is not clear what to look at, offer three to five fitting situations in plain words, for example
  one control, one component with all its users, or how the parts are combined.
  `python preview.py` lists every name.
- Run `python preview.py <name>` and send the PNG. Look at it yourself first.
- Every drawing has a number. The command prints which file each number is, so "number 3" is clear.
- A change to a shared component changes every screen that uses it. Show the component
  (`preview.py ring-level`), not only the control the person named, and say which others change.

## 2. Try the change

- Edit `build.py`, run `python build.py`, then `python preview.py <name> --compare`. Send the picture.
- Also run `python preview.py --compare`. It shows every drawing that changed. Mention the ones that the
  person did not ask about.
- If there are several good ways, draw each one with `python build.py --out <folder>` and compare them
  with `--version A=<folder> --version B=<folder>`. Recommend one.
- Do not touch the text of the documents or the spec yet. `build.py` only updates its own tables and the
  sizes of the pictures.
- The person may leave several comments before you should change anything. Collect them, and change
  everything at once when they say so.
- Repeat until they approve. Do not open or update a pull request before that, unless they ask.

## 3. Update the documents after approval

Search for the old value or rule, and update every place that states it:

- `design/device/constants/README.md`: shared sizes, text sizes, colours
- `design/device/ui-library/<category>/<component>/README.md`: sizes and states of the component
- the README of each control or screen that changed
- `spec/device/animation.md`: times and movement
- `spec/device/controls.md` and `spec/model/`: behaviour, and what can be configured

Then run `python build.py` again, check that no link is broken, and open a pull request with the
before and after described in words. New documents in `design/` are always named `README.md`.
