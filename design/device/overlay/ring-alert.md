# 外圈：提醒

程式裡的名稱：`ring-alert`。表示現在需要使用者注意。

<p align="center"><img src="ring-alert-animated.svg" width="300" alt="提醒，實際速度"></p>

<img src="ring-alert.svg" width="100%" alt="提醒的各種狀態">

## 狀態

- **閃爍：** 60 條刻度像時鐘一樣排滿一圈，全部一起閃爍，亮 0.5 秒、暗 0.5 秒，直到使用者停止。

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 刻度 | 60 條，每 6° 一條，2.4° |
| 長度 | 一般 20，每 5 條一條 32 |
| 底部 | 沒有，碰任意位置都會停止 |
| 要給的資料 | 顏色 |

共同的位置、進場和退場見 [全螢幕 UI 的共用樣式](README.md)。

## 使用者

這張表由 `build.py` 產生。改了這個樣式，表裡的畫面都會一起改變。

<!-- used-by ring-alert -->

| 使用者 | 畫面 |
| --- | --- |
| [設定與小工具](../settings/README.md) | [倒數計時，時間到](../settings/countdown-alert.svg) |

<!-- end -->

[回到共用樣式](README.md)
