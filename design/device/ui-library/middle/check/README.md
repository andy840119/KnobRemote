# 中間：打勾

程式裡的名稱：`middle-check`。數值改變、還沒套用時出現在右下角。點中間任何地方都算套用，打勾只是提示。

<img src="states.svg" width="327" alt="打勾的各種狀態">

它疊在其他中間的元件上面，內容的大小和位置不變。

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 大小 | 60 |
| 位置 | 中心 (266, 246)，在每個畫面都相同 |
| 外框 | 壓在色塊上時，加一圈寬 6 的背景色 |
| 要給的資料 | 要不要外框 |

## 使用者

這張表由 `build.py` 產生。改了這個元件，表裡的畫面都會一起改變。

<!-- used-by middle-check -->

| 使用者 | 畫面 |
| --- | --- |
| [Slider](../../../control/slider/README.md) | [Slider，不勾選 Immediately-Apply](../../../control/slider/apply.svg) |
| [Select、Text-select](../../../control/select/README.md) | [Select 和 Text-select，不勾選 Immediately-Apply](../../../control/select/apply.svg) |
| [Color](../../../control/color/README.md) | [Color，不勾選 Immediately-Apply](../../../control/color/apply.svg) |
| [Date、Time、Datetime](../../../control/date-time/README.md) | [Date，選到月](../../../control/date-time/date.svg)、[Date，改年份](../../../control/date-time/year.svg)、[Time，選到小時](../../../control/date-time/time.svg)、[Datetime，選到分鐘](../../../control/date-time/datetime.svg) |

<!-- end -->

[回到中間](../README.md)
