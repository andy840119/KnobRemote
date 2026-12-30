# 設定與小工具

在 Home 或 panel 往下滑拉出的下拉欄，像手機的狀態欄。規則見 [settings.md](../../../spec/device/settings.md)。

<table>
<tr>
<td align="center" width="186"><img src="list.svg" width="160" alt="亮度"><br>亮度</td>
<td align="center" width="186"><img src="list-countdown.svg" width="160" alt="倒數計時"><br>倒數計時</td>
<td align="center" width="186"><img src="list-settings.svg" width="160" alt="設定"><br>設定</td>
<td align="center" width="186"><img src="list-battery.svg" width="160" alt="有電池"><br>有電池</td>
</tr>
</table>

- **佔螢幕的 3/4：** 下面留著變暗的原畫面，看得出是下拉欄。點那裡或上滑會關閉。
- **上方是時間：** 色塊跟著目前的項目換色，最上緣的刻度表示第幾個項目。
- **有電池的裝置：** 時間旁邊加上[電量](../ui-library/indicator/battery/README.md)，20% 以下變紅，充電中和滿電時變綠。
- **一次一個項目：** 中間只有大圖示和目前的數值，不顯示名稱。左右是前後的項目。
- **可以改的內容：** 圖是還沒有改過的裝置。有哪些項目和順序在後台的[下拉欄頁](../../../spec/web/shade.md)決定。

## 打開

<img src="open-frames.svg" width="660" alt="下拉欄打開的四個瞬間：0、50、100、200 ms">

## 切換項目

轉旋鈕、左右滑，或點左右的圖示。

<img src="frames.svg" width="827" alt="切換項目的五個瞬間：0、60、150、300、400 ms">

## 設定清單

點「設定」後進入，樣子和 [Select](../control/select/README.md) 相同，每個設定有自己的顏色。轉旋鈕選擇，點中間進入；震動則直接開關。

<table>
<tr>
<td align="center" width="186"><img src="menu.svg" width="160" alt="亮度"><br>亮度</td>
<td align="center" width="186"><img src="menu-volume.svg" width="160" alt="音量"><br>音量</td>
</tr>
</table>

## 調整一個設定

從設定清單進入，或直接放在下拉欄。沒有喇叭的裝置沒有「音量」。

<table>
<tr>
<td align="center" width="186"><img src="brightness.svg" width="160" alt="亮度"><br>亮度</td>
<td align="center" width="186"><img src="volume.svg" width="160" alt="音量"><br>音量</td>
<td align="center" width="186"><img src="screen-off.svg" width="160" alt="關閉螢幕"><br>關閉螢幕</td>
<td align="center" width="186"><img src="address.svg" width="160" alt="後台網址"><br>後台網址</td>
</tr>
</table>

- **亮度、音量：** 和 [Slider](../control/slider/README.md) 相同的全螢幕 UI。
- **關閉螢幕：** 和 [Select](../control/select/README.md) 相同的全螢幕 UI。
- **後台網址：** IP 比較大，因為有些手機找不到「.local」的名稱。

## 小工具

小工具也從下拉欄進入，畫面在 [apps/](../apps/README.md)。

## 使用的共用元件

<!-- patterns-of settings/ -->

| 分類 | 共用元件 |
| --- | --- |
| 容器 | [全螢幕 UI](../ui-library/container/overlay/README.md) `container-overlay`、[下拉欄](../ui-library/container/shade/README.md) `container-shade` |
| 外圈 | [量](../ui-library/ring/level/README.md) `ring-level`、[Page](../ui-library/ring/page/README.md) `ring-page` |
| 外圈下方 | [按鈕](../ui-library/ring-bottom/button/README.md) `ring-bottom-button` |
| 中間 | [數值](../ui-library/middle/value/README.md) `middle-value`、[選項](../ui-library/middle/options/README.md) `middle-options` |
| 狀態圖示 | [電量](../ui-library/indicator/battery/README.md) `indicator-battery` |

<!-- end -->

[回到裝置畫面設計](../README.md)
