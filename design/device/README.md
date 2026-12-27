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

## Home

<table>
<tr>
<td align="center" width="25%"><img src="home/light.svg" width="180" alt="燈光"><br>燈光</td>
<td align="center" width="25%"><img src="home/light-off.svg" width="180" alt="燈光關閉"><br>燈光關閉</td>
<td align="center" width="25%"><img src="home/climate.svg" width="180" alt="冷氣"><br>冷氣</td>
<td align="center" width="25%"><img src="home/button.svg" width="180" alt="情境"><br>情境</td>
</tr>
<tr>
<td align="center" width="25%"><img src="home/light-icon-left.svg" width="180" alt="燈光，圖示在左"><br>燈光，圖示在左</td>
<td align="center" width="25%"><img src="home/light-off-icon-left.svg" width="180" alt="燈光關閉，圖示在左"><br>燈光關閉，圖示在左</td>
<td align="center" width="25%"><img src="home/climate-icon-left.svg" width="180" alt="冷氣，圖示在左"><br>冷氣，圖示在左</td>
<td align="center" width="25%"><img src="home/button-icon-left.svg" width="180" alt="情境，圖示在左"><br>情境，圖示在左</td>
</tr>
</table>

Info card 的項目可以在後台調整，這裡畫的是兩種預設的[排法](../../spec/model/info-card.md#排法)：上排圖示在上，下排圖示在左。內容整組放在正中央。

背景是 page 顏色的暗色，不管家電有沒有開啟都一樣，用來分辨現在是哪個 page。

切換時，兩個背景的交界是一條斜線，比中間的內容更早到達（[實際速度](home/switch.svg)）：

<img src="home/switch-frames.svg" width="100%" alt="切換 info card 的五個瞬間：0、30、60、120、300 ms">

底部的刻度是 page 的位置，白色的長刻度是目前的 page。

## Panel

<table>
<tr>
<td align="center" width="33%"><img src="panel/lights.svg" width="240" alt="Lights panel，燈光開啟"><br>Lights panel，燈光開啟</td>
<td align="center" width="33%"><img src="panel/lights-off.svg" width="240" alt="Lights panel，燈光關閉"><br>Lights panel，燈光關閉</td>
<td align="center" width="33%"><img src="panel/lights-knob-ux.svg" width="240" alt="Lights panel，Knob UX，目前的 control 是亮度"><br>Lights panel，Knob UX，目前的 control 是亮度</td>
</tr>
<tr>
<td align="center" width="33%"><img src="panel/lights-knob-ux-center.svg" width="240" alt="Lights panel，Knob UX，目前的 control 是開關"><br>Lights panel，Knob UX，目前的 control 是開關</td>
<td align="center" width="33%"><img src="panel/climate.svg" width="240" alt="Climate panel"><br>Climate panel</td>
<td align="center" width="33%"><img src="panel/ceiling-light-remote.svg" width="240" alt="吸頂燈遙控器 panel，共兩個 panel"><br>吸頂燈遙控器 panel，共兩個 panel</td>
</tr>
</table>

- 沒有開啟的區塊是同色相的暗色，開啟的區塊整塊填滿。
- Slider 的區塊依數值填滿，從逆時針那一端開始。填滿的顏色比「開啟」暗，交界的外緣有一小段亮線。
- Plus / Minus Slider 看起來和 Button 一樣，多一個小的 ± 符號。
- 每個 control 只顯示名稱或狀態其中一個，在後台選擇。中心是一個大圖示加一行字。
- Knob UX 用白色粗框標示目前的 control。
- 有多個 panel 時，back button 下緣的刻度表示目前是第幾個。只有一個時不顯示。

顯示名稱或狀態的差別：

<img src="control/name-or-state.svg" width="100%" alt="同一個 panel：預設、全部顯示狀態、全部顯示名稱">

預設值見 [control.md](../../spec/model/control.md#顯示名稱或狀態)。外圈左右兩側最多放兩個中文字，放不下時只顯示圖示。

## 每種 control 的文件

每份文件都有放在 panel 不同位置的樣式、操作方式和全螢幕 UI 的過程。有 Immediately-Apply 的元件，也會比較勾選和不勾選的差別。

| 可操作 | 唯讀 |
| --- | --- |
| [Slider](control/slider.md) | [Sensor](control/sensor.md) |
| [Select、Text-select](control/select.md) | [Binary Sensor](control/binary-sensor.md) |
| [Color](control/color.md) | [Event](control/event.md) |
| [Switch](control/switch.md) | [Device tracker](control/device-tracker.md) |
| [Button](control/button.md) | [Weather](control/weather.md) |
| [Plus / Minus Slider](control/plus-minus.md) | |
| [Date、Time、Datetime](control/date-time.md) | |

## 全螢幕 UI 的共用樣式

外圈和下方是所有畫面共用的樣式，改一個就會改到所有用到它的畫面。每種樣式的狀態、尺寸，以及被哪些 control 和畫面使用，見 [overlay/](overlay/README.md)。整套 UI 怎麼切成可以共用的元件，見 [components.md](components.md)。

<img src="overlay/ring-ticks.svg" width="100%" alt="其中一種外圈：刻度">

下面是全部的全螢幕 UI。

## 全螢幕 UI：Slider、Plus / Minus Slider、Switch、Button

<table>
<tr>
<td align="center" width="33%"><img src="control/slider.svg" width="240" alt="Slider"><br>Slider</td>
<td align="center" width="33%"><img src="control/slider-apply.svg" width="240" alt="Slider，不勾選（要按套用）"><br>Slider，不勾選（要按套用）</td>
<td align="center" width="33%"><img src="control/slider-temperature.svg" width="240" alt="Slider，目標溫度"><br>Slider，目標溫度</td>
</tr>
<tr>
<td align="center" width="33%"><img src="control/slider-color-temperature.svg" width="240" alt="Slider，色溫"><br>Slider，色溫</td>
<td align="center" width="33%"><img src="control/plus-minus.svg" width="240" alt="Plus / Minus Slider，還沒轉動"><br>Plus / Minus Slider，還沒轉動</td>
<td align="center" width="33%"><img src="control/plus-minus-increase.svg" width="240" alt="Plus / Minus Slider，往右轉一格"><br>Plus / Minus Slider，往右轉一格</td>
</tr>
<tr>
<td align="center" width="33%"><img src="control/switch-on.svg" width="240" alt="Switch，開啟"><br>Switch，開啟</td>
<td align="center" width="33%"><img src="control/switch-off.svg" width="240" alt="Switch，關閉"><br>Switch，關閉</td>
<td align="center" width="33%"><img src="control/button-hold.svg" width="240" alt="Button，按住時"><br>Button，按住時</td>
</tr>
<tr>
<td align="center" width="33%"><img src="control/button-trigger.svg" width="240" alt="Button，觸發時"><br>Button，觸發時</td>
</tr>
</table>

外圈和底部的 OK 或返回連成一整圈。OK 和返回的位置、形狀和 panel 的 back button 相同。

中間的底色跟著亮度改變，所以不用看數字也知道大概多亮。色溫的底色是目前的冷暖色，其他 control 用固定的暗色。

不勾選 Immediately-Apply 時，數值改變後右下角會出現打勾，點中間任何地方都會套用。內容的大小和位置不變，外圈上的細縫是還沒改變前的數值。

## 全螢幕 UI：Select、Color、Date、Time、Datetime

<table>
<tr>
<td align="center" width="33%"><img src="control/slider-low.svg" width="240" alt="Slider，亮度低的時候"><br>Slider，亮度低的時候</td>
<td align="center" width="33%"><img src="control/select.svg" width="240" alt="Select 和 Text-select"><br>Select 和 Text-select</td>
<td align="center" width="33%"><img src="control/select-first.svg" width="240" alt="Select，第一個選項"><br>Select，第一個選項</td>
</tr>
<tr>
<td align="center" width="33%"><img src="control/select-last.svg" width="240" alt="Select，最後一個選項"><br>Select，最後一個選項</td>
<td align="center" width="33%"><img src="control/select-many.svg" width="240" alt="Select，選項超過 10 個"><br>Select，選項超過 10 個</td>
<td align="center" width="33%"><img src="control/select-apply.svg" width="240" alt="Select 和 Text-select，不勾選（要按套用）"><br>Select 和 Text-select，不勾選（要按套用）</td>
</tr>
<tr>
<td align="center" width="33%"><img src="control/color.svg" width="240" alt="Color"><br>Color</td>
<td align="center" width="33%"><img src="control/color-apply.svg" width="240" alt="Color，不勾選（要按套用）"><br>Color，不勾選（要按套用）</td>
<td align="center" width="33%"><img src="control/date.svg" width="240" alt="Date，選到月"><br>Date，選到月</td>
</tr>
<tr>
<td align="center" width="33%"><img src="control/time.svg" width="240" alt="Time，選到小時"><br>Time，選到小時</td>
<td align="center" width="33%"><img src="control/datetime.svg" width="240" alt="Datetime，選到分鐘"><br>Datetime，選到分鐘</td>
</tr>
</table>

Text-select 和 Select 使用同一個畫面。右側的刻度是選項的位置，每條用選項自己的顏色，最多顯示 10 條。每個選項有自己的顏色，中間的上下兩側是前後選項的顏色。第一個的上面和最後一個的下面是背景色，表示已經到底。切換時斜線上下移動：

<img src="control/select-frames.svg" width="100%" alt="切換選項的五個瞬間：0、30、60、120、300 ms">

Date、Time 和 Datetime 的外圈是刻度，選到的數字上下有閃爍的箭頭，表示用旋鈕改變它。

Color 的色相環把 0–360 的色相排在 298° 裡，底部留給按鈕。中間的圓形色塊是選到的顏色，和 panel 的中心一樣大。

## 全螢幕 UI：唯讀元件

<table>
<tr>
<td align="center" width="33%"><img src="control/sensor.svg" width="240" alt="Sensor"><br>Sensor</td>
<td align="center" width="33%"><img src="control/binary-sensor.svg" width="240" alt="Binary Sensor"><br>Binary Sensor</td>
<td align="center" width="33%"><img src="control/event.svg" width="240" alt="Event"><br>Event</td>
</tr>
<tr>
<td align="center" width="33%"><img src="control/device-tracker.svg" width="240" alt="Device tracker"><br>Device tracker</td>
<td align="center" width="33%"><img src="control/weather.svg" width="240" alt="Weather"><br>Weather</td>
</tr>
</table>

唯讀元件是蓋在 panel 上的一張圓形卡片。上排是圖示和標題，下面用大字顯示數值或狀態。外面變暗的部分就是「外面區域」，點了會關閉。

天氣一次顯示一天，轉旋鈕換天，背景跟著天氣改變，見 [weather.md](control/weather.md)。

## 設定與小工具

<table>
<tr>
<td align="center" width="33%"><img src="settings/list.svg" width="240" alt="設定與小工具，亮度"><br>設定與小工具，亮度</td>
<td align="center" width="33%"><img src="settings/list-sound.svg" width="240" alt="設定與小工具，聲音"><br>設定與小工具，聲音</td>
<td align="center" width="33%"><img src="settings/list-countdown.svg" width="240" alt="設定與小工具，倒數"><br>設定與小工具，倒數</td>
</tr>
<tr>
<td align="center" width="33%"><img src="settings/brightness.svg" width="240" alt="螢幕亮度"><br>螢幕亮度</td>
<td align="center" width="33%"><img src="settings/countdown-set.svg" width="240" alt="倒數計時，設定時間"><br>倒數計時，設定時間</td>
<td align="center" width="33%"><img src="settings/countdown-running.svg" width="240" alt="倒數計時，倒數中"><br>倒數計時，倒數中</td>
</tr>
<tr>
<td align="center" width="33%"><img src="settings/countdown-paused.svg" width="240" alt="倒數計時，暫停"><br>倒數計時，暫停</td>
<td align="center" width="33%"><img src="settings/countdown-alert.svg" width="240" alt="倒數計時，時間到"><br>倒數計時，時間到</td>
</tr>
</table>

設定與小工具和 Select 使用同一套畫面和動畫，中間多了圖示和目前的數值。點下方的「︿」會關閉。沒有喇叭的裝置不顯示「聲音」。

## 斷線與啟動

<table>
<tr>
<td align="center" width="33%"><img src="system/offline-home.svg" width="240" alt="Home，已斷線"><br>Home，已斷線</td>
<td align="center" width="33%"><img src="system/offline-panel.svg" width="240" alt="Panel，已斷線"><br>Panel，已斷線</td>
<td align="center" width="33%"><img src="system/connecting.svg" width="240" alt="開機連線中"><br>開機連線中</td>
</tr>
<tr>
<td align="center" width="33%"><img src="system/not-configured.svg" width="240" alt="還沒有任何 page"><br>還沒有任何 page</td>
</tr>
</table>

四種狀態使用同一個設計：中間的圓形色塊放圖示和一句話，紅色需要注意，藍色正在進行或等待設定。「時間到」在上面的設定與小工具。

斷線時不顯示數值，因為可能已經過期。連線中的外圈會轉動，見[實際速度](overlay/ring-waiting-animated.svg)。

## 淺色

淺色先畫有代表性的 14 張，其餘用相同的規則換色。

<table>
<tr>
<td align="center" width="33%"><img src="light-theme/home-light.svg" width="240" alt="燈光"><br>燈光</td>
<td align="center" width="33%"><img src="light-theme/panel-lights.svg" width="240" alt="Lights panel，燈光開啟"><br>Lights panel，燈光開啟</td>
<td align="center" width="33%"><img src="light-theme/panel-climate.svg" width="240" alt="Climate panel"><br>Climate panel</td>
</tr>
<tr>
<td align="center" width="33%"><img src="light-theme/control-slider.svg" width="240" alt="Slider"><br>Slider</td>
<td align="center" width="33%"><img src="light-theme/control-slider-apply.svg" width="240" alt="Slider，不勾選（要按套用）"><br>Slider，不勾選（要按套用）</td>
<td align="center" width="33%"><img src="light-theme/control-plus-minus-increase.svg" width="240" alt="Plus / Minus Slider，往右轉一格"><br>Plus / Minus Slider，往右轉一格</td>
</tr>
<tr>
<td align="center" width="33%"><img src="light-theme/control-switch-on.svg" width="240" alt="Switch，開啟"><br>Switch，開啟</td>
<td align="center" width="33%"><img src="light-theme/control-button-trigger.svg" width="240" alt="Button，觸發時"><br>Button，觸發時</td>
<td align="center" width="33%"><img src="light-theme/control-select.svg" width="240" alt="Select 和 Text-select"><br>Select 和 Text-select</td>
</tr>
<tr>
<td align="center" width="33%"><img src="light-theme/settings-list.svg" width="240" alt="設定與小工具，亮度"><br>設定與小工具，亮度</td>
<td align="center" width="33%"><img src="light-theme/control-date.svg" width="240" alt="Date，選到月"><br>Date，選到月</td>
<td align="center" width="33%"><img src="light-theme/control-color-apply.svg" width="240" alt="Color，不勾選（要按套用）"><br>Color，不勾選（要按套用）</td>
</tr>
<tr>
<td align="center" width="33%"><img src="light-theme/control-weather.svg" width="240" alt="Weather"><br>Weather</td>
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
