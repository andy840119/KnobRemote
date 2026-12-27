# 斷線與啟動

裝置沒辦法正常操作時的畫面。規則見 [interaction.md](../../../spec/device/interaction.md#斷線與閒置)。

<table>
<tr>
<td align="center" width="33%"><img src="offline-home.svg" width="240" alt="Home，已斷線"><br>Home，已斷線</td>
<td align="center" width="33%"><img src="offline-panel.svg" width="240" alt="Panel，已斷線"><br>Panel，已斷線</td>
<td align="center" width="33%"><img src="connecting.svg" width="240" alt="開機連線中"><br>開機連線中</td>
</tr>
<tr>
<td align="center" width="33%"><img src="not-configured.svg" width="240" alt="還沒有任何 page"><br>還沒有任何 page</td>
</tr>
</table>

四種狀態使用同一個設計：中間的圓形色塊放圖示和一句話，紅色需要注意，藍色正在進行或等待設定。「時間到」也是，放在[設定與小工具](../settings/README.md)。

斷線時不顯示數值，因為可能已經過期。連線中的外圈會轉動，見[實際速度](../overlay/ring-waiting-animated.svg)。

## 使用的共用樣式

<!-- patterns-of system/ -->

| 位置 | 共用樣式 |
| --- | --- |
| 外圈 | [等待](../overlay/ring-waiting.md) `ring-waiting` |
| 下方 | [回 Home](../overlay/bottom.md#bottom-home) `bottom-home`、[第幾個 page](../overlay/bottom.md#bottom-pages) `bottom-pages` |

<!-- end -->

[回到裝置畫面設計](../README.md)
