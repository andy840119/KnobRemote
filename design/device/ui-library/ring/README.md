# 外圈

沿著螢幕邊緣的環狀元件，表示數值、進度或位置。

| 元件 | 名稱 | 什麼時候用 |
| --- | --- | --- |
| [量](level/README.md) | `ring-level` | 有一個可以調整的數值 |
| [光譜](spectrum/README.md) | `ring-spectrum` | 調整的是顏色 |
| [刻度](ticks/README.md) | `ring-ticks` | 從一串固定的數值裡選一個 |
| [Page](page/README.md) | `ring-page` | 總共幾個、現在第幾個：page、天數、選項 |
| [旋轉方向](spin-direction/README.md) | `ring-spin-direction` | 只知道往哪邊轉，不知道數值 |
| [觸發](trigger/README.md) | `ring-trigger` | 執行一個動作，或切換開關 |
| [進度](progress/README.md) | `ring-progress` | 自己在走，旋鈕不能改變 |
| [等待](waiting/README.md) | `ring-waiting` | 處理中，不知道還要多久 |
| [提醒](alert/README.md) | `ring-alert` | 需要使用者注意 |

<img src="overview.svg" width="827" alt="外圈的九種元件">

- **白色指針：** 看到指針，就表示轉旋鈕會移動它。不能用旋鈕改變的外圈沒有指針。
- **到底：** 已經在最後一個還繼續轉時，指針變紅一下；沒有指針的 `ring-page` 則是目前那一條變紅。
- **亮色和暗色：** 亮色是目前的數值或選項，暗色是同色相的其餘部分。

[回到 UI library](../README.md)
