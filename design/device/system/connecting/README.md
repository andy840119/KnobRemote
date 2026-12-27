# 連線中

開機後正在連線時的畫面，連上之後直接換到 Home。

<table>
<tr>
<td align="center" width="186"><img src="../../ui-library/ring/waiting/animated.svg" width="160" alt="實際速度"><br>實際速度</td>
<td align="center" width="186"><img src="full-screen.svg" width="160" alt="其中一個瞬間"><br>其中一個瞬間</td>
</tr>
</table>

外圈的長條繞圈，表示正在處理。動畫見 [animation.md](../../../../spec/device/animation.md#等待)。

## 使用的共用元件

<!-- patterns-of system/connecting/ -->

| 分類 | 共用元件 |
| --- | --- |
| 容器 | [全螢幕 UI](../../ui-library/container/overlay/README.md) `container-overlay` |
| 外圈 | [等待](../../ui-library/ring/waiting/README.md) `ring-waiting` |
| 中間 | [狀態](../../ui-library/middle/status/README.md) `middle-status` |

<!-- end -->

[回到裝置狀態](../README.md)
