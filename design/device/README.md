# 裝置畫面設計

每個畫面一張 SVG，畫在 360 × 360 的[設計畫布](../../spec/device/canvas.md)上。畫面內容和操作以 [spec/device/](../../spec/device/README.md) 為準。
圖中的家電、名稱和數值都是範例。文字已經轉成外框，在任何電腦上看起來都一樣。

## 風格

硬朗、耐看，像傳統的戶外手錶。所有畫面都照這些規則：

- 用色塊分區。色塊直接切到螢幕邊緣或外圈，彼此只隔一條 2 px 的細線。
- 弧條和指針都是直角，不用圓頭、圓形把手和膠囊形按鈕。
- 開啟的 control 整塊填滿鮮明的顏色，沒開的用同色相的暗色。
- 動畫短而直接，只用來說明發生了什麼事，見 [animation.md](../../spec/device/animation.md)。

黑底、大數字和外圈弧形參考 [elecrow-crowpanel-esphome-thermostat](https://github.com/Jastreb07/elecrow-crowpanel-esphome-thermostat)。

## 畫面

每個資料夾的 README 說明那個畫面的設計，圖也放在同一個資料夾。

<table>
<tr>
<td align="center" width="186"><a href="home/README.md"><img src="home/light.svg" width="160" alt="Home"></a><br><a href="home/README.md">Home</a></td>
<td align="center" width="186"><a href="panel/README.md"><img src="panel/lights.svg" width="160" alt="Panel"></a><br><a href="panel/README.md">Panel</a></td>
<td align="center" width="186"><a href="settings/README.md"><img src="settings/list.svg" width="160" alt="設定"></a><br><a href="settings/README.md">設定</a></td>
<td align="center" width="186"><a href="apps/README.md"><img src="apps/countdown/running.svg" width="160" alt="小工具"></a><br><a href="apps/README.md">小工具</a></td>
</tr>
<tr>
<td align="center" width="186"><a href="system/README.md"><img src="system/offline/home.svg" width="160" alt="裝置狀態"></a><br><a href="system/README.md">裝置狀態</a></td>
<td align="center" width="186"><a href="hardware-test/README.md"><img src="hardware-test/knob.svg" width="160" alt="硬體測試"></a><br><a href="hardware-test/README.md">硬體測試</a></td>
</tr>
</table>

## Control

每份文件都有放在 panel 不同位置的樣式、操作方式和全螢幕 UI 的過程。有 Immediately-Apply 的元件，也會比較勾選和不勾選的差別。

可操作：

<table>
<tr>
<td align="center" width="186"><a href="control/slider/README.md"><img src="control/slider/full-screen.svg" width="160" alt="Slider"></a><br><a href="control/slider/README.md">Slider</a></td>
<td align="center" width="186"><a href="control/select/README.md"><img src="control/select/full-screen.svg" width="160" alt="Select、Text-select"></a><br><a href="control/select/README.md">Select、Text-select</a></td>
<td align="center" width="186"><a href="control/color/README.md"><img src="control/color/full-screen.svg" width="160" alt="Color"></a><br><a href="control/color/README.md">Color</a></td>
<td align="center" width="186"><a href="control/date-time/README.md"><img src="control/date-time/date.svg" width="160" alt="Date、Time、Datetime"></a><br><a href="control/date-time/README.md">Date、Time、Datetime</a></td>
</tr>
<tr>
<td align="center" width="186"><a href="control/switch/README.md"><img src="control/switch/on.svg" width="160" alt="Switch"></a><br><a href="control/switch/README.md">Switch</a></td>
<td align="center" width="186"><a href="control/button/README.md"><img src="control/button/trigger.svg" width="160" alt="Button"></a><br><a href="control/button/README.md">Button</a></td>
<td align="center" width="186"><a href="control/plus-minus/README.md"><img src="control/plus-minus/full-screen.svg" width="160" alt="Plus / Minus Slider"></a><br><a href="control/plus-minus/README.md">Plus / Minus Slider</a></td>
</tr>
</table>

唯讀：

<table>
<tr>
<td align="center" width="186"><a href="control/sensor/README.md"><img src="control/sensor/full-screen.svg" width="160" alt="Sensor"></a><br><a href="control/sensor/README.md">Sensor</a></td>
<td align="center" width="186"><a href="control/binary-sensor/README.md"><img src="control/binary-sensor/full-screen.svg" width="160" alt="Binary Sensor"></a><br><a href="control/binary-sensor/README.md">Binary Sensor</a></td>
<td align="center" width="186"><a href="control/event/README.md"><img src="control/event/full-screen.svg" width="160" alt="Event"></a><br><a href="control/event/README.md">Event</a></td>
<td align="center" width="186"><a href="control/device-tracker/README.md"><img src="control/device-tracker/full-screen.svg" width="160" alt="Device tracker"></a><br><a href="control/device-tracker/README.md">Device tracker</a></td>
</tr>
<tr>
<td align="center" width="186"><a href="control/weather/README.md"><img src="control/weather/full-screen.svg" width="160" alt="Weather"></a><br><a href="control/weather/README.md">Weather</a></td>
</tr>
</table>

## 共用的部分

| 資料夾 | 內容 |
| --- | --- |
| [ui-library/](ui-library/README.md) | 共用的 UI 元件，以及每個畫面怎麼組合 |
| [constants/](constants/README.md) | 尺寸、文字大小和顏色 |
| [light-theme/](light-theme/README.md) | 淺色的畫面 |

全螢幕 UI 由外圈、中間和按鈕組成：

<img src="ui-library/parts.svg" width="660" alt="外圈、中間、按鈕，以及組合後的樣子">

- **OK 和返回：** 位置和形狀跟 panel 的 back button 相同，在每個畫面都一樣。
- **打勾：** 不勾選 Immediately-Apply 時，數值改變後出現在右下角，點中間任何地方都會套用。內容的大小和位置不變。
- **中間的底色：** 黑色，不隨數值改變。Select 的選項和開啟的 Switch 例外。
- **唯讀元件：** 不用外圈，是蓋在 panel 上的圓形卡片。點卡片外面變暗的部分會關閉。

## 修改和預覽

SVG 由 [source/build.py](source/build.py) 產生。直接修改 SVG，下次產生時會被蓋掉。

要改 style 時，先用 `source/preview.py` 叫出一種情境的圖，例如一個 control、一個 UI 元件或幾種組合，修改後再比較前後的差別。流程和所有情境見 [source/](source/README.md)。
