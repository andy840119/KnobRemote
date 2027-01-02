# Knobs

Each board has its own folder, with everything about that board:

| File | Content |
| --- | --- |
| `README.md` | Only the hardware: chips, pins, what was measured and what is not confirmed yet. How the screens look and work is in [`spec/`](../spec) |
| `config.yaml` | The preset, an [ESPHome package](https://esphome.io/components/packages/) that sets up the hardware |
| Others | Optional reference files, for example `manual.pdf` |

Include `config.yaml` and override only what you need. See [Usage](../README.md#usage).

## Supported knobs

| Board | Chip | Screen | Status |
| --- | --- | --- | --- |
| [JC3636F318](JC3636F318/README.md) | ESP32-S31 | 1.8" round, touch | [Tested](#status) |

### Status

| Status | Meaning |
| --- | --- |
| Beta | Being adapted. Only simple checks were done on the board, not every part is tested. The README of the board says why it is already here and what is missing |
| Tested | The configuration was tested on the board and works |

The web page has a test for each part of a board: **System > 工程測試 > 硬體測試** (hardware test).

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

What belongs to the board, such as its pins and the number of knob steps in one turn, is not a variable. To try
another value, [override it](../README.md#override-something-that-is-not-a-variable):

```yaml
knob_remote:
  steps_per_turn: 30
```

## Battery

How full the battery is can come from different places, depending on the board:

| The board has | What to use |
| --- | --- |
| A sensor for the battery level | That sensor. This is the best case, but KnobRemote cannot use one yet, because no supported board has it |
| No such sensor, but a pin that measures the voltage of the battery | [`adc_battery_calculator`](../components/adc_battery_calculator). It calculates the level from the voltage, which is less exact |
| Neither | Nothing. The board has no battery, or nobody can tell its voltage, which is about the same |

In the last case KnobRemote shows no battery and no settings for it.

```yaml
adc_battery_calculator:
  battery_voltage: battery_voltage   # the id of the sensor with the voltage
  battery_empty_voltage: 3.30V       # optional: 0 %
  battery_full_voltage: 4.18V        # optional: 100 %
```

`knob_remote` finds it by itself. The voltages can be from 2.5 V to 4.4 V. In your own file, write only the ones that
you want to change. They are for a usual battery. If the level seems wrong, calibrate it in the battery test of the web page: that measures your own battery with a full discharge, and then counts instead of them. The discharge ends at `battery_empty_voltage`, which protects the battery. If you run the knob without a battery, you can leave the preset as it is, or take the battery out:

```yaml
adc_battery_calculator: !remove
```

## Adding a knob

1. Create a folder named after the model printed on the board, for example `JC3636F318/`.
2. Add a `README.md` with the chips, pins and [status](#status), and a `config.yaml` that lists its variables and their
   defaults at the top. It loads the components from `../../components`, like the other presets.
3. Add a row to the table above, and an example in [`examples/`](../examples/).
