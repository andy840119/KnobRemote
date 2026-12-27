# 已斷線

和 HA 失去連線時的畫面。規則見 [interaction.md](../../../../spec/device/interaction.md#斷線與閒置)。

<table>
<tr>
<td align="center" width="186"><img src="home.svg" width="160" alt="Home，已斷線"><br>Home，已斷線</td>
<td align="center" width="186"><img src="panel.svg" width="160" alt="Panel，已斷線"><br>Panel，已斷線</td>
</tr>
</table>

- **Home：** 只留 page 的名稱、背景顏色和下方的刻度。不顯示數值，因為可能已經過期。
- **Panel：** Control 變暗，back button 維持原樣，仍然可以回 Home。

## 使用的共用元件

<!-- patterns-of system/offline/ -->

| 分類 | 共用元件 |
| --- | --- |
| 外圈 | [Page](../../ui-library/ring/page/README.md) `ring-page` |
| 外圈下方 | [按鈕](../../ui-library/ring-bottom/button/README.md) `ring-bottom-button` |
| 中間 | [狀態](../../ui-library/middle/status/README.md) `middle-status` |
| Panel | [整個 panel](../../ui-library/panel/layout/README.md) `panel-layout`、[區塊](../../ui-library/panel/segment/README.md) `panel-segment`、[中心](../../ui-library/panel/center/README.md) `panel-center` |

<!-- end -->

[回到裝置狀態](../README.md)
