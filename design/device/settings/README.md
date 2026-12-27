# 設定與小工具

從畫面上方下滑拉出。規則見 [settings.md](../../../spec/device/settings.md)。

<table>
<tr>
<td align="center" width="186"><img src="list.svg" width="160" alt="設定與小工具，亮度"><br>設定與小工具，亮度</td>
<td align="center" width="186"><img src="list-sound.svg" width="160" alt="設定與小工具，聲音"><br>設定與小工具，聲音</td>
<td align="center" width="186"><img src="list-countdown.svg" width="160" alt="設定與小工具，倒數"><br>設定與小工具，倒數</td>
</tr>
<tr>
<td align="center" width="186"><img src="brightness.svg" width="160" alt="螢幕亮度"><br>螢幕亮度</td>
</tr>
</table>

設定與小工具和 [Select](../control/select/README.md) 使用同一套畫面和動畫，中間多了圖示和目前的數值。點下方的「︿」會關閉。沒有喇叭的裝置不顯示「聲音」。

小工具從同一個清單進入，畫面在 [apps/](../apps/README.md)。

## 使用的共用元件

<!-- patterns-of settings/ -->

| 分類 | 共用元件 |
| --- | --- |
| 容器 | [全螢幕 UI](../ui-library/container/overlay/README.md) `container-overlay` |
| 外圈 | [量](../ui-library/ring/level/README.md) `ring-level`、[Page](../ui-library/ring/page/README.md) `ring-page` |
| 外圈下方 | [按鈕](../ui-library/ring-bottom/button/README.md) `ring-bottom-button` |
| 中間 | [數值](../ui-library/middle/value/README.md) `middle-value`、[選項](../ui-library/middle/options/README.md) `middle-options` |

<!-- end -->

[回到裝置畫面設計](../README.md)
