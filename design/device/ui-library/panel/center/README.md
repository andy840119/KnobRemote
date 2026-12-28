# Panel：中心

程式裡的名稱：`panel-center`。Panel 正中央的 control。

<img src="states.svg" width="827" alt="中心的各種狀態">

- **關閉：** 同色相的暗色。
- **開啟：** 整塊填滿，黑字。
- **依數值填滿：** 從下往上，填滿的顏色比「開啟」暗。

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 圓 | 半徑 112，和外圈之間是 2 px 的分隔線 |
| 圖示 | 80，有單位的數值用 64 |
| 文字 | 40，數值用 64 |
| 目前的 control | 白色外框，寬 5 |
| 要給的資料 | 顏色、圖示、一行字或數值、開或關、填滿的比例（選填） |

## 使用者

這張表由 `build.py` 產生。改了這個元件，表裡的畫面都會一起改變。

<!-- used-by panel-center -->

| 使用者 | 畫面 |
| --- | --- |
| [Panel](../../../panel/README.md) | [Lights panel，燈光開啟](../../../panel/lights.svg)、[Lights panel，燈光關閉](../../../panel/lights-off.svg)、[Lights panel，Knob UX，目前的 control 是亮度](../../../panel/lights-knob-ux.svg)、[Lights panel，Knob UX，目前的 control 是開關](../../../panel/lights-knob-ux-center.svg)、[Climate panel](../../../panel/climate.svg)、[吸頂燈遙控器 panel，共兩個 panel](../../../panel/ceiling-light-remote.svg) |
| [已斷線](../../../system/offline/README.md) | [Panel，已斷線](../../../system/offline/panel.svg) |

<!-- end -->

[回到Panel](../README.md)
