# 外圈：觸發

程式裡的名稱：`ring-trigger`。表示一個動作可以觸發，或已經送出。

<img src="states.svg" width="494" alt="觸發的各種狀態">

## 狀態

- **等待：** 一圈細的暗色，表示轉一格就會觸發。
- **亮起：** 整個外圈立即變亮，停 0.1 秒。
- **淡出中：** 亮色淡出，露出原本的細圈，然後畫面關閉。

沒有東西移動，因為移動的光圈在實機螢幕上不清楚。

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 等待的圈 | 外半徑 180，寬 16，一整圈 |
| 亮起的圈 | 外半徑 180，寬 34，一整圈 |
| 時間 | 停 0.1 秒，再用 0.25 秒淡出，見 [animation.md](../../../../../spec/device/animation.md#button-觸發) |
| 底部 | 沒有，外圈是一整圈 |
| 要給的資料 | 什麼時候觸發、顏色 |

共同的規則見[外圈](../README.md)，進場和退場見[全螢幕 UI](../../container/overlay/README.md)。

## 使用者

這張表由 `build.py` 產生。改了這個元件，表裡的畫面都會一起改變。

<!-- used-by ring-trigger -->

| 使用者 | 畫面 |
| --- | --- |
| [Switch](../../../control/switch/README.md) | [Switch，關閉](../../../control/switch/off.svg) |
| [Button](../../../control/button/README.md) | [Button，按住時](../../../control/button/hold.svg)、[Button，觸發時](../../../control/button/trigger.svg) |

<!-- end -->

[回到外圈](../README.md)
