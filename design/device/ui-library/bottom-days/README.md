# 下方：第幾天

程式裡的名稱：`bottom-days`。天氣卡片的下緣，不是螢幕的下緣。每一天一條刻度，白色的長刻度是目前的那天。刻度長 12，目前的長 22，每 10° 一條，外半徑 132。

<img src="states.svg" width="327" alt="第幾天的各種狀態">

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 位置 | 卡片的下緣，外半徑 132 |
| 點了之後 | 不能點 |
| 要給的資料 | 總共幾天、目前第幾天 |

## 使用者

這張表由 `build.py` 產生。改了這個元件，表裡的畫面都會一起改變。

<!-- used-by bottom-days -->

| 使用者 | 畫面 |
| --- | --- |
| [Weather](../../control/weather/README.md) | [Weather](../../control/weather/full-screen.svg) |

<!-- end -->

[回到 UI library](../README.md)
