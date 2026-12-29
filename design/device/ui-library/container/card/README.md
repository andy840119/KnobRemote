# 容器：卡片

程式裡的名稱：`container-card`。蓋在變暗的 panel 上的圓形卡片，用在只能看的內容。點卡片外面會關閉。

<img src="states.svg" width="327" alt="卡片的各種狀態">

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 卡片 | 半徑 138，四周是 2 px 的分隔線 |
| 底色 | 「開啟的區塊」的顏色混入 30%，和 Select 目前的項目一樣；沒有顏色時用灰色 |
| 後面的 panel | 不透明度 30% |
| 要給的資料 | 卡片裡的內容、顏色 |
| 回報 | 點了卡片、點了外面 |

## 使用者

這張表由 `build.py` 產生。改了這個元件，表裡的畫面都會一起改變。

<!-- used-by container-card -->

| 使用者 | 畫面 |
| --- | --- |
| [Sensor](../../../control/sensor/README.md) | [Sensor](../../../control/sensor/full-screen.svg) |
| [Binary Sensor](../../../control/binary-sensor/README.md) | [Binary Sensor](../../../control/binary-sensor/full-screen.svg) |
| [Event](../../../control/event/README.md) | [Event](../../../control/event/full-screen.svg) |
| [Device tracker](../../../control/device-tracker/README.md) | [Device tracker](../../../control/device-tracker/full-screen.svg) |
| [Weather](../../../control/weather/README.md) | [Weather](../../../control/weather/full-screen.svg) |

<!-- end -->

[回到容器](../README.md)
