# 下方：開始、暫停

程式裡的名稱：`bottom-play`。倒數計時。可以開始時整塊填滿顏色，進行中則是灰底的暫停。

<img src="states.svg" width="327" alt="開始、暫停的各種狀態">

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 位置 | 外半徑 178，寬 64，角度 180°，寬度 60°，貼齊螢幕底部 |
| 點了之後 | 開始或暫停 |
| 要給的資料 | 是不是正在進行、顏色 |

## 使用者

這張表由 `build.py` 產生。改了這個元件，表裡的畫面都會一起改變。

<!-- used-by bottom-play -->

| 使用者 | 畫面 |
| --- | --- |
| [倒數計時](../../apps/countdown/README.md) | [倒數計時，設定時間](../../apps/countdown/set.svg)、[倒數計時，倒數中](../../apps/countdown/running.svg)、[倒數計時，暫停](../../apps/countdown/paused.svg) |

<!-- end -->

[回到 UI library](../README.md)
