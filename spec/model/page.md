# Home 和 page

## Home

最上層的畫面，裡面有很多 page。Home 本身不是 page，所以不叫 Main page，避免混淆。

| 屬性 | 說明 |
| --- | --- |
| Page 清單 | 最多 20 個，有順序 |
| Home theme | 見 [theme.md](theme.md) |
| Global page theme | 所有 page 共用的預設配色，見 [theme.md](theme.md) |

Page 的順序就是在 Home 轉旋鈕切換的順序。

## Page

通常代表一個電器，例如燈光或冷氣，也可以是針對某個裝置的控制。

| 屬性 | 說明 |
| --- | --- |
| 名稱 | 由使用者輸入 |
| [Info card](info-card.md) | 固定一個 |
| [Panel](panel.md) 清單 | 至少一個，有順序 |
| Page theme | 見 [theme.md](theme.md) |

- Page 裡沒有 panel 時，不能套用設定。
- 進入 page 時，顯示順序最前面的 panel。
- 新增 page 時，同時建立第一個 panel，可以選空白或 [panel 範本](panel.md#panel-範本panel-template)。
