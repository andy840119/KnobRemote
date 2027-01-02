# Development

| File | Content |
| --- | --- |
| `simulator.yaml` | Runs KnobRemote as a program on Linux or macOS |
| `test_simulator.py` | Operates the simulator from the outside and checks it. Plays the part of Home Assistant |
| `test_controls.py` | The same for every type of control |
| `test_settings.py` | The same for the info card, the System page and the theme |
| `test_shade.py` | The same for the pull-down shade: its items, timers and the settings on the device |
| `test_knob_switch.cpp` | Checks how the steps of the knob are counted |
| `test_gesture.cpp` | Checks how taps, holds, swipes and drags are told apart |
| `test_motor.cpp` | Checks how the kind of vibration motor is found |
| `test_beam.cpp` | Checks when a picture is sent, so that it does not tear |
| `test_sounds.cpp` | Checks the sounds of the device. With a folder, it also writes them as WAV files to listen to |
| `test_states.cpp` | Checks how the states, lists and dates of Home Assistant are read |
| `test_texts.py` | Checks the [texts of the device](#texts-of-the-device) |
| `test_battery.cpp` | Checks what a supply voltage means, the battery level calculated from it, and when a low battery turns the device off |
| `test_sd_file.cpp` | Checks the test of the SD card, with a folder instead of a card |
| `JC3636F318.yaml` | Compiles the firmware for the board from the files in this repository |

## Simulator

The simulator uses the same component, fonts and Home Assistant connection as the real device. Only the
screen, touch, knob and web server are different. It needs ESPHome 2026.12 and SDL2 (`libsdl2-dev` or
`brew install sdl2`).

```sh
esphome run dev/simulator.yaml
```

| Real device | Simulator |
| --- | --- |
| Turn the knob | Left and right arrow keys |
| Touch and swipe | Mouse |
| Open the web page | <http://localhost:8080> |

To connect Home Assistant, add an ESPHome device with the address of your computer and port 6053. Then
allow the device to perform actions in its options, as for the real device.

| Environment variable | Meaning |
| --- | --- |
| `KNOB_REMOTE_PORT` | Port of the web page |
| `KNOB_REMOTE_CONFIG` | File that keeps the settings |
| `KNOB_REMOTE_BATTERY` | File with the voltage of the battery. Without it, 3.87 V |
| `KNOB_REMOTE_SD` | Folder that is used as the SD card. Without it, there is no card |

`components/knob_remote/web/index.html` can also be opened directly in a browser. It then works without a
device and does not save anything.

## Texts of the device

They are in `components/knob_remote/locales/`, one file for each language with the same keys, like the texts of the web
page. The device does not read these files. Each time ESPHome compiles the component, `build_texts.py` turns them into a
table in the firmware, so a text costs no memory while the device runs. There is nothing to run by hand and no generated
file in the repository. `python dev/test_texts.py` checks the texts.

| In `locales/en.json` | In the code | On the screen |
| --- | --- | --- |
| `"timer": { "paused": "Paused" }` | `tr(Text::TIMER_PAUSED)` | Paused |
| `"common": { "minutes": "{count} min" }` | `tr(Text::COMMON_MINUTES, 5)` | 5 min |

- A key says what the text means. Places that say the same share one key, in `common` if they belong to different parts.
- Texts that mean something else have their own keys, even if they are the same in one language. Another language may
  need two words there.
- A value has its place in the text, because the order of the words is not the same in every language.

## Characters and icons in the fonts

ESPHome only puts the characters into the firmware that a font lists. `components/knob_remote/glyphs.py` makes these
lists each time ESPHome compiles, and `glyphs` in `knobs/common/ui.yaml` says which fonts get which list.

| List | Where it comes from |
| --- | --- |
| Chinese | The common characters of the encodings Big5 and GB 2312, which Python knows |
| Icons | The names in `components/knob_remote/icons.json`, and in `shade-icons.json` for the sizes of the pull-down shade. The few icons of other sizes are named in `knobs/common/ui.yaml` |

To add an icon, add its name from [Material Design Icons](https://pictogrammers.com/library/mdi/). The font knows the
code of each name, and the build of the web page takes the shapes from the npm package of the same version.

## Generated files

A file that is made from others is not in the repository if ESPHome can make it while compiling. These are the
exceptions:

| File | Why it is committed |
| --- | --- |
| `components/knob_remote/web/index.html` | It is made with Node, which ESPHome does not have. CI checks that it is up to date |
| The drawings in `design/device/` | GitHub shows them in the documents. The firmware does not use them. CI checks them too |

## Web page

The sources are in [`web/`](../web), written in TypeScript one folder per part of the page. Vite builds
them into the single file `components/knob_remote/web/index.html`. That file is committed, so compiling the firmware
does not need Node. Do not edit it by hand.

| Folder in `web/src/` | Content |
| --- | --- |
| `common/` | Elements, shapes of the round screen, colours and basic styles, for every part of the page |
| `locales/` | The texts, one file for each language with the same keys. `common/i18n.ts` explains how to use them |
| `settings/` | Pages, panels, controls, the pull-down shade and system settings, with the types of its own API (`/api/config`, `/api/status`) |
| `hardware-test/` | The hardware test, with the types of its own API (`/api/test`) |
| `ui-library/` | The preview of the [UI library](../components/knob_ui/README.md) (`/api/library`) |
| `debug/` | The **Debug** menu, for every part of the page (`/api/debug`): the speed on the screen of the device, a recording of it as JSON, and a copy of the picture |

A new part of the page gets its own folder with its own `api.ts`. `main.ts` only starts the parts.

It needs Node 22.18 or newer. Run these in `web/`:

| Command | What it does |
| --- | --- |
| `npm ci` | Installs the tools, once |
| `npm run dev` | Shows the page at <http://localhost:5173> and updates it while you edit. The data comes from the simulator |
| `npm run build` | Checks the types and builds the page. Commit the result together with the sources |
| `npm test` | Uses the settings and every hardware test of the built page in a browser, with a simulated device. Needs `npx playwright install chromium` once |

To use the data of a real device: `KNOB_REMOTE_URL=http://<address of the device> npm run dev`.

When `components/knob_remote/web/index.html` has a merge conflict, merge the files in `web/` first, then run
`npm run build`. GitHub Actions checks that the committed page matches the sources.

## Preview of the UI library

**System > UI library** on the web page shows the parts of [`components/knob_ui/`](../components/knob_ui/README.md) on the
device. The knob and the touches work, and nothing is sent to Home Assistant. Use it to look at a part before a screen
needs it, and to compare styles on the real screen, which looks different from a computer.

To add a UI to the list, add it to `web/src/ui-library/examples.ts`. For a new part, also add it to
`components/knob_remote/gallery.cpp`, which creates it and gives it its values.

## Firmware for the board

Create `dev/secrets.yaml` with `wifi_ssid` and `wifi_password` (git ignores it), then:

```sh
esphome run dev/JC3636F318.yaml
```
