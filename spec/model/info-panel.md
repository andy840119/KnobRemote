# Info panel

在 Home 轉到某個 page 時看到的畫面，用來快速看狀態，例如燈光的亮度和色溫。每個 page 有一個。

| 屬性 | 說明 |
| --- | --- |
| 項目清單 | 要顯示的資訊 |
| Control | 一個，不必進入 page 就能操作 |

## 項目

| 屬性 | 說明 |
| --- | --- |
| 類型 | 圖示、固定文字，或 entity 的數值 |
| Entity ID | 只有顯示數值時需要 |
| X、Y | 項目中心在設計畫布上的位置，單位 px |
| 寬、高 | 單位 px |
| 文字大小 | 單位 px，不用小、中、大 |
| 顏色 | 預設跟隨 page |

項目不能放在圓形範圍外。

## Control

- 預設使用第一個 panel 的[主要 control](panel.md#主要-control)。
- 可以換成同一個 page 的其他 control。
- 也可以直接在 info panel 建立新的 control，因為這裡的操作方式可能和 panel 裡的不同。
- Button 和唯讀元件不能指定。

## 設計畫布

這一節先照目前的做法實作，之後可以調整。

所有位置和大小都存成固定設計畫布上的 px，裝置再依實際螢幕等比例縮放：

```text
實際數值 = 設計數值 × 螢幕直徑 ÷ 設計畫布直徑
```

- 設計畫布是 360 × 360 px。第一台裝置的螢幕應該也是 360 × 360（還要用實機確認），所以不需要縮放。
- 例如 56 px 的文字，在 480 px 的螢幕上會變成約 75 px。
- 文字大小不受 [Global theme](theme.md) 的「UI 大小」影響，因為已經個別設定 px，再放大可能會重疊。

ESPHome 的[字型大小](https://github.com/esphome/esphome-docs/blob/current/src/content/docs/components/font.mdx)在編譯時就固定，每種大小都要各放一份字型，所以縮放後改用最接近的現有大小。LVGL 的 [Tiny TTF](https://lvgl.io/docs/open/libs/font_support/tiny_ttf.mdx) 可以在執行時改變大小，但中文字型的容量和速度還沒有實測。
