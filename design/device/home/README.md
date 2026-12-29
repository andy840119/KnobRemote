# Home

從 Home 看到的 info card，一個 page 一張。規則見 [info-card.md](../../../spec/model/info-card.md) 和 [ui-structure.md](../../../spec/device/ui-structure.md)。

<table>
<tr>
<td align="center" width="186"><img src="light.svg" width="160" alt="燈光"><br>燈光</td>
<td align="center" width="186"><img src="light-off.svg" width="160" alt="燈光關閉"><br>燈光關閉</td>
<td align="center" width="186"><img src="climate.svg" width="160" alt="冷氣"><br>冷氣</td>
<td align="center" width="186"><img src="button.svg" width="160" alt="情境"><br>情境</td>
</tr>
<tr>
<td align="center" width="186"><img src="light-icon-left.svg" width="160" alt="燈光，圖示在左"><br>燈光，圖示在左</td>
<td align="center" width="186"><img src="light-off-icon-left.svg" width="160" alt="燈光關閉，圖示在左"><br>燈光關閉，圖示在左</td>
<td align="center" width="186"><img src="climate-icon-left.svg" width="160" alt="冷氣，圖示在左"><br>冷氣，圖示在左</td>
<td align="center" width="186"><img src="button-icon-left.svg" width="160" alt="情境，圖示在左"><br>情境，圖示在左</td>
</tr>
</table>

使用者在後台的編輯介面自由排版，所以每張 info card 可能都不一樣。這裡畫的是兩種排版的例子：上排圖示在上，下排圖示在左，內容都整組放在正中央。項目可以設定什麼，見 [info-card.md](../../../spec/model/info-card.md#項目)。

背景是 page 顏色的暗色，不管家電有沒有開啟都一樣，用來分辨現在是哪個 page。

切換時，內容先到達並在移動中變淡和變清楚，兩個背景的交界是一條斜線，慢慢跟上（[實際速度](switch.svg)）：

<img src="switch-frames.svg" width="827" alt="切換 info card 的五個瞬間：0、60、150、300、600 ms">

底部的刻度是 page 的位置，白色的長刻度是目前的 page。大小和 panel 的刻度一樣，進出 page 時不會變。

## 使用的共用元件

<!-- patterns-of home/ -->

| 分類 | 共用元件 |
| --- | --- |
| 容器 | [Info card](../ui-library/container/info-card/README.md) `container-info-card` |
| 外圈 | [Page](../ui-library/ring/page/README.md) `ring-page` |

<!-- end -->

[回到裝置畫面設計](../README.md)
