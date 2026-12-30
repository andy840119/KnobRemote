# 外圈：刻度

程式裡的名稱：`ring-ticks`。表示在一串固定的數值裡選到哪一個，可以用旋鈕改變。每個數值一條刻度，沒有「填滿多少」的意思。

<img src="states.svg" width="494" alt="刻度的各種狀態">

## 狀態

- **查看：** 白色指針蓋在目前的刻度上。
- **轉動：** 每轉一格，指針跳到下一條刻度。
- **到底：** 指針變紅一下，數值停在那裡，不會繞回另一端。

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 刻度的範圍 | 從 216° 到 144°，兩端各比外圈少 5° |
| 一般刻度 | 暗色，寬 18，3.2° |
| 長刻度 | 亮色，寬 32 |
| 超過 31 個時 | 刻度變細，1.6° |
| 長刻度的間隔 | 月 3、日 5、小時 6、分鐘 5 |
| 指針 | 白色，8°，寬 46，四周留一圈背景色 |
| 要給的資料 | 總共幾個、目前第幾個、長刻度的間隔、顏色 |

共同的規則見[外圈](../README.md)，進場和退場見[全螢幕 UI](../../container/overlay/README.md)。

## 使用者

這張表由 `build.py` 產生。改了這個元件，表裡的畫面都會一起改變。

<!-- used-by ring-ticks -->

| 使用者 | 畫面 |
| --- | --- |
| [Date、Time、Datetime](../../../control/date-time/README.md) | [Date，選到月](../../../control/date-time/date.svg)、[Date，改年份](../../../control/date-time/year.svg)、[Time，選到小時](../../../control/date-time/time.svg)、[Datetime，選到分鐘](../../../control/date-time/datetime.svg) |
| [倒數計時](../../../apps/countdown/README.md) | [倒數計時，設定時間](../../../apps/countdown/set.svg)、[倒數計時，設定長時間](../../../apps/countdown/set-long.svg)、[倒數計時，精確調整分鐘](../../../apps/countdown/held.svg) |

<!-- end -->

[回到外圈](../README.md)
