# KnobUI

The UI library of KnobRemote: the parts that the screens on the device are made of. It draws with LVGL and knows
nothing about Home Assistant, settings or gestures. Other components use it from C++; there is nothing to set in YAML.

The design of every part is in [`design/device/ui-library/`](../../design/device/ui-library/README.md), under the same name.

## Try it

Open the web page of the device or of the [simulator](../../dev/README.md) and choose **System > UI library**. The device shows
the parts and reacts to the knob and the touches, and the page changes their values. The code behind it
is a complete example: [`gallery.cpp`](../knob_remote/gallery.cpp), and
[`gallery_cards.cpp`](../knob_remote/gallery_cards.cpp) for Home, the shade and the cards.

## Parts

| Design | Class | File |
| --- | --- | --- |
| `container-overlay` | `ContainerOverlay` | `container.h` |
| `ring-level` | `RingLevel` | `ring.h` |
| `ring-progress` | `RingProgress` | `ring.h` |
| `container-card` | `ContainerCard` | `card.h` |
| `container-info-card` | `ContainerInfoCard` | `card.h` |
| `container-shade` | `ContainerShade` | `shade.h` |
| `carousel-slide` | `CarouselSlide` | `card.h` |
| `ring-spectrum` | `RingSpectrum`, warm to cool light or all hues | `ring.h` |
| `ring-ticks` | `RingTicks` | `ring.h` |
| `ring-spin-direction` | `RingSpinDirection` | `ring.h` |
| `ring-trigger` | `RingTrigger` | `ring.h` |
| `ring-alert` | `RingAlert` | `ring.h` |
| `ring-waiting` | `RingWaiting` | `ring.h` |
| `ring-page` | `RingPage` | `ring.h` |
| `ring-rotation`: a pointer that goes all around | `RingRotation` | `ring.h` |
| `ring-meters`: two values, left and right | `RingMeters` | `ring.h` |
| `ring-lights`: one dot for each light | `RingLights` | `ring.h` |
| `ring-bottom-button` | `RingBottomButton` | `ring_bottom.h` |
| `middle-value` | `MiddleValue` | `middle.h` |
| `middle-icon` | `MiddleIcon` | `middle.h` |
| `middle-reading` | `MiddleReading`, also for the content of a card | `middle.h` |
| `middle-color` | `MiddleColor` | `middle.h` |
| `middle-options` | `MiddleOptions`, up and down or left and right | `middle_options.h` |
| `middle-fields` | `MiddleFields` | `middle_fields.h` |
| `middle-status` | `MiddleStatus` | `middle.h` |
| `middle-check` | `MiddleCheck` | `middle.h` |
| `indicator-battery` | `IndicatorBattery` | `indicator.h` |
| `panel-layout` | `PanelLayout` | `panel.h` |
| `panel-segment` | `PanelSegment` | `panel.h` |
| `panel-center` | `PanelCenter` | `panel.h` |

`ring-rotation`, `ring-meters` and `ring-lights` come from the hardware test and have no drawings in the UI library yet.
The hardware test uses the same parts, so the style changes it too.

Large areas that move are not drawn with LVGL's shapes, because its masks for round and leaning edges take too long.
`pixels.h` has what to use instead: `draw_bands` for colours with leaning lines, and `Backdrop` to keep what is below
something that moves.

Values that come in steps, from the knob or the touchscreen, are shown as an even movement with [`Glide`](glide.h). The
pointers on the ring do this by themselves. Use it for the way of a finger too, so that every picture moves and not
only those with a new report of the touchscreen.

Every part of the design is here. `CarouselSlide`, `MiddleOptions` and `ContainerShade` can also follow a finger, see
[`drag.h`](drag.h).

## Use

`Canvas` has the size of the screen, the fonts, the icons and the building blocks. There is one for the whole device.

```cpp
overlay.open();                               // an empty full-screen UI
auto *ring = overlay.add<RingLevel>(45);      // 45 is the hue
auto *middle = overlay.add<MiddleValue>();
overlay.add<RingBottomButton>()->set({.text = "OK"});
overlay.set_tone({.hue = 45, .brightness = 0.8f});
ring->set(0.8f);
middle->set({.title = "亮度", .value = "80", .unit = "%"});
overlay.enter();                              // the ring comes in from the edge

ring->set(0.85f);                             // later: only new values
ring->flash_limit();
if (overlay.part_at(x, y) == OverlayPart::BUTTON)
  overlay.close();                            // do not use the parts any more
```

- Parts get values, never a control or an entity.
- The container keeps its parts until `open()` or `close()`. Parts of a panel belong to the `PanelLayout`.
- A part runs its own animations. The caller only says what happened, for example `flash_limit()`.
- A full-screen UI has one ring, one middle and one button. Leave out what it does not need.

## Theme

`Canvas::theme` has what can be changed while the device runs: the lines and the colour in the middle. Everything that
is made afterwards uses it, so open the screen again after a change. Sizes, times and colours that are fixed are in
[`theme.h`](theme.h).

The defaults are the style of the design. The web page has no settings for it yet, and nothing is saved: a theme editor
may add both. `Gallery::on_command()` already takes a `theme`, which the tests use to draw every style.
