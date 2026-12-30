# 中間：欄位

程式裡的名稱：`middle-fields`。並排的幾個數字，一次調整一個。選到的有底色，上下有箭頭表示可以轉。

<img src="states.svg" width="494" alt="欄位的各種狀態">

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 數字 | 一行用 44 或 68；日期和時間兩行用 32 和 48 |
| 選到的數字 | 整塊填滿顏色，黑字 |
| 箭頭 | 寬 30，高 15，閃爍方式見 [animation.md](../../../../../spec/device/animation.md#選到的數字) |
| 要給的資料 | 每一行的數字、選到第幾個、顏色 |

## 使用者

這張表由 `build.py` 產生。改了這個元件，表裡的畫面都會一起改變。

<!-- used-by middle-fields -->

| 使用者 | 畫面 |
| --- | --- |
| [Date、Time、Datetime](../../../control/date-time/README.md) | [Date，選到月](../../../control/date-time/date.svg)、[Date，改年份](../../../control/date-time/year.svg)、[Time，選到小時](../../../control/date-time/time.svg)、[Datetime，選到分鐘](../../../control/date-time/datetime.svg) |
| [倒數計時](../../../apps/countdown/README.md) | [倒數計時，精確調整分鐘](../../../apps/countdown/held.svg) |

<!-- end -->

[回到中間](../README.md)
