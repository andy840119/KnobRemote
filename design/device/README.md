# 裝置畫面設計

每個畫面一張 SVG，畫在 360 × 360 的[設計畫布](../../spec/device/canvas.md)上。畫面內容和操作以 [spec/device/](../../spec/device/README.md) 為準。
圖中的家電、名稱和數值都是範例。文字已經轉成外框，在任何電腦上看起來都一樣。

## 風格

硬朗、耐看，像傳統的戶外手錶。所有畫面都照這些規則：

- 用色塊分區。色塊直接切到螢幕邊緣或外圈，彼此只留一條細縫。
- 弧條和指針都是直角，不用圓頭、圓形把手和膠囊形按鈕。
- 開啟的 control 整塊填滿鮮明的顏色，沒開的用同色相的暗色。
- 動畫短而直接，只用來說明發生了什麼事，見 [animation.md](../../spec/device/animation.md)。

黑底、大數字和外圈弧形參考 [elecrow-crowpanel-esphome-thermostat](https://github.com/Jastreb07/elecrow-crowpanel-esphome-thermostat)。

## 畫面

每個資料夾的 README 說明那個畫面的設計，圖也放在同一個資料夾。

<table>
<tr>
<td align="center" width="25%"><a href="home/README.md"><img src="home/light.svg" width="180" alt="Home"></a><br><a href="home/README.md">Home</a></td>
<td align="center" width="25%"><a href="panel/README.md"><img src="panel/lights.svg" width="180" alt="Panel"></a><br><a href="panel/README.md">Panel</a></td>
<td align="center" width="25%"><a href="settings/README.md"><img src="settings/list.svg" width="180" alt="設定與小工具"></a><br><a href="settings/README.md">設定與小工具</a></td>
<td align="center" width="25%"><a href="system/README.md"><img src="system/offline-home.svg" width="180" alt="斷線與啟動"></a><br><a href="system/README.md">斷線與啟動</a></td>
</tr>
</table>

## Control

每份文件都有放在 panel 不同位置的樣式、操作方式和全螢幕 UI 的過程。有 Immediately-Apply 的元件，也會比較勾選和不勾選的差別。

可操作：

<table>
<tr>
<td align="center" width="25%"><a href="control/slider/README.md"><img src="control/slider/full-screen.svg" width="180" alt="Slider"></a><br><a href="control/slider/README.md">Slider</a></td>
<td align="center" width="25%"><a href="control/select/README.md"><img src="control/select/full-screen.svg" width="180" alt="Select、Text-select"></a><br><a href="control/select/README.md">Select、Text-select</a></td>
<td align="center" width="25%"><a href="control/color/README.md"><img src="control/color/full-screen.svg" width="180" alt="Color"></a><br><a href="control/color/README.md">Color</a></td>
<td align="center" width="25%"><a href="control/date-time/README.md"><img src="control/date-time/date.svg" width="180" alt="Date、Time、Datetime"></a><br><a href="control/date-time/README.md">Date、Time、Datetime</a></td>
</tr>
<tr>
<td align="center" width="25%"><a href="control/switch/README.md"><img src="control/switch/on.svg" width="180" alt="Switch"></a><br><a href="control/switch/README.md">Switch</a></td>
<td align="center" width="25%"><a href="control/button/README.md"><img src="control/button/trigger.svg" width="180" alt="Button"></a><br><a href="control/button/README.md">Button</a></td>
<td align="center" width="25%"><a href="control/plus-minus/README.md"><img src="control/plus-minus/full-screen.svg" width="180" alt="Plus / Minus Slider"></a><br><a href="control/plus-minus/README.md">Plus / Minus Slider</a></td>
</tr>
</table>

唯讀：

<table>
<tr>
<td align="center" width="25%"><a href="control/sensor/README.md"><img src="control/sensor/full-screen.svg" width="180" alt="Sensor"></a><br><a href="control/sensor/README.md">Sensor</a></td>
<td align="center" width="25%"><a href="control/binary-sensor/README.md"><img src="control/binary-sensor/full-screen.svg" width="180" alt="Binary Sensor"></a><br><a href="control/binary-sensor/README.md">Binary Sensor</a></td>
<td align="center" width="25%"><a href="control/event/README.md"><img src="control/event/full-screen.svg" width="180" alt="Event"></a><br><a href="control/event/README.md">Event</a></td>
<td align="center" width="25%"><a href="control/device-tracker/README.md"><img src="control/device-tracker/full-screen.svg" width="180" alt="Device tracker"></a><br><a href="control/device-tracker/README.md">Device tracker</a></td>
</tr>
<tr>
<td align="center" width="25%"><a href="control/weather/README.md"><img src="control/weather/full-screen.svg" width="180" alt="Weather"></a><br><a href="control/weather/README.md">Weather</a></td>
</tr>
</table>

## 全螢幕 UI

全螢幕 UI 由外圈、中間、下方組成：

<img src="overlay/parts.svg" width="100%" alt="外圈、中間、下方，以及組合後的樣子">

- **共用樣式：** 外圈和下方只從 [overlay/](overlay/README.md) 的樣式挑選。改一個樣式，用到它的畫面都會一起改變。
- **元件：** 整套 UI 怎麼切成可以共用的元件，見 [components.md](components.md)。
- **OK 和返回：** 位置和形狀跟 panel 的 back button 相同，在每個畫面都一樣。
- **打勾：** 不勾選 Immediately-Apply 時，數值改變後出現在右下角，點中間任何地方都會套用。內容的大小和位置不變。
- **中間的底色：** 亮度、色溫和顏色會反映在底色上，其他用固定的暗色。
- **唯讀元件：** 不用外圈，是蓋在 panel 上的圓形卡片。點卡片外面變暗的部分會關閉。

## 淺色

淺色先畫有代表性的 14 張，其餘用相同的規則換色。

<table>
<tr>
<td align="center" width="33%"><img src="light-theme/home-light.svg" width="240" alt="燈光"><br>燈光</td>
<td align="center" width="33%"><img src="light-theme/panel-lights.svg" width="240" alt="Lights panel，燈光開啟"><br>Lights panel，燈光開啟</td>
<td align="center" width="33%"><img src="light-theme/panel-climate.svg" width="240" alt="Climate panel"><br>Climate panel</td>
</tr>
<tr>
<td align="center" width="33%"><img src="light-theme/control-slider-full-screen.svg" width="240" alt="Slider"><br>Slider</td>
<td align="center" width="33%"><img src="light-theme/control-slider-apply.svg" width="240" alt="Slider，不勾選（要按套用）"><br>Slider，不勾選（要按套用）</td>
<td align="center" width="33%"><img src="light-theme/control-plus-minus-increase.svg" width="240" alt="Plus / Minus Slider，往右轉一格"><br>Plus / Minus Slider，往右轉一格</td>
</tr>
<tr>
<td align="center" width="33%"><img src="light-theme/control-switch-on.svg" width="240" alt="Switch，開啟"><br>Switch，開啟</td>
<td align="center" width="33%"><img src="light-theme/control-button-trigger.svg" width="240" alt="Button，觸發時"><br>Button，觸發時</td>
<td align="center" width="33%"><img src="light-theme/control-select-full-screen.svg" width="240" alt="Select 和 Text-select"><br>Select 和 Text-select</td>
</tr>
<tr>
<td align="center" width="33%"><img src="light-theme/settings-list.svg" width="240" alt="設定與小工具，亮度"><br>設定與小工具，亮度</td>
<td align="center" width="33%"><img src="light-theme/control-date-time-date.svg" width="240" alt="Date，選到月"><br>Date，選到月</td>
<td align="center" width="33%"><img src="light-theme/control-color-apply.svg" width="240" alt="Color，不勾選（要按套用）"><br>Color，不勾選（要按套用）</td>
</tr>
<tr>
<td align="center" width="33%"><img src="light-theme/control-weather-full-screen.svg" width="240" alt="Weather"><br>Weather</td>
<td align="center" width="33%"><img src="light-theme/system-connecting.svg" width="240" alt="開機連線中"><br>開機連線中</td>
</tr>
</table>

## 尺寸

單位是設計畫布的 px，UI 大小為「中」。角度從正上方開始，順時針增加。

| 項目 | 數值 |
| --- | --- |
| Panel 外圈 | 外半徑 178，寬 64 |
| Panel 的 Slider 交界亮線 | 外半徑 178，寬 16，2° |
| 區塊之間的間隔 | 2° |
| Back button | 角度 180°，寬度 60° |
| Lights、Climate 的外圈 control | 角度 0°、100°、260°，寬度各 100° |
| 中心 control | 半徑 106 |
| 目前的 control 的外框 | 寬 5 |
| 全螢幕 UI 的外圈 | 外半徑 178，寬 32，從 211° 到 149°，共 298° |
| 日期、時間的箭頭 | 寬 30，高 15，在選到的數字上下 |
| 裝置狀態的色塊 | 半徑 106，和 panel 的中心相同 |
| 外圈的指針 | 外半徑 178，寬 46，8°，比外圈多往內伸出 14，四周留一圈背景色 |
| OK、返回 | 貼齊螢幕底部，位置和形狀與 back button 相同：外半徑 178，寬 64，角度 180°，寬度 60° |
| 全螢幕 UI 的中間 | 半徑 140 |
| 唯讀元件的卡片 | 半徑 138 |
| Color 的色塊 | 半徑 106，和 panel 的中心相同 |
| 套用的打勾 | 大小 60，中心 (266, 246)，所有畫面都相同 |
| Select 的斜線 | 在 X = 180 處的 Y 是 82 和 278（中間高度的 15% 和 85%），和水平線差 12° |
| Select 的名稱 | 目前的在 Y 180，前後的在 Y 106 和 254 |
| Plus / Minus 的符號 | 56，中心 (74, 180) 和 (286, 180) |

## 文字

| 大小 | 用途 | 字型 |
| --- | --- | --- |
| 24 | 名稱、OK 和返回、區塊的數值 | Noto Sans TC、Barlow |
| 40 | 狀態、選項、設定的數值、大數字的單位 | Noto Sans TC、Barlow |
| 32、44、48、68 | 日期和時間的數字 | Barlow |
| 56 | 唯讀元件的狀態文字 | Noto Sans TC、Barlow |
| 64 | Panel 中心的數值 | Barlow |
| 96 | 主要數值，唯讀元件的數值太長時改用 64 | Barlow |

中文只用 24、40 和 56 三種大小，因為每多一種就要多放一份中文字型。空間不夠時，56 可以改回 40。最小的文字是 24 px，在 1.8 吋螢幕上約 3 mm 高。
兩種字型都用 SemiBold（600），採 OFL 授權。圖示是 [Material Design Icons](https://pictogrammers.com/library/mdi/)，ESPHome 可以直接使用。

## 顏色

| 用途 | 深色 | 淺色 |
| --- | --- | --- |
| 背景 | `#000000` | `#f4f5f7` |
| 無色的區塊、back button、卡片 | `#24282d` | `#d9dde3` |
| OK、返回 | `#3a4047` | `#bcc3cc` |
| 主要文字、指針 | `#ffffff` | `#101317` |
| 次要文字 | `#b4bac2` | `#48505a` |

使用者只選色相，其餘由裝置用 HSL 算出：

| 用途 | 深色 | 淺色 |
| --- | --- | --- |
| 圖示和線條 | S 95%，L 從 55% 往上加，直到和背景的對比達到 7:1 | S 95%，L 從 55% 往下減，直到和背景的對比達到 3:1 |
| 開啟的區塊（上面的文字用黑色） | 同上 | S 95%，L 從 55% 往上加，直到和黑色的對比達到 7:1 |
| Panel 的 Slider 填滿的部分 | S 80%，L 從 40% 往下減，直到和白字的對比達到 5:1 | S 80%，L 從 60% 往上加，直到和黑字的對比達到 5:1 |
| 沒有開啟的區塊、info card 的背景 | S 55%，L 15% | S 55%，L 84% |
| 外圈的底色 | S 45%，L 27% | S 45%，L 72% |

這樣藍色和紫色會自動變亮，不會在黑底上看不清楚。

全螢幕 UI 中間的底色，是把「開啟的區塊」的顏色混進背景色：

| 畫面 | 混入的比例 |
| --- | --- |
| 亮度 | 從 8%（最暗）到 40%（最亮） |
| 色溫 | 目前冷暖色的 40% |
| Select 和設定，目前的項目 | 30% |
| Select 和設定，前後的項目 | 8% |
| Color，色塊的周圍 | 目前顏色的 8% |
| 其他 | 8% |

40% 時白字和黃色底的對比約 8:1。這些比例要在實機上看過才能定案。

Select 的選項依順序使用這些色相，超過時從頭開始：200、165、95、15、280、45、330、240。「關閉」不算在內，用灰色。

| 範例 | 色相 | 深色的圖示和線條 | 沒有開啟的區塊 | 外圈的底色 |
| --- | --- | --- | --- | --- |
| 燈光 | 45 | `#f9c31f` | `#3b3111` | `#645426` |
| 冷氣 | 200 | `#1fb1f9` | `#112d3b` | `#264f64` |
| 情境 | 280 | `#cc6cfb` | `#2d113b` | `#4f2664` |
| 日期、時間 | 150 | `#1ff98c` | `#113b26` | `#266445` |
| 感測器 | 175 | `#1ff9e7` | `#113b38` | `#26645f` |
| Home、設定 | 210 | `#3698fa` | `#11263b` | `#264564` |
| 斷線、時間到 | 0 | `#fb6262` | `#3b1111` | `#642626` |

## 重新產生

SVG 由 [`source/build.py`](source/build.py) 產生，要改尺寸、顏色或文字時改這個檔案，使用方式寫在檔案開頭。直接修改 SVG，下次產生時會被蓋掉。
