# Control group

一組對應同一個家電的 control，放在 [panel](panel.md) 裡。每種 control group 對應一種 HA 家電類型。

| 屬性 | 說明 |
| --- | --- |
| 種類 | 例如 Lights、Climate |
| Entity ID | 綁在 group 上，只輸入一次，裡面的 control 共用 |
| Control 清單 | 由種類決定，有順序 |

## 規則

- **裡面的 control：** 可以修改 Info、Layout 和 Theme。[Control 那一組屬性](control.md#屬性)是固定的，包括元件和 Immediately-Apply。
- **混用：** 同一個 panel 可以再加入其他單一 control 或 control group。
- **順序：** 可以整組移動，也可以調整組內的順序。
- **刪除：** 刪除 control group 時，裡面的 control 一起刪除。
- **位置衝突：** 加入後和現有的 control 重疊，或中心已經有 control 時，顯示警告，由使用者調整 layout。
- **不支援的功能：** 家電不支援的功能不會產生對應的 control。

## 種類

先定義 Lights 和 Climate，其餘之後再補。

| 種類 | 用途 | HA 類型 | 內容 |
| --- | --- | --- | --- |
| Lights 燈光 | 開關、亮度、色溫、顏色 | light | 已定義 |
| Climate 空調 | 冷氣、暖氣、恆溫器 | climate | 已定義 |
| Fans 風扇 | 開關、風速、擺頭、方向、預設模式 | fan | 之後再補 |
| Humidifier 加溼／除溼機 | 尚未定義 | humidifier | 之後再補 |
| Cover 窗簾／捲簾 | 開關或調整位置 | cover | 之後再補 |
| Vacuum 掃地機器人 | 開始、暫停、回充、定點清掃 | vacuum | 之後再補 |

下面兩張表由上到下就是 control 的預設順序，所以第一個是預設的主要 control。

### Lights

| 位置 | Control | 元件 |
| --- | --- | --- |
| 外圈上方 | 亮度 | Slider |
| 中心 | 開關 | Switch |
| 外圈左側 | 色溫 | Slider |
| 外圈右側 | 顏色 | Color |

這裡的 Switch 控制的是燈光本身的開關。需要調整飽和度時，在同一個 panel 另外加一個 Slider。

### Climate

| 位置 | Control | 元件 |
| --- | --- | --- |
| 外圈上方 | 目標溫度 | Slider |
| 中心 | 目前溫度，讀取空調的 `current_temperature` 屬性 | Sensor |
| 外圈左側 | 模式，包含關閉 | Select |
| 外圈右側 | 風速 | Select |
