# 外圈：進度

程式裡的名稱：`ring-progress`。表示自己在走的進度。沒有指針，因為旋鈕不能改變它。

<img src="states.svg" width="327" alt="進度的各種狀態">

## 狀態

- **進行中：** 亮色隨時間變短。
- **暫停：** 停在原地，顏色換成黃色。

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 外圈 | 外半徑 178，寬 32，從 211° 到 149°，共 298° |
| 指針 | 沒有 |
| 要給的資料 | 剩下的比例、顏色 |

共同的規則見 [UI library](../README.md#外圈)，進場和退場見 [container-overlay](../container-overlay/README.md)。

## 使用者

這張表由 `build.py` 產生。改了這個元件，表裡的畫面都會一起改變。

<!-- used-by ring-progress -->

| 使用者 | 畫面 |
| --- | --- |
| [倒數計時](../../apps/countdown/README.md) | [倒數計時，倒數中](../../apps/countdown/running.svg)、[倒數計時，暫停](../../apps/countdown/paused.svg) |

<!-- end -->

[回到 UI library](../README.md)
