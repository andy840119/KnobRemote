# Panel

Panel 是實際放置 control 的畫面。多數 page 只有一個 panel。

| 屬性 | 說明 |
| --- | --- |
| 名稱 | 由使用者輸入 |
| 內容 | [Control](control.md) 和 [control group](control-group.md)，可以混用，有順序 |
| Style | 見下方 |

- Panel 的順序就是在裝置上左右滑切換的順序。
- 新增的 control 排在最後。
- 每個 panel 的外圈底部固定有 back button，見 [panel-layout.md](panel-layout.md#back-button)。

## Control 的順序

Knob UX 依清單由上到下切換目前的 control。Control group 裡的 control 依組內順序，算在整個 panel 的順序裡。

## 主要 control

Normal UX 直接轉旋鈕時調整的 control，也是 Knob UX 進入 panel 時最先選到的 control。它不需要另外設定：順序最前面的可操作元件就是主要 control，唯讀元件會跳過。Button 也能用旋鈕觸發，所以不想一轉就觸發時，把它排在後面。

Panel 裡只有唯讀元件時，後台會提醒，但可以套用；直接轉旋鈕時沒有作用。

## Style

| 區域 | 可設定的內容 |
| --- | --- |
| 外框 | 大小、按鈕基礎顏色（例如 active／inactive） |
| 內框 | 按鈕基礎顏色（例如 active／inactive） |

顏色的記錄方式見 [theme.md](theme.md#顏色)。

## 建立方式

| 種類 | 建立後的內容 | 可以修改什麼 |
| --- | --- | --- |
| 空白 panel | 沒有任何 control | 全部 |
| Panel 範本 | 一組預設的 control | 全部 |

### Panel 範本（panel template）

由多個 control 拼成，也可以包含 control group。它不對應單一 HA 家電類型，適合把紅外線或 2.4G 遙控器搬到旋鈕上。

- 單一 control 的 entity 或動作逐一指定。
- 建立後可以自由修改，不會影響範本本身。

以吸頂燈遙控器為例，內容包含開、關、小夜燈、切換模式、亮度增減和色溫增減。
