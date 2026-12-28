# 中間：狀態

程式裡的名稱：`middle-status`。圓形色塊、圖示和一句話，說明裝置現在的情況。紅色需要注意，藍色正在進行或等待設定。

<img src="states.svg" width="327" alt="狀態的各種狀態">

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 色塊 | 半徑 112，和 panel 的中心相同，四周是 2 px 的分隔線 |
| 圖示 | 72，Y 146，黑色 |
| 文字 | 40，Y 216，黑色，只放一句短的 |
| 要給的資料 | 圖示、文字、顏色 |

## 使用者

這張表由 `build.py` 產生。改了這個元件，表裡的畫面都會一起改變。

<!-- used-by middle-status -->

| 使用者 | 畫面 |
| --- | --- |
| [倒數計時](../../../apps/countdown/README.md) | [倒數計時，時間到](../../../apps/countdown/alert.svg) |
| [已斷線](../../../system/offline/README.md) | [Home，已斷線](../../../system/offline/home.svg)、[Panel，已斷線](../../../system/offline/panel.svg) |
| [連線中](../../../system/connecting/README.md) | [開機連線中](../../../system/connecting/full-screen.svg) |
| [尚未設定](../../../system/not-configured/README.md) | [還沒有任何 page](../../../system/not-configured/full-screen.svg) |

<!-- end -->

[回到中間](../README.md)
