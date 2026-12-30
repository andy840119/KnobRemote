# 中間：選項

程式裡的名稱：`middle-options`。目前的項目在正中央，前後的項目在兩邊，以斜線分界。每個項目有自己的顏色。

- **上下排列：** 用在 Select，顯示名稱。
- **左右排列：** 用在[下拉欄](../../container/shade/README.md)，顯示圖示，目前的項目另外顯示數值。

<img src="states.svg" width="660" alt="選項的各種狀態">

第一個之前和最後一個之後是背景色，表示已經到底。

## 尺寸和參數

| 項目 | 上下排列 | 左右排列 |
| --- | --- | --- |
| 斜線 | 在 X = 180 處的 Y 是 79 和 281，和水平線差 12° | 在 Y = 180 處的 X 是 88 和 272，和垂直線差 18° |
| 目前的項目 | 名稱 40，Y 180 | 圖示 76，Y 148；數值 40，Y 220 |
| 前後的項目 | 名稱 24，灰色，Y 106 和 254 | 圖示 44，灰色，X 44 和 316 |
| 底色 | 目前的混入 30%，前後的混入 8% | 相同 |
| 移動 | 底色 600 ms，名稱 300 ms，見 [animation.md](../../../../../spec/device/animation.md#切換選項) | 底色 400 ms，圖示和數值 300 ms，左右移動，見 [animation.md](../../../../../spec/device/animation.md#下拉欄) |
| 要給的資料 | 每個項目的名稱和顏色、目前第幾個 | 每個項目的圖示、數值和顏色、目前第幾個 |

## 使用者

這張表由 `build.py` 產生。改了這個元件，表裡的畫面都會一起改變。

<!-- used-by middle-options -->

| 使用者 | 畫面 |
| --- | --- |
| [Select、Text-select](../../../control/select/README.md) | [Select 和 Text-select，勾選 Immediately-Apply](../../../control/select/full-screen.svg)、[Select，第一個選項](../../../control/select/first.svg)、[Select，最後一個選項](../../../control/select/last.svg)、[Select，選項超過 10 個](../../../control/select/many.svg)、[Select 和 Text-select，不勾選 Immediately-Apply](../../../control/select/apply.svg) |
| [設定與小工具](../../../settings/README.md) | [設定與小工具，亮度](../../../settings/list.svg)、[設定與小工具，倒數計時](../../../settings/list-countdown.svg)、[設定與小工具，設定](../../../settings/list-settings.svg)、[設定與小工具，有電池](../../../settings/list-battery.svg)、[設定清單，亮度](../../../settings/menu.svg)、[設定清單，音量](../../../settings/menu-volume.svg)、[關閉螢幕](../../../settings/screen-off.svg) |

<!-- end -->

[回到中間](../README.md)
