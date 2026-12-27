# Knobs

Each board has its own folder, with everything about that board:

| File | Content |
| --- | --- |
| `README.md` | Chips, pins and what is not confirmed yet |
| `config.yaml` | The preset, an [ESPHome package](https://esphome.io/components/packages/) that sets up the hardware |
| Others | Optional reference files, for example `manual.pdf` |

Include `config.yaml` and override only what you need. See [Usage](../README.md#usage-planned).

## Supported knobs

| Board | Chip | Screen | Status |
| --- | --- | --- | --- |
| [JC3636F318](JC3636F318/README.md) | ESP32-S31 | 1.8" round, touch | Hardware test: a test for each part, see its README |

A round touch screen and a knob are both required. See
[doc/hardware.md](../doc/hardware.md) (Traditional Chinese).

The `common/` folder holds what every board shares: the fonts and the LVGL setup.

## Settings

These variables can be set with `vars:`. Every preset uses the same names, and lists its own defaults
at the top of the file.

| Variable | Meaning |
| --- | --- |
| `enable_sound` | Use the speaker. The web page can then turn sound on or off |
| `enable_vibration` | Use the vibration motor. The web page can then turn vibration on or off |
| `enable_battery` | Use the battery. The web page can then set the sleep and wake behaviour |

What belongs to the board, such as its pins and the number of knob steps in one turn, is not a variable. To try
another value, [override it](../README.md#override-something-that-is-not-a-variable):

```yaml
knob_remote:
  steps_per_turn: 30
```

## Adding a knob

1. Create a folder named after the model printed on the board, for example `JC3636F318/`.
2. Add a `README.md` with the chips and pins, and a `config.yaml` that lists its variables and their
   defaults at the top. It loads the components from `../../components`, like the other presets.
3. Add a row to the table above, and an example in [`examples/`](../examples/).
