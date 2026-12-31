# KnobRemote

[ESPHome](https://esphome.io) firmware that turns a round touch screen with a knob into a remote
control for one room in Home Assistant. It aims to control your devices in as few steps as possible,
and is set up from a web page on the device itself.

> **Status: in development.** The firmware runs on the first board. Every control works: buttons, switches, sliders, selects,
> colours, dates and what can only be read, such as sensors and the weather. There is also the pull-down shade with timers and
> settings, a web page to set everything up, a test for each part of the hardware, and a preview of the
> [UI library](components/knob_ui/README.md). The configuration below may still change.

To try it without a knob, see [`dev/`](dev/README.md).

## What it looks like

These are design drawings, not photos of a device. The screens are shown in Traditional Chinese.

<table>
<tr>
<td align="center" width="186"><img src="design/device/home/light.svg" width="160" alt="Home: one card per device"><br>Home: one card per device</td>
<td align="center" width="186"><img src="design/device/panel/lights.svg" width="160" alt="Panel: all controls of a device"><br>Panel: all controls of a device</td>
<td align="center" width="186"><img src="design/device/control/slider/full-screen.svg" width="160" alt="Turn the knob to dim a light"><br>Turn the knob to dim a light</td>
<td align="center" width="186"><img src="design/device/control/select/full-screen.svg" width="160" alt="Pick the mode of the air conditioner"><br>Pick the mode of the air conditioner</td>
</tr>
<tr>
<td align="center" width="186"><img src="design/device/control/color/full-screen.svg" width="160" alt="Choose a colour"><br>Choose a colour</td>
<td align="center" width="186"><img src="design/device/panel/climate.svg" width="160" alt="Climate panel"><br>Climate panel</td>
<td align="center" width="186"><img src="design/device/control/weather/full-screen.svg" width="160" alt="Weather, one day at a time"><br>Weather, one day at a time</td>
<td align="center" width="186"><img src="design/device/apps/countdown/running.svg" width="160" alt="Countdown timer"><br>Countdown timer</td>
</tr>
</table>

Every screen is explained in [`design/device/`](design/device/README.md).

Pages, controls and colours are set up in the browser. This is a sketch of the page editor:

<img src="spec/web/images/control-panels.svg" width="700" alt="Page editor: the list of panels and controls, a round preview, and the properties of the selected control">

## Usage

You load KnobRemote directly from GitHub in your ESPHome configuration. A preset in
[`knobs/`](knobs/README.md) describes your hardware and loads the components, so you only pass what you want to change.

```yaml
esp32:                            # ESPHome built-in: the chip of your knob
  variant: esp32s31

packages:                         # ESPHome built-in: include YAML files from outside this file.
  remote:                         # This name is free to choose.
    url: https://github.com/andy840119/KnobRemote
    files:
      - path: knobs/JC3636F318/config.yaml  # the preset for your knob
        vars:                         # variables listed at the top of the preset
          enable_vibration: false     # override: turn vibration off (default: true)
```

Pages, controls, colours, and what the pull-down shade has are not part of the YAML. You set them up on the
device's web page. For now that is the shade, its timers and the settings of the device.

### Override something that is not a variable

ESPHome merges your configuration with the preset, and your values win. Put the same block in your own
file with only the option you want to change:

```yaml
esp32:                            # ESPHome built-in. The preset already fills in this block.
  cpu_frequency: 240MHz           # replaces only this value and keeps the rest of the preset
```

For an entry in a list, use ESPHome's
[`!extend` and `!remove`](https://esphome.io/components/packages/#extend) with its `id`.
`!remove` also takes out a whole block, such as `adc_battery_calculator: !remove` for a knob without a battery.

Full example: [`examples/JC3636F318.yaml`](examples/JC3636F318.yaml)

## Supported knobs

See [`knobs/`](knobs/README.md). The first board is the JC3636F318.

## Repository layout

| Folder | Content |
| --- | --- |
| [`knobs/`](knobs/README.md) | Supported knobs. One folder per board, with its hardware notes and preset (ESPHome package) |
| [`components/`](components/) | The `knob_remote` ESPHome component (screens, web page, Home Assistant connection and hardware test), `es8389` for the audio chip, `esp32s31_adc` for voltages, and `adc_battery_calculator` for the battery level |
| [`examples/`](examples/) | Complete device configurations |
| [`design/device/`](design/device/README.md) | Drawings of every device screen and the shared UI components (SVG, Traditional Chinese) |
| [`spec/`](spec/README.md) | UI and feature specification (Traditional Chinese) |
| [`dev/`](dev/README.md) | Simulator, tests and development tools |
| [`doc/`](doc/hardware.md) | Hardware requirements and notes (Traditional Chinese) |

The specification is written in Chinese for now, so it can be reviewed quickly. It may be translated
to English once the implementation is done.
