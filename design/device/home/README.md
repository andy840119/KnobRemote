# Home

從 Home 看到的 info card，一個 page 一張。規則見 [info-card.md](../../../spec/model/info-card.md) 和 [ui-structure.md](../../../spec/device/ui-structure.md)。

<table>
<tr>
<td align="center" width="25%"><img src="light.svg" width="180" alt="燈光"><br>燈光</td>
<td align="center" width="25%"><img src="light-off.svg" width="180" alt="燈光關閉"><br>燈光關閉</td>
<td align="center" width="25%"><img src="climate.svg" width="180" alt="冷氣"><br>冷氣</td>
<td align="center" width="25%"><img src="button.svg" width="180" alt="情境"><br>情境</td>
</tr>
<tr>
<td align="center" width="25%"><img src="light-icon-left.svg" width="180" alt="燈光，圖示在左"><br>燈光，圖示在左</td>
<td align="center" width="25%"><img src="light-off-icon-left.svg" width="180" alt="燈光關閉，圖示在左"><br>燈光關閉，圖示在左</td>
<td align="center" width="25%"><img src="climate-icon-left.svg" width="180" alt="冷氣，圖示在左"><br>冷氣，圖示在左</td>
<td align="center" width="25%"><img src="button-icon-left.svg" width="180" alt="情境，圖示在左"><br>情境，圖示在左</td>
</tr>
</table>

Info card 的項目可以在後台調整，這裡畫的是兩種預設的[排法](../../../spec/model/info-card.md#排法)：上排圖示在上，下排圖示在左。內容整組放在正中央。

背景是 page 顏色的暗色，不管家電有沒有開啟都一樣，用來分辨現在是哪個 page。

切換時，兩個背景的交界是一條斜線，比中間的內容更早到達（[實際速度](switch.svg)）：

<img src="switch-frames.svg" width="100%" alt="切換 info card 的五個瞬間：0、30、60、120、300 ms">

底部的刻度是 page 的位置，白色的長刻度是目前的 page。

## 使用的共用樣式

<!-- patterns-of home/ -->

| 位置 | 共用樣式 |
| --- | --- |
| 外圈 | 沒有 |
| 下方 | [第幾個 page](../overlay/bottom.md#bottom-pages) `bottom-pages` |

<!-- end -->

[回到裝置畫面設計](../README.md)
