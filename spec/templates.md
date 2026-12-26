# Sub-page 範本

建立 sub-page 時可以套用兩種範本。範本產生的每個 control 都和一般 control 一樣能設定 style。

## 家電範本（control group）

每個範本對應一種 HA 家電類型。各範本的 control 和排列方式[尚未定義](open-questions.md)。

| 範本 | 用途 | HA 類型 |
| --- | --- | --- |
| Lights 燈光 | 開關、亮度、色溫、顏色 | light |
| Climate 空調 | 冷氣、暖氣、恆溫器 | climate |
| Fans 風扇 | 開關、風速、擺頭、方向、預設模式 | fan |
| Humidifier 加溼／除溼機 | 尚未定義 | humidifier |
| Cover 窗簾／捲簾 | 開關或調整位置 | cover |
| Vacuum 掃地機器人 | 開始、暫停、回充、定點清掃 | vacuum |

## 遙控器範本

這類範本把紅外線或 2.4G 遙控器搬到旋鈕上，由多個一般 control 拼成，不對應單一 HA 家電類型。

以吸頂燈遙控器為例，內容包含：

- 開、關
- 小夜燈
- 切換模式
- 亮度增減
- 色溫增減
