# 倒數計時

設定一段時間，時間到時提醒。規則見 [settings.md](../../../../spec/device/settings.md)。

<table>
<tr>
<td align="center"><img src="set.svg" width="160" alt="設定時間"><br>設定時間</td>
<td align="center"><img src="running.svg" width="160" alt="倒數中"><br>倒數中</td>
<td align="center"><img src="paused.svg" width="160" alt="暫停"><br>暫停</td>
<td align="center"><img src="alert.svg" width="160" alt="時間到"><br>時間到</td>
</tr>
</table>

## 操作

| 畫面 | 轉旋鈕 | 點一下或短碰 |
| --- | --- | --- |
| 設定時間 | 改變時間 | 開始 |
| 倒數中 | 沒有作用 | 暫停 |
| 暫停 | 沒有作用 | 繼續 |
| 時間到 | 沒有作用 | 停止提醒 |

## 畫面

- **設定時間：** 外圈有白色指針，表示可以轉。下方整塊填滿的是「開始」。
- **倒數中：** 指針消失，外圈隨時間變短。
- **暫停：** 停在原地，顏色換成黃色。
- **時間到：** 喚醒螢幕並震動，外圈的刻度閃爍，直到使用者停止。[實際速度](../../ui-library/ring-alert/animated.svg)

「時間到」和[裝置狀態](../../system/README.md)使用同一個設計。

## 使用的共用元件

<!-- patterns-of apps/countdown/ -->

| 位置 | 共用元件 |
| --- | --- |
| 容器 | [全螢幕 UI](../../ui-library/container-overlay/README.md) `container-overlay` |
| 外圈 | [量](../../ui-library/ring-level/README.md) `ring-level`、[進度](../../ui-library/ring-progress/README.md) `ring-progress`、[提醒](../../ui-library/ring-alert/README.md) `ring-alert` |
| 中間 | [數值](../../ui-library/middle-value/README.md) `middle-value`、[狀態](../../ui-library/middle-status/README.md) `middle-status` |
| 下方 | [開始、暫停](../../ui-library/bottom-play/README.md) `bottom-play` |

<!-- end -->

[回到小工具](../README.md)
