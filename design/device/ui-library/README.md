# UI library

裝置畫面共用的 UI 元件。全螢幕 UI、panel、Home 和之後的新畫面都從這裡挑元件組合，所以改一個元件，用到它的畫面都會一起改變。

這是設計，韌體還沒有照這樣寫。程式使用和資料夾相同的英文名稱，設計改了之後，可以依名稱找到要改的程式。

## 放置方式

每個元件一個資料夾，裡面是 README 和各種狀態的圖。名稱的開頭表示它放在哪裡：

| 開頭 | 放在哪裡 |
| --- | --- |
| `ring-` | 外圈 |
| `middle-` | 中間 |
| `bottom-` | 下方 |
| `panel-` | Panel 裡的一個 control |
| `container-` | 決定其他元件的位置，並回報點到哪裡 |
| `transition-` | 兩個內容之間的切換動畫 |

尺寸、文字大小和顏色的共同規則在 [constants/](../constants/README.md)。

## 組合方式

一個全螢幕 UI 是一個容器，加上外圈、中間、下方各一個：

<img src="parts.svg" width="660" alt="外圈、中間、下方，以及組合後的樣子">

每個畫面用哪些元件：

| 畫面 | 容器 | 外圈 | 中間 | 下方 |
| --- | --- | --- | --- | --- |
| [Slider](../control/slider/README.md) | `container-overlay` | `ring-level`，色溫用 `ring-spectrum` | `middle-value` | `bottom-ok`、`bottom-apply` |
| [Select、Text-select](../control/select/README.md) | `container-overlay` | `ring-options` | `middle-options` | `bottom-ok`、`bottom-apply` |
| [Color](../control/color/README.md) | `container-overlay` | `ring-spectrum` | `middle-color` | `bottom-ok`、`bottom-apply` |
| [Date、Time、Datetime](../control/date-time/README.md) | `container-overlay` | `ring-ticks` | `middle-fields` | `bottom-apply` |
| [Plus / Minus Slider](../control/plus-minus/README.md) | `container-overlay` | `ring-direction` | `middle-icon`，加上 − 和 ＋ | `bottom-ok` |
| [Button](../control/button/README.md) | `container-overlay` | `ring-trigger` | `middle-icon` | 沒有 |
| [Switch](../control/switch/README.md) | `container-overlay` | 關閉時 `ring-trigger`，開啟時整個填滿 | `middle-icon` | 沒有 |
| 唯讀元件 | `container-card` | 沒有 | `middle-reading` | 沒有 |
| [天氣](../control/weather/README.md) | `container-card` 加 `transition-slide` | 沒有 | `middle-reading` | `bottom-days` |
| [設定與小工具](../settings/README.md) | `container-overlay` | `ring-options` | `middle-options` | `bottom-close` |
| [倒數計時](../apps/countdown/README.md) | `container-overlay` | `ring-level`、`ring-progress` | `middle-value` | `bottom-play` |
| [時間到](../apps/countdown/README.md) | `container-overlay` | `ring-alert` | `middle-status` | 沒有 |
| [連線中](../system/connecting/README.md) | `container-overlay` | `ring-waiting` | `middle-status` | 沒有 |
| [尚未設定](../system/not-configured/README.md) | `container-overlay` | 沒有 | `middle-status`，下面加網址 | 沒有 |
| [已斷線](../system/offline/README.md) | 蓋在變暗的 Home 或 panel 上 | 沒有 | `middle-status` | 沿用 Home 或 panel 的 |

新增一種畫面時，先從下面挑現成的元件。真的不夠用，才新增一個。

## 外圈

| 元件 | 名稱 | 什麼時候用 |
| --- | --- | --- |
| [量](ring-level/README.md) | `ring-level` | 有一個可以調整的數值 |
| [光譜](ring-spectrum/README.md) | `ring-spectrum` | 調整的是顏色 |
| [刻度](ring-ticks/README.md) | `ring-ticks` | 從一串固定的數值裡選一個 |
| [選項](ring-options/README.md) | `ring-options` | 從幾個選項裡選一個 |
| [方向](ring-direction/README.md) | `ring-direction` | 只知道往哪邊轉，不知道數值 |
| [觸發](ring-trigger/README.md) | `ring-trigger` | 執行一個動作，或切換開關 |
| [進度](ring-progress/README.md) | `ring-progress` | 自己在走，旋鈕不能改變 |
| [等待](ring-waiting/README.md) | `ring-waiting` | 處理中，不知道還要多久 |
| [提醒](ring-alert/README.md) | `ring-alert` | 需要使用者注意 |

<img src="rings.svg" width="827" alt="外圈的九種元件">

- **白色指針：** 看到指針，就表示轉旋鈕會移動它。不能用旋鈕改變的外圈沒有指針。
- **到底：** 已經在最後一個還繼續轉時，指針變紅一下；沒有指針的「選項」則是目前那一條變紅。
- **亮色和暗色：** 亮色是目前的數值或選項，暗色是同色相的其餘部分。

## 中間

| 元件 | 名稱 | 什麼時候用 |
| --- | --- | --- |
| [數值](middle-value/README.md) | `middle-value` | 一個標題和一個大數字 |
| [選項](middle-options/README.md) | `middle-options` | 目前和前後的項目 |
| [欄位](middle-fields/README.md) | `middle-fields` | 日期和時間這類一次調整一個的數字 |
| [大圖示](middle-icon/README.md) | `middle-icon` | 沒有數值的動作 |
| [色塊](middle-color/README.md) | `middle-color` | 選到的顏色 |
| [狀態](middle-status/README.md) | `middle-status` | 裝置現在的情況 |
| [讀數](middle-reading/README.md) | `middle-reading` | 只能看的數值或文字 |

<img src="middles.svg" width="827" alt="中間的七種元件">

## 下方

| 元件 | 名稱 | 什麼時候用 |
| --- | --- | --- |
| [OK](bottom-ok/README.md) | `bottom-ok` | 轉動時立即送出 |
| [返回和打勾](bottom-apply/README.md) | `bottom-apply` | 要套用才送出 |
| [開始、暫停](bottom-play/README.md) | `bottom-play` | 會自己走的功能 |
| [收起](bottom-close/README.md) | `bottom-close` | 下滑拉出的畫面 |
| [回 Home](bottom-home/README.md) | `bottom-home` | Panel 的 back button |
| [第幾個 page](bottom-pages/README.md) | `bottom-pages` | Home 的下緣 |
| [第幾天](bottom-days/README.md) | `bottom-days` | 天氣卡片的下緣 |

<img src="bottoms.svg" width="827" alt="下方的七種元件">

前五種的位置和形狀相同。後三種的刻度使用同一種畫法，白色的長刻度是目前的位置。

## Panel、容器和切換

| 元件 | 名稱 | 什麼時候用 |
| --- | --- | --- |
| [區塊](panel-segment/README.md) | `panel-segment` | Panel 外圈的一個 control |
| [中心](panel-center/README.md) | `panel-center` | Panel 正中央的 control |
| [全螢幕 UI](container-overlay/README.md) | `container-overlay` | 放好外圈、中間和下方 |
| [卡片](container-card/README.md) | `container-card` | 蓋在 panel 上的唯讀內容 |
| [Panel](container-panel/README.md) | `container-panel` | 放好區塊、中心和 back button |
| [Info card](container-info-card/README.md) | `container-info-card` | Home 的內容 |
| [左右切換](transition-slide/README.md) | `transition-slide` | Home 換 page、天氣換天 |

## 元件的規則

- **只收值，不收 control：** 例如 `ring-level` 收「比例、色相、改變前的比例」，不收 Slider。這樣螢幕亮度和倒數計時也能直接使用。
- **只回報操作，不執行：** 容器回報「點了中間」或「點了下方」，由畫面決定要送出、關閉或忽略。
- **自己負責動畫：** 呼叫的人只給新的值，移動、閃爍和到底的紅色都由元件處理。
- **建立一次，之後只更新：** 轉旋鈕時不重建物件，畫面才會順。
- **顏色只收色相：** 亮色、暗色和文字顏色由裝置算出。
- **名稱一致：** 設計、文件和程式使用相同的英文名稱。

呼叫的樣子大概是這樣：

```cpp
container.open(ring_level, middle_value, bottom_ok);
ring_level.set({.level = 0.8f, .hue = 45});
middle_value.set({.title = "亮度", .value = "80", .unit = "%"});

container.on_middle([] { /* 套用 */ });
container.on_bottom([] { /* 關閉 */ });
```

HA、設定檔、手勢和「何時送出」都不放進元件。這樣以後要獨立成一個 UI library 時，可以直接搬出去。

## 增加或修改元件

1. 在 [`build.py`](../source/build.py) 修改函式，或新增一個並加上 `@pattern("名稱")`。
2. 新增時，在 `PATTERN_NAMES` 加上中文名稱，在 `pattern_demos` 加上各種狀態，再新增資料夾和 README。
3. 重新產生。用到的畫面、狀態圖和「使用者」的表都會一起更新。

[回到裝置畫面設計](../README.md)
