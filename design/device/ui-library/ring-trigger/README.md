# 外圈：觸發

程式裡的名稱：`ring-trigger`。表示一個動作可以觸發，或已經送出。

<img src="states.svg" width="494" alt="觸發的各種狀態">

## 狀態

- **等待：** 一圈細的暗色，表示轉一格就會觸發。
- **擴散中：** 實線光圈從中心往外擴散。保持暗色，名稱才看得清楚。
- **到邊緣：** 光圈變亮，然後畫面關閉。

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 等待的圈 | 外半徑 178，寬 16，一整圈 |
| 光圈 | 寬 32，外半徑從 32 到 178 |
| 時間 | 約 0.6 秒，見 [animation.md](../../../../spec/device/animation.md#button-觸發) |
| 底部 | 沒有，外圈是一整圈 |
| 要給的資料 | 擴散到哪裡、顏色 |

共同的規則見 [UI library](../README.md#外圈)，進場和退場見 [container-overlay](../container-overlay/README.md)。

## 使用者

這張表由 `build.py` 產生。改了這個元件，表裡的畫面都會一起改變。

<!-- used-by ring-trigger -->

| 使用者 | 畫面 |
| --- | --- |
| [Switch](../../control/switch/README.md) | [Switch，關閉](../../control/switch/off.svg) |
| [Button](../../control/button/README.md) | [Button，按住時](../../control/button/hold.svg)、[Button，觸發時](../../control/button/trigger.svg) |

<!-- end -->

[回到 UI library](../README.md)
