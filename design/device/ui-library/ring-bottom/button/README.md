# 外圈下方：按鈕

程式裡的名稱：`ring-bottom-button`。畫面下方唯一的按鈕。位置和形狀都相同，只換文字或圖示。

<img src="states.svg" width="827" alt="按鈕的各種內容">

## 內容

| 內容 | 用在 | 點了之後 |
| --- | --- | --- |
| OK | 轉動時立即送出的 control | 關閉畫面。點螢幕其他地方也一樣 |
| 返回 | 要套用才送出的 control，搭配[打勾](../../middle/check/README.md) | 不送出並關閉 |
| 開始、暫停 | 目前沒有畫面使用。可以開始時整塊填滿顏色 | 開始或暫停 |
| 取消 | 暫停的倒數計時 | 停止這個計時 |
| 回 Home | Panel 的 back button，和倒數中的計時 | 回 Home |

按鈕本身沒有刻度。Page 有兩個以上的 panel 時，由 [panel-layout](../../panel/layout/README.md) 把 [ring-page](../../ring/page/README.md) 疊在「回 Home」的下緣。

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 位置 | 外半徑 180，寬 66，角度 180°，寬度 60°，貼齊螢幕底部 |
| 文字 | 24 |
| 圖示 | 48，「回 Home」用 36；疊上 `ring-page` 時用 32，並往上移 11 |
| 要給的資料 | 文字或圖示、填滿的顏色（選填） |
| 回報 | 點了按鈕 |

## 使用者

這張表由 `build.py` 產生。改了這個元件，表裡的畫面都會一起改變。

<!-- used-by ring-bottom-button -->

| 使用者 | 畫面 |
| --- | --- |
| [Slider](../../../control/slider/README.md) | [Slider，勾選 Immediately-Apply](../../../control/slider/full-screen.svg)、[Slider，不勾選 Immediately-Apply](../../../control/slider/apply.svg)、[Slider，目標溫度](../../../control/slider/temperature.svg)、[Slider，色溫](../../../control/slider/color-temperature.svg) |
| [Select、Text-select](../../../control/select/README.md) | [Select 和 Text-select，勾選 Immediately-Apply](../../../control/select/full-screen.svg)、[Select，第一個選項](../../../control/select/first.svg)、[Select，最後一個選項](../../../control/select/last.svg)、[Select，選項超過 10 個](../../../control/select/many.svg)、[Select 和 Text-select，不勾選 Immediately-Apply](../../../control/select/apply.svg) |
| [Color](../../../control/color/README.md) | [Color，勾選 Immediately-Apply](../../../control/color/full-screen.svg)、[Color，不勾選 Immediately-Apply](../../../control/color/apply.svg) |
| [Plus / Minus Slider](../../../control/plus-minus/README.md) | [Plus / Minus Slider，還沒轉動](../../../control/plus-minus/full-screen.svg)、[Plus / Minus Slider，往右轉一格](../../../control/plus-minus/increase.svg) |
| [Date、Time、Datetime](../../../control/date-time/README.md) | [Date，選到月](../../../control/date-time/date.svg)、[Date，改年份](../../../control/date-time/year.svg)、[Time，選到小時](../../../control/date-time/time.svg)、[Datetime，選到分鐘](../../../control/date-time/datetime.svg) |
| [Panel](../../../panel/README.md) | [Lights panel，燈光開啟](../../../panel/lights.svg)、[Lights panel，燈光關閉](../../../panel/lights-off.svg)、[Lights panel，Knob UX，目前的 control 是亮度](../../../panel/lights-knob-ux.svg)、[Lights panel，Knob UX，目前的 control 是開關](../../../panel/lights-knob-ux-center.svg)、[Climate panel](../../../panel/climate.svg)、[吸頂燈遙控器 panel，共兩個 panel](../../../panel/ceiling-light-remote.svg) |
| [設定與小工具](../../../settings/README.md) | [設定清單，亮度](../../../settings/menu.svg)、[設定清單，音量](../../../settings/menu-volume.svg)、[螢幕亮度](../../../settings/brightness.svg)、[音量](../../../settings/volume.svg)、[關閉螢幕](../../../settings/screen-off.svg)、[後台網址](../../../settings/address.svg) |
| [倒數計時](../../../apps/countdown/README.md) | [倒數計時，設定時間](../../../apps/countdown/set.svg)、[倒數計時，設定長時間](../../../apps/countdown/set-long.svg)、[倒數計時，倒數中](../../../apps/countdown/running.svg)、[倒數計時，暫停](../../../apps/countdown/paused.svg)、[倒數計時，精確調整分鐘](../../../apps/countdown/held.svg)、[倒數計時，從 1 分鐘加到 2 分鐘](../../../apps/countdown/more.svg)、[倒數計時，下次再加到 3 分鐘](../../../apps/countdown/more-again.svg) |
| [已斷線](../../../system/offline/README.md) | [Panel，已斷線](../../../system/offline/panel.svg) |

<!-- end -->

[回到外圈下方](../README.md)
