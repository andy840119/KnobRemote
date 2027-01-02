# 硬體測試

從網頁後台的「測試」分頁開始後顯示的畫面，每個硬體一個測試。要顯示哪一個，在網頁上選。
這裡照韌體實際的樣子畫，程式在 [ui.cpp](../../../components/knob_remote/ui.cpp)，數值和文字在 [style.h](../../../components/knob_remote/style.h)。

<table>
<tr>
<td align="center" width="186"><img src="knob.svg" width="160" alt="旋鈕"><br>旋鈕</td>
<td align="center" width="186"><img src="touch.svg" width="160" alt="觸控，按住時"><br>觸控，按住時</td>
<td align="center" width="186"><img src="vibration.svg" width="160" alt="震動"><br>震動</td>
<td align="center" width="186"><img src="speaker.svg" width="160" alt="喇叭"><br>喇叭</td>
</tr>
<tr>
<td align="center" width="186"><img src="microphone.svg" width="160" alt="麥克風"><br>麥克風</td>
<td align="center" width="186"><img src="lights.svg" width="160" alt="燈環，單一顏色"><br>燈環，單一顏色</td>
<td align="center" width="186"><img src="lights-one-by-one.svg" width="160" alt="燈環，逐顆"><br>燈環，逐顆</td>
<td align="center" width="186"><img src="battery.svg" width="160" alt="電池"><br>電池</td>
</tr>
<tr>
<td align="center" width="186"><img src="sd-card.svg" width="160" alt="SD 卡"><br>SD 卡</td>
</tr>
</table>

| 測試 | 內容 |
| --- | --- |
| 旋鈕 | 指針跟著旋鈕轉，轉一圈回到原位。中間是目前的位置，下面是往左和往右各轉了幾格 |
| 觸控 | 圓點跟著手指，中間顯示手勢 |
| 震動、喇叭 | 中間顯示正在做的動作 |
| 麥克風 | 左右各一條音量，都從下往上增加。中間是比較大聲的那個，單位是 dB |
| 燈環 | 每個圓點是一顆燈，位置和實際的燈相同。逐顆時，中間是第幾顆 |
| SD 卡 | 中間顯示測試中、讀寫正常，或哪一步失敗 |
| 電池 | 外圈是估計電量，中間是電壓。插 USB 時沒有電量，下面顯示「USB 供電」。校正時下面是「充飽後拔掉 USB」，拔掉後是「校正中」和經過的時間 |

## 螢幕

測試螢幕本身的圖案，佔滿整個螢幕，沒有名稱和網址。

<table>
<tr>
<td align="center" width="186"><img src="screen-indicator.svg" width="160" alt="轉動的指標"><br>轉動的指標</td>
<td align="center" width="186"><img src="screen-bar-x.svg" width="160" alt="直條左右移動"><br>直條左右移動</td>
<td align="center" width="186"><img src="screen-bar-y.svg" width="160" alt="橫條上下移動"><br>橫條上下移動</td>
</tr>
<tr>
<td align="center" width="186"><img src="screen-checker.svg" width="160" alt="棋盤格"><br>棋盤格</td>
<td align="center" width="186"><img src="screen-lines.svg" width="160" alt="細線"><br>細線</td>
<td align="center" width="186"><img src="screen-gradient.svg" width="160" alt="漸層"><br>漸層</td>
</tr>
</table>

另外還有紅、綠、藍、白、黑五種純色。會動的圖案下方可以顯示 fps。細線的圖縮小後會有雜紋，要看清楚請開啟 [原圖](screen-lines.svg) 放大。

## 版面

| 項目 | 數值 |
| --- | --- |
| 外圈 | 外半徑 180，寬 34，完整一圈，底色 `#264564` |
| 外圈填滿的部分、手指的圓點 | `#3698fa` |
| 指針 | 白色，8°，寬 46，四周是 2 px 的分隔線 |
| 麥克風的音量 | 左右各 160° |
| 燈 | 半徑 15，圓心離螢幕中心 158，沒亮時是 `#264564` |
| 手指的圓點 | 半徑 20 |
| 名稱 | 24，次要文字的顏色，Y 82 |
| 主要數值 | 96，Y 162 |
| 訊息 | 24，Y 180 |
| 主要數值下面的文字 | 24，Y 236，分成左右時 X 是 120 和 240 |
| 網址 | 24，次要文字的顏色，Y 272，最寬 212，太長時捲動 |
| 背景 | 黑色，中間沒有底色 |

這些畫面只用了[共用的](../constants/README.md)顏色和文字大小，沒有使用 [ui-library/](../ui-library/README.md) 的元件。

[回到裝置畫面設計](../README.md)
