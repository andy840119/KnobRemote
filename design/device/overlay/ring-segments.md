# 外圈：分段

程式裡的名稱：`ring-segments`。表示在少數幾個選項裡選到哪一個，可以用旋鈕改變。最多 8 段，超過時改用[刻度](ring-ticks.md)。

<img src="ring-segments.svg" width="100%" alt="分段的各種狀態">

## 狀態

- **查看：** 每個選項一段，各有自己的顏色。目前的用亮色，其他用暗色。
- **轉動：** 亮的那一段直接換成下一段。
- **到底：** 目前的那一段變紅一下，不會繞回另一端。

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 外圈 | 外半徑 178，寬 32，從 211° 到 149°，共 298° |
| 每段之間 | 2° |
| 指針 | 沒有，亮的那一段就是目前的位置 |
| 要給的資料 | 每個選項的顏色、目前第幾個 |

共同的位置、進場和退場見 [全螢幕 UI 的共用樣式](README.md)。

## 使用者

這張表由 `build.py` 產生。改了這個樣式，表裡的畫面都會一起改變。

<!-- used-by ring-segments -->

| 使用者 | 畫面 |
| --- | --- |
| [Select、Text-select](../control/select.md) | [Select 和 Text-select，勾選 Immediately-Apply](../control/select.svg)、[Select，第一個選項](../control/select-first.svg)、[Select，最後一個選項](../control/select-last.svg)、[Select 和 Text-select，不勾選 Immediately-Apply](../control/select-apply.svg) |
| [設定與小工具](../README.md#設定與小工具) | [設定與小工具，亮度](../settings/list.svg)、[設定與小工具，聲音](../settings/list-sound.svg)、[設定與小工具，倒數](../settings/list-countdown.svg) |

<!-- end -->

[回到共用樣式](README.md)
