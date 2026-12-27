# Date、Time、Datetime

調整日期、時間，或兩者。每個數字分開調整。

規則以 [spec/device/controls.md](../../../spec/device/controls.md) 為準，設定項目見 [spec/model/control.md](../../../spec/model/control.md)。

## 放在 panel 的樣式

<img src="date-panel.svg" width="100%" alt="Date 在 panel 的五種位置">

<img src="time-panel.svg" width="100%" alt="Time 在 panel 的五種位置">

<img src="datetime-panel.svg" width="100%" alt="Datetime 在 panel 的五種位置">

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

快速操作時不放開手指，見 [Date、Time、Datetime](../../../spec/device/controls.md#datetimedatetime)。

## 全螢幕 UI

<img src="date-steps.svg" width="100%" alt="Date：打開時選到月、選日、轉動後出現打勾、點中間送出、點返回不送出">

- 填滿的方塊是目前選到的數字，外圈是它在範圍裡的位置。
- 日期打開時先選到月，時間先選到小時。
- 數字改變後，右下角才出現打勾。

<table><tr>
<td align="center" width="33%"><img src="date.svg" width="240" alt="Date"><br>Date</td>
<td align="center" width="33%"><img src="time.svg" width="240" alt="Time"><br>Time</td>
<td align="center" width="33%"><img src="datetime.svg" width="240" alt="Datetime"><br>Datetime</td>
</tr></table>

## Immediately-Apply

沒有這個選項，一律和「不勾選」相同。

[回到所有畫面](../README.md)
