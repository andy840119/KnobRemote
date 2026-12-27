# 下方

全螢幕 UI、panel 和 Home 的下方有七種樣式。前五種的位置和形狀相同：外半徑 178，寬 64，角度 180°，寬度 60°。

<img src="bottom.svg" width="100%" alt="下方的七種樣式">

使用者的表由 `build.py` 產生。改了一種樣式，表裡的畫面都會一起改變。

## bottom-ok

OK。勾選 Immediately-Apply，或一律立即送出的 control。點螢幕任意位置都等於點 OK。

<!-- used-by bottom-ok -->

| 使用者 | 畫面 |
| --- | --- |
| [Slider](../control/slider/README.md) | [Slider，勾選 Immediately-Apply](../control/slider/full-screen.svg)、[Slider，亮度低的時候](../control/slider/low.svg)、[Slider，目標溫度](../control/slider/temperature.svg)、[Slider，色溫](../control/slider/color-temperature.svg) |
| [Select、Text-select](../control/select/README.md) | [Select 和 Text-select，勾選 Immediately-Apply](../control/select/full-screen.svg)、[Select，第一個選項](../control/select/first.svg)、[Select，最後一個選項](../control/select/last.svg)、[Select，選項超過 10 個](../control/select/many.svg) |
| [Color](../control/color/README.md) | [Color，勾選 Immediately-Apply](../control/color/full-screen.svg) |
| [Plus / Minus Slider](../control/plus-minus/README.md) | [Plus / Minus Slider，還沒轉動](../control/plus-minus/full-screen.svg)、[Plus / Minus Slider，往右轉一格](../control/plus-minus/increase.svg) |
| [設定與小工具](../settings/README.md) | [螢幕亮度](../settings/brightness.svg) |

<!-- end -->

## bottom-apply

返回和打勾。要套用才會送出的 control。數值改變後，右下角出現打勾，點中間任何地方都算套用；點「返回」不送出。打勾大小 60，中心 (266, 246)，在每個畫面的位置都相同。壓在色塊上時，加一圈寬 6 的背景色外框，例如 Color。

<!-- used-by bottom-apply -->

| 使用者 | 畫面 |
| --- | --- |
| [Slider](../control/slider/README.md) | [Slider，不勾選 Immediately-Apply](../control/slider/apply.svg) |
| [Select、Text-select](../control/select/README.md) | [Select 和 Text-select，不勾選 Immediately-Apply](../control/select/apply.svg) |
| [Color](../control/color/README.md) | [Color，不勾選 Immediately-Apply](../control/color/apply.svg) |
| [Date、Time、Datetime](../control/date-time/README.md) | [Date，選到月](../control/date-time/date.svg)、[Time，選到小時](../control/date-time/time.svg)、[Datetime，選到分鐘](../control/date-time/datetime.svg) |

<!-- end -->

## bottom-play

開始、暫停。倒數計時。可以開始時整塊填滿顏色，進行中則是灰底的暫停。

<!-- used-by bottom-play -->

| 使用者 | 畫面 |
| --- | --- |
| [設定與小工具](../settings/README.md) | [倒數計時，設定時間](../settings/countdown-set.svg)、[倒數計時，倒數中](../settings/countdown-running.svg)、[倒數計時，暫停](../settings/countdown-paused.svg) |

<!-- end -->

## bottom-close

收起。設定與小工具。點了會關閉。

<!-- used-by bottom-close -->

| 使用者 | 畫面 |
| --- | --- |
| [設定與小工具](../settings/README.md) | [設定與小工具，亮度](../settings/list.svg)、[設定與小工具，聲音](../settings/list-sound.svg)、[設定與小工具，倒數](../settings/list-countdown.svg) |

<!-- end -->

## bottom-home

回 Home。Panel 的 back button。Page 有兩個以上的 panel 時，下緣多一排刻度，白色的長刻度是目前的 panel。只有一個 panel 時只有圖示。刻度每 9° 一條，長 10，目前的長 16。

<!-- used-by bottom-home -->

| 使用者 | 畫面 |
| --- | --- |
| [Panel](../panel/README.md) | [Lights panel，燈光開啟](../panel/lights.svg)、[Lights panel，燈光關閉](../panel/lights-off.svg)、[Lights panel，Knob UX，目前的 control 是亮度](../panel/lights-knob-ux.svg)、[Lights panel，Knob UX，目前的 control 是開關](../panel/lights-knob-ux-center.svg)、[Climate panel](../panel/climate.svg)、[吸頂燈遙控器 panel，共兩個 panel](../panel/ceiling-light-remote.svg) |
| [斷線與啟動](../system/README.md) | [Panel，已斷線](../system/offline-panel.svg) |

<!-- end -->

## bottom-pages

第幾個 page。Home 的下緣。每個 page 一條刻度，白色的長刻度是目前的 page。沒有底色，也不能點。刻度長 18，目前的長 32；每 9° 一條，超過 12 個 page 時自動變密，總寬不超過 110°。

<!-- used-by bottom-pages -->

| 使用者 | 畫面 |
| --- | --- |
| [Home](../home/README.md) | [燈光](../home/light.svg)、[燈光關閉](../home/light-off.svg)、[冷氣](../home/climate.svg)、[情境](../home/button.svg)、[燈光，圖示在左](../home/light-icon-left.svg)、[燈光關閉，圖示在左](../home/light-off-icon-left.svg)、[冷氣，圖示在左](../home/climate-icon-left.svg)、[情境，圖示在左](../home/button-icon-left.svg)、[切換 info card，實際速度](../home/switch.svg) |
| [斷線與啟動](../system/README.md) | [Home，已斷線](../system/offline-home.svg) |

<!-- end -->

## bottom-days

第幾天。天氣卡片的下緣，不是螢幕的下緣。每一天一條刻度，白色的長刻度是目前的那天。刻度長 12，目前的長 22，每 10° 一條，外半徑 132。

<!-- used-by bottom-days -->

| 使用者 | 畫面 |
| --- | --- |
| [Weather](../control/weather/README.md) | [Weather](../control/weather/full-screen.svg) |

<!-- end -->

[回到共用樣式](README.md)
