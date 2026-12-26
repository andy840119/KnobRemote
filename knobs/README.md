# Knobs

Each file in this folder describes one board as an
[ESPHome package](https://esphome.io/components/packages/): pins, screen, touch, knob and optional
hardware. Include it and override only what you need. See [Usage](../README.md#usage-planned).

## Supported knobs

| File | Board | Chip | Screen | Status |
| --- | --- | --- | --- | --- |
| [`JC3636F318.yaml`](JC3636F318.yaml) | JC3636F318 | ESP32-S31 | 1.8" round, touch | Draft: needs the `knob_remote` component, which is not implemented |

A round touch screen and a knob are both required. See
[doc/hardware.md](../doc/hardware.md) (Traditional Chinese).

## Settings

These variables can be set with `vars:`. Every preset uses the same names, and lists its own defaults
at the top of the file.

| Variable | Meaning |
| --- | --- |
| `enable_sound` | Use the speaker. The web page can then turn sound on or off |
| `enable_vibration` | Use the vibration motor. The web page can then turn vibration on or off |
| `enable_battery` | Use the battery. The web page can then set the sleep and wake behaviour |
| `steps_per_turn` | How many steps the knob has in one full turn |
| `pulses_per_step` | How many pulses the knob sends per step |

## Adding a knob

1. Name the file after the model printed on the board, for example `JC3636F318.yaml`.
2. List the variables and their defaults at the top of the file.
3. Add a row to the table above, and an example in [`examples/`](../examples/).
