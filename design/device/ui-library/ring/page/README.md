# 外圈：Page

程式裡的名稱：`ring-page`。一排刻度，表示總共幾個、現在是第幾個。Page、panel、天氣的天數和 Select 的選項都用它。

<img src="states.svg" width="827" alt="ring-page 的各種位置和狀態">

## 可以設定的項目

- **位置：** 上、下、左、右。上下由左往右排，左右由上往下排。
- **色調：** 每一條可以有自己的顏色。沒有給顏色時，目前的是白色，其他是灰色。
- **大小：** 四種，見下面的尺寸。
- **放在哪裡：** 螢幕邊緣，或卡片的邊緣。也可以疊在[按鈕](../../ring-bottom/button/README.md)的下緣，兩個元件各自獨立。

## 狀態

- **查看：** 目前的那一條比較長、比較亮。
- **轉動：** 前一條縮短、下一條變長。在 Select 裡和中間的底色同時改變。
- **到底：** 目前的那一條變紅一下，不會繞回另一端。
- **超過 10 個：** 最多顯示 10 條。目前的到倒數第三條時，整排跟著移動；沒有位置的直接滑到螢幕外，新的從另一端滑進來。

這個元件只負責顯示，不能點。

## 尺寸和參數

| 大小 | 間隔 | 一般的刻度 | 目前的刻度 | 用在 |
| --- | --- | --- | --- | --- |
| 大 | 11° | 長 20，4.4° | 長 40，8° | Select，在右側 |
| 中 | 9° | 長 18，3.2° | 長 32，6° | 下拉欄，在上方 |
| 小 | 9° | 長 10，3.2° | 長 16，6° | Home，在下方；panel，在 back button 下緣 |
| 卡片 | 10° | 長 8，3.2° | 長 16，6° | 天氣，在卡片下緣，外半徑 132 |

| 項目 | 數值 |
| --- | --- |
| 有色調時，其他刻度的顏色 | 自己顏色的 60% |
| 移動的時間 | 200 ms，見 [animation.md](../../../../../spec/device/animation.md#切換選項) |
| 要給的資料 | 總共幾個或每一個的顏色、目前第幾個、位置、大小 |

## 使用者

這張表由 `build.py` 產生。改了這個元件，表裡的畫面都會一起改變。

<!-- used-by ring-page -->

| 使用者 | 畫面 |
| --- | --- |
| [Select、Text-select](../../../control/select/README.md) | [Select 和 Text-select，勾選 Immediately-Apply](../../../control/select/full-screen.svg)、[Select，第一個選項](../../../control/select/first.svg)、[Select，最後一個選項](../../../control/select/last.svg)、[Select，選項超過 10 個](../../../control/select/many.svg)、[Select 和 Text-select，不勾選 Immediately-Apply](../../../control/select/apply.svg) |
| [Weather](../../../control/weather/README.md) | [Weather](../../../control/weather/full-screen.svg) |
| [Home](../../../home/README.md) | [燈光](../../../home/light.svg)、[燈光關閉](../../../home/light-off.svg)、[冷氣](../../../home/climate.svg)、[情境](../../../home/button.svg)、[燈光，圖示在左](../../../home/light-icon-left.svg)、[燈光關閉，圖示在左](../../../home/light-off-icon-left.svg)、[冷氣，圖示在左](../../../home/climate-icon-left.svg)、[情境，圖示在左](../../../home/button-icon-left.svg)、[切換 info card，實際速度](../../../home/switch.svg) |
| [Panel](../../../panel/README.md) | [吸頂燈遙控器 panel，共兩個 panel](../../../panel/ceiling-light-remote.svg) |
| [設定與小工具](../../../settings/README.md) | [設定與小工具，亮度](../../../settings/list.svg)、[設定與小工具，倒數計時](../../../settings/list-countdown.svg)、[設定與小工具，設定](../../../settings/list-settings.svg)、[設定與小工具，有電池](../../../settings/list-battery.svg)、[設定清單，亮度](../../../settings/menu.svg)、[設定清單，音量](../../../settings/menu-volume.svg)、[關閉螢幕](../../../settings/screen-off.svg) |
| [倒數計時](../../../apps/countdown/README.md) | [倒數計時，在 Home 上方](../../../apps/countdown/home.svg) |
| [已斷線](../../../system/offline/README.md) | [Home，已斷線](../../../system/offline/home.svg) |

<!-- end -->

[回到外圈](../README.md)
