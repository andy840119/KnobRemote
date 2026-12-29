# Weather

顯示目前的天氣和預報。

規則以 [spec/device/controls.md](../../../../spec/device/controls.md) 為準，設定項目見 [spec/model/control.md](../../../../spec/model/control.md)。

## 放在 panel 的樣式

<img src="panel.svg" width="827" alt="Weather 在 panel 的五種位置">

- 唯讀元件用灰底，和可以操作的 control 分開。
- 預設顯示狀態。
- 顯示目前的天氣圖示和溫度。

## 操作

| 操作 | Normal UX | Knob UX |
| --- | --- | --- |
| 普通操作 | 點一下 control 顯示，點外面區域關閉 | 短碰任意位置顯示，再短碰一次關閉 |
| 快速操作 | 按住時顯示，放開後關閉 | 按住時顯示，放開後關閉 |

快速操作時，按住並轉旋鈕也能換天。

## 全螢幕 UI

<img src="days.svg" width="827" alt="Weather：今天到第 5 天">

一次顯示一天。上排是天氣的圖示和日期，下面是溫度、天氣和最低溫。今天顯示目前的溫度，其他天顯示最高溫。

- **換天：** 轉旋鈕，往右是下一天。到底之後不會繞回另一端。
- **刻度：** 卡片下緣每一天一條，白色的長刻度是目前的那天。天數依 HA 提供的預報，圖裡是 5 天。

換天的動畫和[切換 info card](../../../../spec/device/animation.md#切換-info-card) 相同，只在卡片裡播放：

<img src="frames.svg" width="827" alt="換到下一天的五個瞬間：0、60、150、300、600 ms">

## 背景顏色

卡片的背景跟著那天的天氣改變，是那個顏色混入 30%，和其他唯讀元件一樣。

<img src="colors.svg" width="827" alt="晴、多雲、陰和霧、雨和大雨、閃電和雷雨">

<img src="colors-2.svg" width="660" alt="雪和冰雹、強風、晴朗的夜晚、劇烈天氣">

HA 的天氣狀態對應的名稱、圖示和色相，在 [build.py](../../source/build.py) 的 `WEATHER`。

## Immediately-Apply

只能看，沒有這個選項。

## 使用的共用元件

<!-- patterns-of control/weather/ -->

| 分類 | 共用元件 |
| --- | --- |
| 容器 | [卡片](../../ui-library/container/card/README.md) `container-card` |
| 外圈 | [Page](../../ui-library/ring/page/README.md) `ring-page` |
| 中間 | [讀數](../../ui-library/middle/reading/README.md) `middle-reading` |

<!-- end -->

[回到裝置畫面設計](../../README.md)
