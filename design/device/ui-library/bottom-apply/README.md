# 下方：返回和打勾

程式裡的名稱：`bottom-apply`。要套用才會送出的 control。數值改變後，右下角出現打勾，點中間任何地方都算套用；點「返回」不送出。打勾大小 60，中心 (266, 246)，在每個畫面的位置都相同。壓在色塊上時，加一圈寬 6 的背景色外框，例如 Color。

<img src="states.svg" width="494" alt="返回和打勾的各種狀態">

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 位置 | 外半徑 178，寬 64，角度 180°，寬度 60°，貼齊螢幕底部 |
| 點了之後 | 不送出並關閉 |
| 要給的資料 | 數值有沒有改變、打勾要不要外框 |

## 使用者

這張表由 `build.py` 產生。改了這個元件，表裡的畫面都會一起改變。

<!-- used-by bottom-apply -->

| 使用者 | 畫面 |
| --- | --- |
| [Slider](../../control/slider/README.md) | [Slider，不勾選 Immediately-Apply](../../control/slider/apply.svg) |
| [Select、Text-select](../../control/select/README.md) | [Select 和 Text-select，不勾選 Immediately-Apply](../../control/select/apply.svg) |
| [Color](../../control/color/README.md) | [Color，不勾選 Immediately-Apply](../../control/color/apply.svg) |
| [Date、Time、Datetime](../../control/date-time/README.md) | [Date，選到月](../../control/date-time/date.svg)、[Time，選到小時](../../control/date-time/time.svg)、[Datetime，選到分鐘](../../control/date-time/datetime.svg) |

<!-- end -->

[回到 UI library](../README.md)
