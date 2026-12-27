# 中間：選項

程式裡的名稱：`middle-options`。目前的項目在正中央，前後的項目在上下，以斜線分界。每個項目有自己的顏色。

<img src="states.svg" width="660" alt="選項的各種狀態">

第一個的上面和最後一個的下面是背景色，表示已經到底。

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 斜線 | 在 X = 180 處的 Y 是 82 和 278，和水平線差 12° |
| 目前的項目 | 40，Y 180。設定與小工具另外顯示圖示和數值 |
| 前後的項目 | 24，灰色，Y 106 和 254 |
| 底色 | 目前的混入 30%，前後的混入 8% |
| 移動 | 底色 200 ms，名稱 300 ms，見 [animation.md](../../../../../spec/device/animation.md#切換選項) |
| 要給的資料 | 每個項目的名稱和顏色、目前第幾個 |

## 使用者

這張表由 `build.py` 產生。改了這個元件，表裡的畫面都會一起改變。

<!-- used-by middle-options -->

| 使用者 | 畫面 |
| --- | --- |
| [Select、Text-select](../../../control/select/README.md) | [Select 和 Text-select，勾選 Immediately-Apply](../../../control/select/full-screen.svg)、[Select，第一個選項](../../../control/select/first.svg)、[Select，最後一個選項](../../../control/select/last.svg)、[Select，選項超過 10 個](../../../control/select/many.svg)、[Select 和 Text-select，不勾選 Immediately-Apply](../../../control/select/apply.svg) |
| [設定與小工具](../../../settings/README.md) | [設定與小工具，亮度](../../../settings/list.svg)、[設定與小工具，聲音](../../../settings/list-sound.svg)、[設定與小工具，倒數](../../../settings/list-countdown.svg) |

<!-- end -->

[回到中間](../README.md)
