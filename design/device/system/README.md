# 裝置狀態

裝置本身發生的事，例如斷線。每種事件一個資料夾，之後增加通知時也放在這裡。

<table>
<tr>
<td align="center" width="186"><a href="offline/README.md"><img src="offline/home.svg" width="160" alt="已斷線"></a><br><a href="offline/README.md">已斷線</a></td>
<td align="center" width="186"><a href="connecting/README.md"><img src="connecting/full-screen.svg" width="160" alt="連線中"></a><br><a href="connecting/README.md">連線中</a></td>
<td align="center" width="186"><a href="not-configured/README.md"><img src="not-configured/full-screen.svg" width="160" alt="尚未設定"></a><br><a href="not-configured/README.md">尚未設定</a></td>
</tr>
</table>

所有狀態使用同一個設計：中間的[圓形色塊](../ui-library/middle/status/README.md)放圖示和一句話。紅色表示需要注意，藍色表示正在進行或等待設定。

| 狀態 | 顏色 | 外圈 |
| --- | --- | --- |
| [已斷線](offline/README.md) | 紅 | 沒有，保留變暗的 Home 或 panel |
| [連線中](connecting/README.md) | 藍 | [等待](../ui-library/ring/waiting/README.md) |
| [尚未設定](not-configured/README.md) | 藍 | 沒有 |

倒數計時的[時間到](../apps/countdown/README.md)也用這個設計。

[回到裝置畫面設計](../README.md)
