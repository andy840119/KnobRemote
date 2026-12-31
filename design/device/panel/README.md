# Panel

一個 page 裡的 panel，由外圈的區塊、中心和 back button 組成。規則見 [panel.md](../../../spec/model/panel.md) 和 [panel-layout.md](../../../spec/model/panel-layout.md)。每種 control 放在不同位置的樣子，見各個 control 的文件。

<table>
<tr>
<td align="center" width="186"><img src="lights.svg" width="160" alt="Lights panel，燈光開啟"><br>Lights panel，燈光開啟</td>
<td align="center" width="186"><img src="lights-off.svg" width="160" alt="Lights panel，燈光關閉"><br>Lights panel，燈光關閉</td>
<td align="center" width="186"><img src="lights-knob-ux.svg" width="160" alt="Lights panel，Knob UX，目前的 control 是亮度"><br>Lights panel，Knob UX，目前的 control 是亮度</td>
</tr>
<tr>
<td align="center" width="186"><img src="lights-knob-ux-center.svg" width="160" alt="Lights panel，Knob UX，目前的 control 是開關"><br>Lights panel，Knob UX，目前的 control 是開關</td>
<td align="center" width="186"><img src="climate.svg" width="160" alt="Climate panel"><br>Climate panel</td>
<td align="center" width="186"><img src="ceiling-light-remote.svg" width="160" alt="吸頂燈遙控器 panel，共兩個 panel"><br>吸頂燈遙控器 panel，共兩個 panel</td>
</tr>
</table>

- 沒有開啟的區塊是同色相的暗色，開啟的區塊整塊填滿。
- Slider 的區塊依數值填滿，從逆時針那一端開始。填滿的顏色比「開啟」暗，兩個顏色的交界就是目前的位置。
- Plus / Minus Slider 看起來和 Button 一樣，多一個小的 ± 符號。
- 每個 control 只顯示名稱或狀態其中一個，在後台選擇。中心是一個大圖示加一行字。
- Knob UX 用白色粗框標示目前的 control，轉旋鈕切換。
- 有多個 panel 時，back button 下緣的刻度表示目前是第幾個。只有一個時不顯示。

顯示名稱或狀態的差別：

<img src="name-or-state.svg" width="494" alt="同一個 panel：預設、全部顯示狀態、全部顯示名稱">

預設值見 [control.md](../../../spec/model/control.md#顯示名稱或狀態)。外圈左右兩側最多放兩個中文字，放不下時只顯示圖示。

## 使用的共用元件

<!-- patterns-of panel/ -->

| 分類 | 共用元件 |
| --- | --- |
| 外圈 | [Page](../ui-library/ring/page/README.md) `ring-page` |
| 外圈下方 | [按鈕](../ui-library/ring-bottom/button/README.md) `ring-bottom-button` |
| Panel | [整個 panel](../ui-library/panel/layout/README.md) `panel-layout`、[區塊](../ui-library/panel/segment/README.md) `panel-segment`、[中心](../ui-library/panel/center/README.md) `panel-center` |

<!-- end -->

[回到裝置畫面設計](../README.md)
