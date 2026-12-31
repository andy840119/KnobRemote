# Theme

| 範圍 | 設定 | 套用到 |
| --- | --- | --- |
| Global theme | 深色或淺色 | 整台裝置 |
| Global theme | UI 大小：小、中、大 | 整台裝置的文字和元件，info card 的文字除外 |
| Home theme | 主要配色 | Home 下方的 page 刻度，和沒有 page、連線中的畫面。Info card 跟隨自己的 page |
| Global page theme | 主要配色 | 所有 page 的預設值 |
| Page theme | 主要配色 | 該 page |
| Control 的 theme | 配色 | 該 control |

## 套用順序

範圍越小越優先。Control 的顏色依下面的順序決定：

1. Control 有自己的配色時，用 control 的配色。
2. 沒有時，用所在 page 的 Page theme。
3. Page 也沒有設定時，用 Global page theme。

[Info card](info-card.md) 的項目也一樣，預設跟隨 page，可以個別設定顏色。

深色、淺色和 UI 大小只有 Global theme 能設定，其他範圍不能覆蓋。

## 顏色

顏色用色相（hue，0–360）記錄，不記錄飽和度和亮度。

| 狀態 | 顯示 |
| --- | --- |
| Active | 設定的色相 |
| Inactive | 同色相的暗色 |

要顯示白色或灰色時，選「無色」。點選後打開的全螢幕 UI，之後可能也會參考這個顏色。

## UI 大小

> 還沒有實作，見 [open-questions.md](../open-questions.md)。

文字和元件一起縮放，讓使用者依自己的偏好調整。中文字型很占空間，所以只提供固定幾種大小。

螢幕大小的差異由[設計畫布](../device/canvas.md)處理。
