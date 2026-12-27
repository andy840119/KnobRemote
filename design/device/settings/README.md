# 設定與小工具

從畫面上方下滑拉出。規則見 [settings.md](../../../spec/device/settings.md)。

<table>
<tr>
<td align="center" width="33%"><img src="list.svg" width="240" alt="設定與小工具，亮度"><br>設定與小工具，亮度</td>
<td align="center" width="33%"><img src="list-sound.svg" width="240" alt="設定與小工具，聲音"><br>設定與小工具，聲音</td>
<td align="center" width="33%"><img src="list-countdown.svg" width="240" alt="設定與小工具，倒數"><br>設定與小工具，倒數</td>
</tr>
<tr>
<td align="center" width="33%"><img src="brightness.svg" width="240" alt="螢幕亮度"><br>螢幕亮度</td>
<td align="center" width="33%"><img src="countdown-set.svg" width="240" alt="倒數計時，設定時間"><br>倒數計時，設定時間</td>
<td align="center" width="33%"><img src="countdown-running.svg" width="240" alt="倒數計時，倒數中"><br>倒數計時，倒數中</td>
</tr>
<tr>
<td align="center" width="33%"><img src="countdown-paused.svg" width="240" alt="倒數計時，暫停"><br>倒數計時，暫停</td>
<td align="center" width="33%"><img src="countdown-alert.svg" width="240" alt="倒數計時，時間到"><br>倒數計時，時間到</td>
</tr>
</table>

設定與小工具和 [Select](../control/select/README.md) 使用同一套畫面和動畫，中間多了圖示和目前的數值。點下方的「︿」會關閉。沒有喇叭的裝置不顯示「聲音」。

## 使用的共用樣式

<!-- patterns-of settings/ -->

| 位置 | 共用樣式 |
| --- | --- |
| 外圈 | [量](../overlay/ring-level.md) `ring-level`、[選項](../overlay/ring-options.md) `ring-options`、[進度](../overlay/ring-progress.md) `ring-progress`、[提醒](../overlay/ring-alert.md) `ring-alert` |
| 下方 | [OK](../overlay/bottom.md#bottom-ok) `bottom-ok`、[開始、暫停](../overlay/bottom.md#bottom-play) `bottom-play`、[收起](../overlay/bottom.md#bottom-close) `bottom-close` |

<!-- end -->

[回到裝置畫面設計](../README.md)
