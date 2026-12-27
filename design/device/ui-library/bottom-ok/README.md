# 下方：OK

程式裡的名稱：`bottom-ok`。勾選 Immediately-Apply，或一律立即送出的 control。點螢幕任意位置都等於點 OK。

<img src="states.svg" width="160" alt="OK的各種狀態">

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 位置 | 外半徑 178，寬 64，角度 180°，寬度 60°，貼齊螢幕底部 |
| 點了之後 | 關閉畫面。點螢幕其他地方也一樣 |
| 要給的資料 | 沒有 |

## 使用者

這張表由 `build.py` 產生。改了這個元件，表裡的畫面都會一起改變。

<!-- used-by bottom-ok -->

| 使用者 | 畫面 |
| --- | --- |
| [Slider](../../control/slider/README.md) | [Slider，勾選 Immediately-Apply](../../control/slider/full-screen.svg)、[Slider，亮度低的時候](../../control/slider/low.svg)、[Slider，目標溫度](../../control/slider/temperature.svg)、[Slider，色溫](../../control/slider/color-temperature.svg) |
| [Select、Text-select](../../control/select/README.md) | [Select 和 Text-select，勾選 Immediately-Apply](../../control/select/full-screen.svg)、[Select，第一個選項](../../control/select/first.svg)、[Select，最後一個選項](../../control/select/last.svg)、[Select，選項超過 10 個](../../control/select/many.svg) |
| [Color](../../control/color/README.md) | [Color，勾選 Immediately-Apply](../../control/color/full-screen.svg) |
| [Plus / Minus Slider](../../control/plus-minus/README.md) | [Plus / Minus Slider，還沒轉動](../../control/plus-minus/full-screen.svg)、[Plus / Minus Slider，往右轉一格](../../control/plus-minus/increase.svg) |
| [設定與小工具](../../settings/README.md) | [螢幕亮度](../../settings/brightness.svg) |

<!-- end -->

[回到 UI library](../README.md)
