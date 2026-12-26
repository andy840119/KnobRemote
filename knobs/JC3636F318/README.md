# JC3636F318

The first supported board: a 1.8" round touch screen with a knob.

| File | Content |
| --- | --- |
| [`config.yaml`](config.yaml) | The preset (ESPHome package) for this board |
| [`examples/JC3636F318.yaml`](../../examples/JC3636F318.yaml) | A complete device configuration that uses the preset |

**Status:** draft. The preset needs the `knob_remote` component, which is not implemented.

## Hardware

| Part | Details |
| --- | --- |
| Chip | ESP32-S31, 16 MB flash, octal PSRAM |
| Screen | 1.8" round, 360 × 360, ST77916 (QSPI) |
| Touch | CST816 (I2C, 0x15) |
| Knob | One signal line per direction, with one pulse per step. Not a quadrature encoder |
| Vibration | DRV2605 (I2C, 0x5A) with an LRA motor |
| Audio | ES8389 (I2C, 0x10). ESPHome has no component for it, so sound is off by default |
| Battery | Voltage read by the ADC through a 15k / 10k divider |
| LEDs | Ring of 12 WS2812. KnobRemote does not use it |

This information comes from a hardware test configuration for this board.

## Pins

| Function | GPIO |
| --- | --- |
| Touch and vibration I2C | SDA 10, SCL 11 |
| Touch | INT 8, RST 9 |
| Screen QSPI | CLK 12, CS 13, D0–D3 14–17, RST 18 |
| Backlight | 7 |
| Knob | Right 2, left 3 |
| Battery voltage | 51 |
| LED ring | 61, shared with the BOOT button, so BOOT cannot be used as a normal button |
| Audio I2C | SDA 42, SCL 43 |

## Not confirmed yet

- **Knob:** which direction is which, the number of steps in one turn, and whether one step is exactly
  one pulse.
- **Vibration:** how the effects feel on the board.
- **Battery:** the ADC of this chip cannot be calibrated yet, so the voltage is only a rough value.

## External components

ESPHome has no component for this kind of knob or for the DRV2605. The preset loads `knob_pcnt` and
`drv2605` from [nilsan/media-knob](https://github.com/nilsan/media-knob) (MPL-2.0), pinned to one
commit.
