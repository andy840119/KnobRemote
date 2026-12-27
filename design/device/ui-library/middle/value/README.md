# 中間：數值

程式裡的名稱：`middle-value`。一個標題和一個大數字，用在可以調整的數值和倒數的時間。

<img src="states.svg" width="494" alt="數值的各種狀態">

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 底色的圓 | 半徑 140 |
| 標題 | 24，Y 84 |
| 數字 | 96，Y 170，單位用 40 |
| 要給的資料 | 標題、數值、單位（選填）、底色 |

## 使用者

這張表由 `build.py` 產生。改了這個元件，表裡的畫面都會一起改變。

<!-- used-by middle-value -->

| 使用者 | 畫面 |
| --- | --- |
| [Slider](../../../control/slider/README.md) | [Slider，勾選 Immediately-Apply](../../../control/slider/full-screen.svg)、[Slider，亮度低的時候](../../../control/slider/low.svg)、[Slider，不勾選 Immediately-Apply](../../../control/slider/apply.svg)、[Slider，目標溫度](../../../control/slider/temperature.svg)、[Slider，色溫](../../../control/slider/color-temperature.svg) |
| [設定與小工具](../../../settings/README.md) | [螢幕亮度](../../../settings/brightness.svg) |
| [倒數計時](../../../apps/countdown/README.md) | [倒數計時，設定時間](../../../apps/countdown/set.svg)、[倒數計時，倒數中](../../../apps/countdown/running.svg)、[倒數計時，暫停](../../../apps/countdown/paused.svg) |

<!-- end -->

[回到中間](../README.md)
