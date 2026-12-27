# 外圈：等待

程式裡的名稱：`ring-waiting`。表示裝置正在處理，不知道還要多久。

<img src="animated.svg" width="160" alt="等待，實際速度">

<img src="states.svg" width="660" alt="等待的各種狀態">

## 狀態

- **進行中：** 最高的長條帶頭，後面 8 條逐漸變矮，其餘維持最矮。帶頭的位置順時針繞圈。
- **結束：** 完成後直接換到下一個畫面。

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 長條 | 36 條，每 10° 一條，直角，寬 12 |
| 高度 | 最矮 14，最高 30 |
| 顏色 | 高度超過 22 的用亮色，其他用暗色 |
| 速度 | 2.4 秒一圈 |
| 底部 | 沒有，外圈是一整圈 |
| 要給的資料 | 顏色 |

共同的規則見 [UI library](../README.md#外圈)，進場和退場見 [container-overlay](../container-overlay/README.md)。

## 使用者

這張表由 `build.py` 產生。改了這個元件，表裡的畫面都會一起改變。

<!-- used-by ring-waiting -->

| 使用者 | 畫面 |
| --- | --- |
| [連線中](../../system/connecting/README.md) | [開機連線中](../../system/connecting/full-screen.svg) |

<!-- end -->

[回到 UI library](../README.md)
