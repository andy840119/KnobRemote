# Info card

在 Home 轉到某個 page 時看到的摘要，用來快速看狀態，例如燈光的亮度和色溫。每個 page 有一個。

| 屬性 | 說明 |
| --- | --- |
| 項目清單 | 要顯示的資訊 |
| 背景 | Page 配色的暗色，不能另外設定 |
| Control | 一個，預設就有，不必進入 page 就能操作 |

## 項目

| 屬性 | 說明 |
| --- | --- |
| 類型 | 圖示、固定文字，或 entity 的數值 |
| Entity ID | 只有顯示數值時需要 |
| X、Y | 項目中心在[設計畫布](../device/canvas.md)上的位置，單位 px |
| 寬、高 | 單位 px |
| 文字大小 | 單位 px，不用小、中、大 |
| 顏色 | 預設跟隨 page |

項目不能放在圓形範圍外。

## Control

- 預設使用第一個 panel 的[主要 control](panel.md#主要-control)。
- 可以換成同一個 page 的其他 control。
- 也可以直接在 info card 建立新的 control，因為這裡的操作方式可能和 panel 裡的不同。
- 只能指定可操作元件，因為它們都能[用旋鈕操作](../device/controls.md#所有-control-的規則)。唯讀元件不能指定。

## 位置和文字大小的單位

項目的 px 是設計畫布上的 px，裝置會依螢幕大小換算，見 [device/canvas.md](../device/canvas.md)。
