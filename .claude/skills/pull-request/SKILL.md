---
name: pull-request
description: Use when opening a pull request in this repository, or when editing the title or description of one. Covers how to explain the change so a reviewer quickly knows what was done, and when to add pictures.
---

# Open a pull request

## 1. Make the change clear

A reviewer should know what was done from the title and the first lines, without opening the diff.

- **Title:** the result, in the words of someone who uses the device or the web admin. Not file or
  function names.
- **First lines:** what is different now and why. For a fix, say what went wrong and when it happened.
- **Then the main changes:** a short list, or a table of before and after. Leave out details that the
  diff already shows.
- Say which files to read first, and which are generated and can be skipped.
- Say what was tested, and what was not, such as "not tried on the device yet".
- If it depends on another pull request, say which one to merge first.

Write in the language of the recent pull requests. When later commits change what the pull request
does, update the title and the description too.

## 2. Suggest pictures for a UI change

If the change is visible on the device or in the web admin, pictures are recommended, not required.

- Show before and after when something existing changed. Show only the new screen when it is new.
- One or two pictures of the part that changed are enough. Use a GIF for movement.
- Look at each picture yourself first. The repository is public, so check that no Wi-Fi name, address,
  password or key is visible.
- **A drawing that is already in the repository**, such as an SVG in `design/device/`: link it with the
  commit hash, so that it still works after the branch is deleted:
  `![Shade open](https://raw.githubusercontent.com/andy840119/KnobRemote/<commit>/design/device/<path>.svg)`
- **A screenshot:** do not commit it only for the description. If you cannot upload it to GitHub, give it
  to the person and suggest that they drag it into the description.
- If there is no picture, describe in words what looks different.
