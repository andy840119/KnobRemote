# UI library

裝置畫面共用的 UI 元件。全螢幕 UI、panel、Home 和之後的新畫面都從這裡挑元件組合，所以改一個元件，用到它的畫面都會一起改變。

這是設計。韌體裡已經有一部分，見 [`components/knob_ui/`](../../../components/knob_ui/README.md)，可以在裝置網頁的「UI library」試用。

## 分類

依元件在圓形螢幕上的位置和用途分類，每個元件一個資料夾，裡面是 README 和各種狀態的圖：

| 分類 | 內容 |
| --- | --- |
| [ring/](ring/README.md) | 外圈，沿著螢幕邊緣的環狀元件 |
| [ring-bottom/](ring-bottom/README.md) | 環狀，但停留在下方的按鈕 |
| [middle/](middle/README.md) | 中間的內容 |
| [container/](container/README.md) | 把上面的零件組成完整的畫面，並處理進場、退場和點擊 |
| [panel/](panel/README.md) | 放 control 的 panel |
| [carousel/](carousel/README.md) | 可以左右滑動切換的元件 |
| [indicator/](indicator/README.md) | 裝置狀態的小圖示，例如電量，放在其他元件裡面 |

程式裡的名稱是「分類-元件」，例如 `ring/level/` 是 `ring-level`。設計改了之後，可以依名稱找到要改的程式。

尺寸、文字大小和顏色的共同規則在 [constants/](../constants/README.md)。

## 組合方式

一個全螢幕 UI 是一個容器，加上外圈、中間、按鈕各一個：

<img src="parts.svg" width="660" alt="外圈、中間、按鈕，以及組合後的樣子">

每個畫面用哪些元件：

| 畫面 | 容器 | 外圈 | 中間 | 按鈕 |
| --- | --- | --- | --- | --- |
| [Home](../home/README.md) | `container-info-card` 加 `carousel-slide` | `ring-page` | 使用者排版的項目 | 沒有 |
| [Panel](../panel/README.md) | `panel-layout` | `panel-segment` | `panel-center` | 回 Home，多個 panel 時疊上 `ring-page` |
| [Slider](../control/slider/README.md) | `container-overlay` | `ring-level`，色溫用 `ring-spectrum` | `middle-value` | OK、返回 |
| [Select、Text-select](../control/select/README.md) | `container-overlay` | `ring-page` | `middle-options` | OK、返回 |
| [Color](../control/color/README.md) | `container-overlay` | `ring-spectrum` | `middle-color` | OK、返回 |
| [Date、Time、Datetime](../control/date-time/README.md) | `container-overlay` | `ring-ticks` | `middle-fields` | 返回 |
| [Plus / Minus Slider](../control/plus-minus/README.md) | `container-overlay` | `ring-spin-direction` | `middle-icon`，加上 − 和 ＋ | OK |
| [Button](../control/button/README.md) | `container-overlay` | `ring-trigger` | `middle-icon` | 沒有 |
| [Switch](../control/switch/README.md) | `container-overlay` | 關閉時 `ring-trigger`，開啟時整個填滿 | `middle-icon` | 沒有 |
| 唯讀元件 | `container-card` | 沒有 | `middle-reading` | 沒有 |
| [天氣](../control/weather/README.md) | `container-card` 加 `carousel-slide` | `ring-page`，在卡片裡 | `middle-reading` | 沒有 |
| [設定與小工具](../settings/README.md) | `container-shade` | `ring-page`，在上方 | `middle-options`，左右排列 | 沒有。有電池時，上方加上 `indicator-battery` |
| [倒數計時](../apps/countdown/README.md) | `container-overlay` | `ring-ticks`、`ring-level` | `middle-fields` | 返回、回到 Home、取消 |
| [時間到](../apps/countdown/README.md) | `container-overlay` | `ring-alert` | `middle-status` | 沒有 |
| [連線中](../system/connecting/README.md) | `container-overlay` | `ring-waiting` | `middle-status` | 沒有 |
| [尚未設定](../system/not-configured/README.md) | `container-overlay` | 沒有 | `middle-status`，下面加網址 | 沒有 |
| [已斷線](../system/offline/README.md) | 蓋在變暗的 Home 或 panel 上 | 沒有 | `middle-status` | Panel 的「回 Home」 |

需要套用時，中間再疊上 `middle-check`。新增一種畫面時，先挑現成的元件。真的不夠用，才新增一個。

## 元件的規則

- **只收值，不收 control：** 例如 `ring-level` 收「比例、色相、改變前的比例」，不收 Slider。這樣螢幕亮度和倒數計時也能直接使用。
- **只回報操作，不執行：** 容器回報「點了中間」或「點了按鈕」，由畫面決定要送出、關閉或忽略。
- **自己負責動畫：** 呼叫的人只給新的值，移動、閃爍和到底的紅色都由元件處理。
- **建立一次，之後只更新：** 轉旋鈕時不重建物件，畫面才會順。
- **顏色只收色相：** 亮色、暗色和文字顏色由裝置算出。
- **名稱一致：** 設計、文件和程式使用相同的英文名稱。

呼叫的樣子大概是這樣：

```cpp
container.open(ring_level, middle_value, button_ok);
ring_level.set({.level = 0.8f, .hue = 45});
middle_value.set({.title = "亮度", .value = "80", .unit = "%"});

container.on_middle([] { /* 套用 */ });
container.on_button([] { /* 關閉 */ });
```

HA、設定檔、手勢和「何時送出」都不放進元件。這樣以後要獨立成一個 UI library 時，可以直接搬出去。

## 增加或修改元件

1. 在 [`build.py`](../source/build.py) 修改函式，或新增一個並加上 `@pattern("名稱")`。
2. 新增時，在 `PATTERN_NAMES` 加上中文名稱，在 `pattern_demos` 加上各種狀態，再新增 `分類/元件/` 資料夾和 README。
3. 重新產生。用到的畫面、狀態圖和「使用者」的表都會一起更新。

[回到裝置畫面設計](../README.md)
