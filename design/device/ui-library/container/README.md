# 容器

容器本身沒有內容，只決定其他元件放在哪裡、怎麼出現和關閉、點到哪裡要回報什麼。

和其他分類的差別：外圈、中間和按鈕是「零件」，只畫自己；容器把零件組成一個完整的畫面。這樣進場、退場和點擊的規則只需要寫一次，每個零件不必各自處理。

| 元件 | 名稱 | 什麼時候用 |
| --- | --- | --- |
| [全螢幕 UI](overlay/README.md) | `container-overlay` | 操作 control、小工具和裝置狀態，蓋住整個螢幕 |
| [下拉欄](shade/README.md) | `container-shade` | 從上方拉下來選擇設定或小工具，蓋住螢幕的 3/4 |
| [卡片](card/README.md) | `container-card` | 只能看的內容，蓋在 panel 中央 |
| [Info card](info-card/README.md) | `container-info-card` | Home 的內容，由使用者排版 |

Panel 也是一種容器，因為只用來放 control，所以放在自己的分類 [panel/](../panel/README.md)。

[回到 UI library](../README.md)
