# Development

| File | Content |
| --- | --- |
| `simulator.yaml` | Runs KnobRemote as a program on Linux or macOS |
| `test_simulator.py` | Operates the simulator from the outside and checks it |
| `test_knob_switch.cpp` | Checks how the steps of the knob are counted |
| `test_motor.cpp` | Checks how the kind of vibration motor is found |
| `test_beam.cpp` | Checks when a picture is sent, so that it does not tear |
| `test_battery.cpp` | Checks what a supply voltage means |
| `JC3636F318.yaml` | Compiles the firmware for the board from the files in this repository |

## Simulator

The simulator uses the same component and fonts as the real device. Only the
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

| Environment variable | Meaning |
| --- | --- |
| `KNOB_REMOTE_PORT` | Port of the web page |

## Web page

The sources are in [`web/`](../web), written in TypeScript with one file per test in `web/src/tests/`. Vite builds
them into the single file `components/knob_remote/web/index.html`. That file is committed, so compiling the firmware
does not need Node. Do not edit it by hand.

It needs Node 22.18 or newer. Run these in `web/`:

| Command | What it does |
| --- | --- |
| `npm ci` | Installs the tools, once |
| `npm run dev` | Shows the page at <http://localhost:5173> and updates it while you edit. The data comes from the simulator |
| `npm run build` | Checks the types and builds the page. Commit the result together with the sources |
| `npm test` | Uses every test of the built page in a browser, with a simulated device. Needs `npx playwright install chromium` once |

To use the data of a real device: `KNOB_REMOTE_URL=http://<address of the device> npm run dev`.

When `components/knob_remote/web/index.html` has a merge conflict, merge the files in `web/` first, then run
`npm run build`. GitHub Actions checks that the committed page matches the sources.

## Firmware for the board

Create `dev/secrets.yaml` with `wifi_ssid` and `wifi_password` (git ignores it), then:

```sh
esphome run dev/JC3636F318.yaml
```
