# 容器：Info card

程式裡的名稱：`container-info-card`。依後台設定的位置放好圖示和文字，背景是 page 的顏色。

<img src="../../../home/light.svg" width="160" alt="排版的例子：圖示在上"> <img src="../../../home/light-icon-left.svg" width="160" alt="排版的例子：圖示在左">

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 項目 | 位置、大小和文字大小由使用者在後台決定，見 [info-card.md](../../../../../spec/model/info-card.md) |
| Page 的刻度 | [ring-page](../../ring/page/README.md) |
| 要給的資料 | 項目清單、page 的顏色 |

## 使用者

這張表由 `build.py` 產生。改了這個元件，表裡的畫面都會一起改變。

<!-- used-by container-info-card -->

| 使用者 | 畫面 |
| --- | --- |
| [Home](../../../home/README.md) | [燈光](../../../home/light.svg)、[燈光關閉](../../../home/light-off.svg)、[冷氣](../../../home/climate.svg)、[情境](../../../home/button.svg)、[燈光，圖示在左](../../../home/light-icon-left.svg)、[燈光關閉，圖示在左](../../../home/light-off-icon-left.svg)、[冷氣，圖示在左](../../../home/climate-icon-left.svg)、[情境，圖示在左](../../../home/button-icon-left.svg)、[切換 info card，實際速度](../../../home/switch.svg) |
| [倒數計時](../../../apps/countdown/README.md) | [倒數計時，在 Home 上方](../../../apps/countdown/home.svg) |

<!-- end -->

[回到容器](../README.md)
