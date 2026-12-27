# Carousel：左右切換

程式裡的名稱：`carousel-slide`。換到前一個或下一個時，背景以斜線為界先到達，內容後到達。

<img src="../../../home/switch-frames.svg" width="827" alt="切換 info card 的五個瞬間：0、30、60、120、300 ms">

<img src="../../../control/weather/frames.svg" width="827" alt="天氣換到下一天的五個瞬間：0、30、60、120、300 ms">

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 斜線 | 和垂直線差 18°，上端偏右 |
| 時間 | 背景 200 ms，內容 300 ms，見 [animation.md](../../../../../spec/device/animation.md#切換-info-card) |
| 要給的資料 | 兩邊的背景顏色和內容、往哪個方向 |

## 使用者

- [Home](../../../home/README.md) 換 page，整個螢幕。
- [天氣](../../../control/weather/README.md)換天，只在卡片裡。

[回到Carousel](../README.md)
