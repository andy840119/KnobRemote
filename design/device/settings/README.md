# 設定與小工具

在 Home 或 panel 往下滑拉出的下拉欄，像手機的狀態欄。規則見 [settings.md](../../../spec/device/settings.md)。

<table>
<tr>
<td align="center" width="186"><img src="list.svg" width="160" alt="設定與小工具，亮度"><br>設定與小工具，亮度</td>
<td align="center" width="186"><img src="list-sound.svg" width="160" alt="設定與小工具，聲音"><br>設定與小工具，聲音</td>
<td align="center" width="186"><img src="list-countdown.svg" width="160" alt="設定與小工具，倒數"><br>設定與小工具，倒數</td>
</tr>
<tr>
<td align="center" width="186"><img src="list-battery.svg" width="160" alt="設定與小工具，有電池"><br>設定與小工具，有電池</td>
<td align="center" width="186"><img src="brightness.svg" width="160" alt="螢幕亮度"><br>螢幕亮度</td>
</tr>
</table>

- **佔螢幕的 3/4：** 下面留著變暗的原畫面，看得出是下拉欄。點那裡或上滑會關閉。
- **上方是時間：** 色塊跟著目前的項目換色，最上緣的刻度表示第幾個項目。
- **有電池的裝置：** 時間旁邊加上[電量](../ui-library/indicator/battery/README.md)，20% 以下變紅，充電中和滿電時變綠。
- **一次一個項目：** 中間只有大圖示和目前的數值，不顯示名稱。左右是前後的項目。
- **沒有喇叭的裝置：** 不顯示「聲音」。

## 打開

<img src="open-frames.svg" width="660" alt="下拉欄打開的四個瞬間：0、50、100、200 ms">

## 切換項目

轉旋鈕、左右滑，或點左右的圖示。

<img src="frames.svg" width="827" alt="切換項目的五個瞬間：0、60、150、300、400 ms">

## 調整亮度

點中間進入。亮度使用和 [Slider](../control/slider/README.md) 相同的全螢幕 UI。聲音不用進入，點一下直接開關。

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
