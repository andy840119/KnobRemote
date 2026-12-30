# 倒數計時

設定一段時間，時間到時提醒。規則見 [settings.md](../../../../spec/device/settings.md)。

<table>
<tr>
<td align="center" width="186"><img src="set.svg" width="160" alt="設定時間"><br>設定時間</td>
<td align="center" width="186"><img src="set-long.svg" width="160" alt="設定長時間"><br>設定長時間</td>
<td align="center" width="186"><img src="running.svg" width="160" alt="倒數中"><br>倒數中</td>
<td align="center" width="186"><img src="paused.svg" width="160" alt="暫停"><br>暫停</td>
</tr>
<tr>
<td align="center" width="186"><img src="held.svg" width="160" alt="精確調整分鐘"><br>精確調整分鐘</td>
<td align="center" width="186"><img src="more.svg" width="160" alt="從 1 分鐘加到 2 分鐘"><br>從 1 分鐘加到 2 分鐘</td>
<td align="center" width="186"><img src="more-again.svg" width="160" alt="下次再加到 3 分鐘"><br>下次再加到 3 分鐘</td>
<td align="center" width="186"><img src="home.svg" width="160" alt="在 Home 上方"><br>在 Home 上方</td>
</tr>
<tr>
<td align="center" width="186"><img src="alert.svg" width="160" alt="時間到"><br>時間到</td>
</tr>
</table>

## 操作

| 畫面 | 轉旋鈕 | 點中間 | 點下方 |
| --- | --- | --- | --- |
| 設定時間 | 選時間 | 開始 | 返回 |
| 倒數中 | 加減時間 | 暫停 | 回到 Home |
| 暫停 | 加減時間 | 繼續 | 取消 |
| 時間到 | 沒有作用 | 停止提醒 | 停止提醒 |

## 畫面

- **三個畫面的位置相同：** 中間的圖示是點中間會做的事，下方的按鈕是離開或取消。外圈都有白色指針，表示可以轉。
- **設定時間：** 外圈的每條刻度是一個可以選的時間，不照時間的比例。刻度超過 60 條時，改用填滿的外圈。
- **倒數中：** 外圈隨時間變短。
- **加減時間：** 標題換成加減了多少，用計時的顏色，1 秒後變回來。
- **超過原本的時間：** 外圈是滿的，所以指針往前推 9°，蓋到按鈕的邊緣，再彈回來。細縫只在轉動時出現，標示上一次設定好的時間，加得越多越往回退，停下來 1 秒後消失。
- **暫停：** 停在原地，顏色換成黃色。
- **1 小時以上：** 顯示「時:分:秒」，數字從 96 px 縮小成 68 px，10 小時以上是 48 px，才不會碰到指針。
- **精確調整：** 手指放在數字上時，那個數字和 Date 一樣有填滿的背景和箭頭。標題和圖示讓出位置，外圈換成那個數字的刻度，時是 24 條，分和秒是 60 條。
- **在 Home 上方：** 高 36 px、寬 64° 的一段，用計時的顏色。它比看起來好點，觸控範圍到 64 px 高。
- **時間到：** 喚醒螢幕並震動，外圈的刻度閃爍，直到使用者停止。[實際速度](../../ui-library/ring/alert/animated.svg)

「時間到」和[裝置狀態](../../system/README.md)使用同一個設計。

## 使用的共用元件

<!-- patterns-of apps/countdown/ -->

| 分類 | 共用元件 |
| --- | --- |
| 容器 | [全螢幕 UI](../../ui-library/container/overlay/README.md) `container-overlay`、[Info card](../../ui-library/container/info-card/README.md) `container-info-card` |
| 外圈 | [量](../../ui-library/ring/level/README.md) `ring-level`、[刻度](../../ui-library/ring/ticks/README.md) `ring-ticks`、[Page](../../ui-library/ring/page/README.md) `ring-page`、[提醒](../../ui-library/ring/alert/README.md) `ring-alert` |
| 外圈下方 | [按鈕](../../ui-library/ring-bottom/button/README.md) `ring-bottom-button` |
| 中間 | [欄位](../../ui-library/middle/fields/README.md) `middle-fields`、[狀態](../../ui-library/middle/status/README.md) `middle-status` |

<!-- end -->

[回到小工具](../README.md)
