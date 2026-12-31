# Panel layout

決定 [control](control.md) 在 [panel](panel.md) 裡的位置，只有 panel 會用到。每個 control 各自設定。Info card 的項目用 X、Y 定位，見 [info-card.md](info-card.md#項目)。

| Type | 可以設定 | 規則 |
| --- | --- | --- |
| border（外圈） | 角度、寬度 | 沿著螢幕外圈擺放，可以有多個 |
| center（中心） | 無 | 位置和大小固定，只放一個 |
| absolute（任意位置） | 第一版不定義 | 保留這個 type，第一版不能選；未來用來自由擺放，適合只顯示溫溼度這類資訊的畫面 |

## border

- **角度：** Control 中央的位置。正上方是 0°，順時針增加。
- **寬度：** Control 佔外圈的度數。例如角度 0°、寬度 90°，就是從 315° 到 45°。
- **不自動計算：** 寬度由使用者設定，不會依照 control 的數量改變。沒有放 control 的地方就留空。

## 重疊

Control 可以重疊。後台會顯示警告並標出重疊的 control，但不會阻止使用者套用。

## Back button

Back button 固定在外圈的底部，佔 60°，從 150° 到 210°。這個區域會鎖定，不能放 control。未來可能會開放編輯。
