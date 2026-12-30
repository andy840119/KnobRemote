# JC3636F318

The first supported board: a 1.8" round touch screen with a knob.

| File | Content |
| --- | --- |
| [`config.yaml`](config.yaml) | The preset (ESPHome package) for this board |
| [`vibration.md`](vibration.md) | The effects of the vibration chip, and how to make your own (in Chinese) |
| [`examples/JC3636F318.yaml`](../../examples/JC3636F318.yaml) | A complete device configuration that uses the preset |

**Status:** [Tested](../README.md#status). Most parts of the board are set up in the preset and were tested on it.

## Installing over USB

Name the chip in your own YAML, so ESPHome Device Builder knows it without reading the preset:

```yaml
esp32:
  variant: esp32s31
```

If you picked a board when you created the device, Device Builder compares the connected chip with that
board, not with the YAML. If it reports a chip mismatch, choose **Change board** and pick
**Espressif ESP32-S31-Function-CoreBoard-1**. The pins and the flash size still come from the preset.

## Hardware

| Part | Details |
| --- | --- |
| Chip | ESP32-S31, 16 MB flash, octal PSRAM |
| Screen | 1.8" round, 360 × 360, ST77916 (QSPI) |
| Touch | CST816 (I2C, 0x15) |
| Knob | One switch per direction, closed while the knob moves from one step to the next. Not a quadrature encoder |
| Vibration | DRV2605 (I2C, 0x5A), probably with a linear motor (LRA) |
| Audio | ES8389 (I2C, 0x10) with an NS4150B amplifier. Driven by the [`es8389`](../../components/es8389) component of this repository |
| Headphones | 3.5 mm jack on the same output. Plugging in disconnects the speaker |
| Microphones | Two, on the ES8389. They and the speaker take turns, because they share the clock lines |
| SD card | Slot for a TF card, on the SDMMC interface with four data lines. Only used by its test, which writes, reads and deletes a small file. The card has to be FAT32: exFAT, common from 64 GB, is not supported |
| Battery | Voltage read by the ADC ([`esp32s31_adc`](../../components/esp32s31_adc)) through a 15k / 10k divider, after the power switch. With USB plugged in it is that of USB, about 4.6 V. Whether the battery is charging cannot be read |
| LEDs | Ring of 12 WS2812, clockwise, the first one at the bottom. Only used by its test |

This information comes from a hardware test configuration for this board.

## Pins

| Function | GPIO |
| --- | --- |
| Touch and vibration I2C | SDA 10, SCL 11 |
| Touch | INT 8, RST 9 |
| Screen QSPI | CLK 12, CS 13, D0–D3 14–17, RST 18 |
| Screen refresh signal (TE) | 19, not confirmed: from the similar JC3636F118 |
| Backlight | 7 |
| Knob | Right 2, left 3 |
| Battery voltage | 51 |
| LED ring | 61, shared with the BOOT button, so BOOT cannot be used as a normal button |
| Audio I2C | SDA 42, SCL 43 |
| Audio I2S | BCK 44, WS 46, to the codec 45, from the codec 47. Never drive 48 (MCLK): the board joins it to 45 |
| Amplifier | 49, high is on |
| SD card | CLK 24, CMD 25, D0–D3 20–23 |

## Not confirmed yet

**System > 硬體測試** on the web page shows every change of the two knob lines, the steps made from them, and the touch
gestures.

- **Screen refresh signal:** a few seconds after the start, the log says whether it was found on GPIO 19.
- **SD card:** the test has not run on the board yet. It expects that the slot has its own 3.3 V supply, not one that the chip switches on.
- **Vibration:** the kind of motor. **檢查馬達** on the web page measures it, calibrates the chip and saves the result.
  Results from before the custom vibration was added are not reliable, because the motor was not driven while it was measured.

## Knob signal

Measured on the board: one turn has 30 steps, also when turned fast. Turning right pulls GPIO 2 low, turning left GPIO 3.

| Movement | Own line | Other line |
| --- | --- | --- |
| Whole step | Low for 40 to 170 ms when turned slowly | Pulses 0.15 to 0.17 ms after the release, for about 0.1 ms |
| Shake, back to the same place | Low for 40 to 310 ms | Nothing |

So how long the line is low does not tell them apart, but the pulses do: the lever only springs back that fast when
the knob reaches the next place. The `knob_remote` sensor counts a step when it sees them, using the pulse counters of
the chip. See [`knob_switch.h`](../../components/knob_remote/knob_switch.h).

## Tearing

LVGL draws in a buffer of a quarter of the screen. The component collects the parts in PSRAM and sends one
complete picture, timed with the refresh signal of the screen. All parts in the same rows are sent together, in the
direction in which the screen reads; one part after the other made lines flicker. The test of the screen (**螢幕**)
has patterns and options to check this. See [`frame.h`](../../components/knob_remote/frame.h).
The screen is mirrored vertically, so it should read the picture from the bottom. If tearing gets worse with the
signal, try `from_bottom: false`.

## Pull-down shade

Swipe down on nearly every screen. Its settings and timers are chosen on the web page.

- **Time:** no clock chip is known on this board. The time comes from Home Assistant, so it is empty after every start
  until the first connection.
- **Battery:** no chip that measures the level is known on this board, so
  [`adc_battery_calculator`](../README.md#battery) calculates it from the voltage of the ADC. 4.13 V, the
  highest voltage measured on this board, is 100 %. 3.30 V is 0 %, a usual value for a lithium battery that is not
  measured on this board yet. With USB plugged in the voltage is that of USB, so the battery is only
  shown while the device runs on it.
