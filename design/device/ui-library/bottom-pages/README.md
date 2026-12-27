# 下方：第幾個 page

程式裡的名稱：`bottom-pages`。Home 的下緣。每個 page 一條刻度，白色的長刻度是目前的 page。沒有底色，也不能點。刻度長 18，目前的長 32；每 9° 一條，超過 12 個 page 時自動變密，總寬不超過 110°。

<img src="states.svg" width="494" alt="第幾個 page的各種狀態">

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 位置 | 外半徑 178，總寬最多 110° |
| 點了之後 | 不能點 |
| 要給的資料 | 總共幾個 page、目前第幾個 |

## 使用者

這張表由 `build.py` 產生。改了這個元件，表裡的畫面都會一起改變。

<!-- used-by bottom-pages -->

| 使用者 | 畫面 |
| --- | --- |
| [Home](../../home/README.md) | [燈光](../../home/light.svg)、[燈光關閉](../../home/light-off.svg)、[冷氣](../../home/climate.svg)、[情境](../../home/button.svg)、[燈光，圖示在左](../../home/light-icon-left.svg)、[燈光關閉，圖示在左](../../home/light-off-icon-left.svg)、[冷氣，圖示在左](../../home/climate-icon-left.svg)、[情境，圖示在左](../../home/button-icon-left.svg)、[切換 info card，實際速度](../../home/switch.svg) |
| [已斷線](../../system/offline/README.md) | [Home，已斷線](../../system/offline/home.svg) |

<!-- end -->

[回到 UI library](../README.md)
