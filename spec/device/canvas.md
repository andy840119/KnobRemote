# 畫布與縮放

不同裝置的圓形螢幕大小可能不同。所有 UI 都以同一個設計畫布為準，再依實際螢幕換算，所以裝置和後台預覽的比例會一致。

這個做法先採用，之後可以調整。

## 設計畫布

設計畫布是 360 × 360 px 的圓形畫面。第一台裝置的螢幕應該也是 360 × 360（還要用實機確認），所以不需要縮放。

```text
實際數值 = 設計數值 × 螢幕直徑 ÷ 設計畫布直徑
```

例如 56 px 的文字，在 480 px 的螢幕上會變成約 75 px。

## 套用範圍

| 項目 | 是否換算 |
| --- | --- |
| 位置，例如 info card 項目的 X、Y | 換算 |
| 大小，例如 info card 項目的寬和高、外圈的粗細、中心 control 的直徑 | 換算 |
| 文字大小 | 換算後，改用最接近的現有字型大小 |
| 角度和寬度的度數，見 [panel-layout.md](../model/panel-layout.md) | 不換算，因為度數和螢幕大小無關 |

## 和「UI 大小」的關係

畫布換算處理螢幕的差異，[UI 大小](../model/theme.md#ui-大小)則是使用者自己的偏好。先依螢幕換算，再套用 UI 大小。

Info card 的文字不受 UI 大小影響，因為已經個別設定 px，再放大可能會重疊。

## 字型限制

常用的繁體和簡體中文字都有。Noto Sans TC 沒有的簡體字，用 Noto Sans SC 的字型補上。

ESPHome 的[字型大小](https://github.com/esphome/esphome-docs/blob/current/src/content/docs/components/font.mdx)在編譯時就固定，每種大小都要各放一份字型，中文字型又很占空間，所以只能提供固定幾種大小。

LVGL 的 [Tiny TTF](https://lvgl.io/docs/open/libs/font_support/tiny_ttf.mdx) 可以在執行時改變大小，但中文字型的容量和速度還沒有實測。
