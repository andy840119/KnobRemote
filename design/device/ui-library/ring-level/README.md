# 外圈：量

程式裡的名稱：`ring-level`。表示一個數值有多少，可以用旋鈕改變。

<img src="states.svg" width="660" alt="量的各種狀態">

## 狀態

- **查看：** 從起點到目前的數值用亮色，其餘用同色相的暗色。白色指針在交界。
- **轉動：** 指針和亮色直接跟著旋鈕移動。
- **還沒套用：** 不勾選 Immediately-Apply 時，用一條細縫標示改變前的數值。
- **到底：** 指針變紅一下，數值停在那裡，不會繞回另一端。

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 外圈 | 外半徑 178，寬 32，從 211° 到 149°，共 298° |
| 指針 | 白色，8°，寬 46，四周留一圈背景色 |
| 細縫 | 背景色，2.4° |
| 要給的資料 | 數值在範圍裡的比例、顏色、改變前的數值（選填） |

共同的規則見 [UI library](../README.md#外圈)，進場和退場見 [container-overlay](../container-overlay/README.md)。

## 使用者

這張表由 `build.py` 產生。改了這個元件，表裡的畫面都會一起改變。

<!-- used-by ring-level -->

| 使用者 | 畫面 |
| --- | --- |
| [Slider](../../control/slider/README.md) | [Slider，勾選 Immediately-Apply](../../control/slider/full-screen.svg)、[Slider，亮度低的時候](../../control/slider/low.svg)、[Slider，不勾選 Immediately-Apply](../../control/slider/apply.svg)、[Slider，目標溫度](../../control/slider/temperature.svg) |
| [設定與小工具](../../settings/README.md) | [螢幕亮度](../../settings/brightness.svg) |
| [倒數計時](../../apps/countdown/README.md) | [倒數計時，設定時間](../../apps/countdown/set.svg) |

<!-- end -->

[回到 UI library](../README.md)
