# UI 元件的切割

把 `design/device` 的畫面切成可以共用的元件，讓全螢幕 UI、panel、Home 和之後的新畫面直接組合。這是實作前的建議，韌體還沒有照這樣寫。

## 四層

上層可以使用下層，下層不知道上層的存在。

| 層 | 內容 | 知道什麼 |
| --- | --- | --- |
| 1. 基礎 | 顏色、字型、畫布縮放、動畫曲線，以及弧形、圓、圖示、文字、數字加單位 | 只知道尺寸和顏色 |
| 2. 零件 | 外圈、中間、下方，以及 panel 的區塊 | 只知道要顯示的值，例如 80%、第 3 個 |
| 3. 容器 | 全螢幕 UI、卡片、panel、info card | 零件放在哪裡、怎麼進場和退場 |
| 4. 畫面 | Slider、Select、天氣、倒數計時等 | 選哪些零件，把資料交給它們 |

HA、設定檔、手勢和「何時送出」都在第 4 層以外，不放進元件。

## 第 2 層：零件

全螢幕 UI 由三個部分組成：

<img src="overlay/parts.svg" width="100%" alt="外圈、中間、下方，以及組合後的樣子">

### 外圈和下方

已經整理成 `ring-*` 九種和 `bottom-*` 七種，見 [overlay/](overlay/README.md)。

### 中間

<img src="overlay/middle.svg" width="100%" alt="中間的七種樣式：數值、選項、欄位、大圖示、色塊、狀態、讀數">

| 元件 | 名稱 | 內容 | 使用者 |
| --- | --- | --- | --- |
| 數值 | `middle-value` | 標題和一個大數字 | Slider、螢幕亮度、倒數計時 |
| 選項 | `middle-options` | 目前和前後的項目，斜線分界 | Select、Text-select、設定與小工具 |
| 欄位 | `middle-fields` | 並排的數字，選到的有底色和箭頭 | Date、Time、Datetime |
| 大圖示 | `middle-icon` | 大圖示和一行字 | Button、Switch、Plus / Minus Slider、panel 的中心 |
| 色塊 | `middle-color` | 標題和圓形色塊 | Color |
| 狀態 | `middle-status` | 圓形色塊、圖示和一句話 | 已斷線、連線中、時間到、尚未設定 |
| 讀數 | `middle-reading` | 小圖示和標題，下面一個大字 | 唯讀元件、天氣 |

### Panel 和 Home

| 元件 | 名稱 | 內容 | 使用者 |
| --- | --- | --- | --- |
| 區塊 | `segment` | 外圈的一段：底色、填滿的比例、圖示、一行字、目前的 control 的外框 | 所有放在外圈的 control |
| 中心 | `center` | 圓形底色、填滿的比例、外框，裡面放 `middle-icon` 或數字 | 所有放在中心的 control |
| 位置刻度 | `position-ticks` | 一排刻度，白色的是目前位置 | `bottom-pages`、`bottom-home`、`bottom-days` |

## 第 3 層：容器

| 元件 | 名稱 | 負責什麼 | 使用者 |
| --- | --- | --- | --- |
| 全螢幕 UI | `overlay` | 放好外圈、中間、下方；進場和退場；分辨點到中間還是下方 | 可操作的 control、設定與小工具、裝置狀態 |
| 卡片 | `card` | 變暗的 panel 上的圓形卡片；分辨點到卡片還是外面 | 唯讀元件、天氣 |
| Panel | `panel` | 依角度和寬度排好區塊和中心，加上 back button | 所有 panel |
| Info card | `info-card` | 圖示在上、圖示在左兩種排法 | Home |
| 左右切換 | `slide` | 斜線背景先到、內容後到的切換 | Home 換 page、天氣換天 |

## 第 4 層：畫面只剩一張組合表

| 畫面 | 容器 | 外圈 | 中間 | 下方 |
| --- | --- | --- | --- | --- |
| Slider | `overlay` | `ring-level`，色溫用 `ring-spectrum` | `middle-value` | `bottom-ok`、`bottom-apply` |
| Select、Text-select | `overlay` | `ring-options` | `middle-options` | `bottom-ok`、`bottom-apply` |
| Color | `overlay` | `ring-spectrum` | `middle-color` | `bottom-ok`、`bottom-apply` |
| Date、Time、Datetime | `overlay` | `ring-ticks` | `middle-fields` | `bottom-apply` |
| Plus / Minus Slider | `overlay` | `ring-direction` | `middle-icon`，加上 − 和 ＋ | `bottom-ok` |
| Button | `overlay` | `ring-trigger` | `middle-icon` | 沒有 |
| Switch | `overlay` | 關閉時 `ring-trigger`，開啟時整個填滿 | `middle-icon` | 沒有 |
| 唯讀元件 | `card` | 沒有 | `middle-reading` | 沒有 |
| 天氣 | `card` 加 `slide` | 沒有 | `middle-reading` | `bottom-days` |
| 設定與小工具 | `overlay` | `ring-options` | `middle-options` | `bottom-close` |
| 倒數計時 | `overlay` | `ring-level`、`ring-progress` | `middle-value` | `bottom-play` |
| 時間到 | `overlay` | `ring-alert` | `middle-status` | 沒有 |
| 連線中 | `overlay` | `ring-waiting` | `middle-status` | 沒有 |
| 尚未設定 | `overlay` | 沒有 | `middle-status`，下面加網址 | 沒有 |
| 已斷線 | 蓋在變暗的 Home 或 panel 上 | 沒有 | `middle-status` | 沿用 Home 或 panel 的 |

新增一種 control 時，先從表裡挑現成的零件。真的不夠用，才新增一個零件。

## 元件的規則

- **只收值，不收 control：** 例如 `ring-level` 收「比例、色相、改變前的比例」，不收 Slider。這樣螢幕亮度和倒數計時也能直接使用。
- **只回報操作，不執行：** 容器回報「點了中間」或「點了下方」，由畫面決定要送出、關閉或忽略。
- **自己負責動畫：** 呼叫的人只給新的值，移動、閃爍和到底的紅色都由元件處理。
- **建立一次，之後只更新：** 轉旋鈕時不重建物件，畫面才會順。
- **顏色只收色相：** 亮色、暗色和文字顏色由第 1 層算出。
- **名稱一致：** 設計、文件和程式使用相同的英文名稱。

呼叫的樣子大概是這樣：

```cpp
overlay.open(ring_level, middle_value, bottom_ok);
ring_level.set({.level = 0.8f, .hue = 45});
middle_value.set({.title = "亮度", .value = "80", .unit = "%"});

overlay.on_middle([] { /* 套用 */ });
overlay.on_bottom([] { /* 關閉 */ });
```

## 對照原型的程式

原型的畫面都在同一個 `Ui` class 裡（`ui.cpp`）。`style.h` 已經是第 1 層的一部分。建議依這個順序拆：

1. **外圈、下方：** 最多畫面共用，設計也已經定好。
2. **`overlay` 和中間：** 把現有的四種 control 換成組合表的寫法。
3. **`segment`、`center`、`panel`。**
4. **`card`、`slide`、`info-card`：** 做唯讀元件和天氣時再拆。

第 1 到第 3 層不使用 HA 和 ESPHome 的功能。以後要獨立成 UI library 時，可以直接搬出去。
