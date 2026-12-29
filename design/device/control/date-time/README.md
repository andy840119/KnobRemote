# Date、Time、Datetime

調整日期、時間，或兩者。每個數字分開調整。

規則以 [spec/device/controls.md](../../../../spec/device/controls.md) 為準，設定項目見 [spec/model/control.md](../../../../spec/model/control.md)。

## 放在 panel 的樣式

<img src="date-panel.svg" width="827" alt="Date 在 panel 的五種位置">

<img src="time-panel.svg" width="827" alt="Time 在 panel 的五種位置">

<img src="datetime-panel.svg" width="827" alt="Datetime 在 panel 的五種位置">

- 日期只顯示月和日，年份在全螢幕 UI 才看得到。
- Datetime 放在外圈時有兩行，所以沒有圖示。

## 操作

| 步驟 | Normal UX | Knob UX |
| --- | --- | --- |
| 打開 | 點一下 control | 短碰任意位置 |
| 選擇數字 | 點那個數字 | 上下或左右按壓滑動 |
| 改變數字 | 轉旋鈕 | 轉旋鈕 |
| 送出 | 點中間數字以外的地方 | 短碰任意位置 |
| 不送出 | 點「返回」或上滑 | 上滑 |

快速操作時不放開手指，見 [Date、Time、Datetime](../../../../spec/device/controls.md#datetimedatetime)。

## 全螢幕 UI

<img src="date-steps.svg" width="827" alt="Date：打開時選到月、選日、轉動後出現打勾、點中間送出、點返回不送出">

- 填滿的方塊是目前選到的數字。外圈每個可以選的數值一條刻度，白色指針是目前的數值。
- 選到的數字上下各有一個箭頭，一直閃爍，表示可以用旋鈕改變。往右轉時上面的箭頭變白，往左轉時下面的變白。
- 月和日到最大或最小之後繼續轉，不會繞回另一端，指針變紅一下。時和分從頭開始，不會改變另一個數字。
- 年沒有盡頭，外圈一次顯示 20 年。
- 日期打開時先選到月，時間先選到小時。
- 數字改變後，右下角才出現打勾。

<img src="date-arrows.svg" width="660" alt="選到的數字上下的箭頭：亮、暗、往右轉一格、往左轉一格">

<table><tr>
<td align="center" width="186"><img src="date.svg" width="160" alt="Date"><br>Date</td>
<td align="center" width="186"><img src="year.svg" width="160" alt="Date，改年份"><br>Date，改年份</td>
<td align="center" width="186"><img src="time.svg" width="160" alt="Time"><br>Time</td>
<td align="center" width="186"><img src="datetime.svg" width="160" alt="Datetime"><br>Datetime</td>
</tr></table>

## Immediately-Apply

沒有這個選項，一律和「不勾選」相同。

## 使用的共用元件

<!-- patterns-of control/date-time/ -->

| 分類 | 共用元件 |
| --- | --- |
| 容器 | [全螢幕 UI](../../ui-library/container/overlay/README.md) `container-overlay` |
| 外圈 | [刻度](../../ui-library/ring/ticks/README.md) `ring-ticks` |
| 外圈下方 | [按鈕](../../ui-library/ring-bottom/button/README.md) `ring-bottom-button` |
| 中間 | [欄位](../../ui-library/middle/fields/README.md) `middle-fields`、[打勾](../../ui-library/middle/check/README.md) `middle-check` |

<!-- end -->

[回到裝置畫面設計](../../README.md)
