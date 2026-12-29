# 中間：讀數

程式裡的名稱：`middle-reading`。上排是小圖示和標題，下面一個大字，用在只能看的內容。

<img src="states.svg" width="494" alt="讀數的各種狀態">

天氣在最下面多一行天氣的名稱和溫度。

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 圖示 | 40，天氣用 48 |
| 標題 | 24，在圖示右邊，整排置中 |
| 數值 | 96，太長時用 64 |
| 文字 | 40，太長時用「…」截斷 |
| 要給的資料 | 圖示、標題、數值和單位或文字、顏色 |

## 使用者

這張表由 `build.py` 產生。改了這個元件，表裡的畫面都會一起改變。

<!-- used-by middle-reading -->

| 使用者 | 畫面 |
| --- | --- |
| [Sensor](../../../control/sensor/README.md) | [Sensor](../../../control/sensor/full-screen.svg) |
| [Binary Sensor](../../../control/binary-sensor/README.md) | [Binary Sensor](../../../control/binary-sensor/full-screen.svg) |
| [Event](../../../control/event/README.md) | [Event](../../../control/event/full-screen.svg) |
| [Device tracker](../../../control/device-tracker/README.md) | [Device tracker](../../../control/device-tracker/full-screen.svg) |
| [Weather](../../../control/weather/README.md) | [Weather](../../../control/weather/full-screen.svg) |

<!-- end -->

[回到中間](../README.md)
