# Panel：區塊

程式裡的名稱：`panel-segment`。Panel 外圈的一段，一個 control 一塊。

<img src="states.svg" width="827" alt="區塊的各種狀態">

- **關閉：** 同色相的暗色。
- **開啟：** 整塊填滿，黑字。
- **依數值填滿：** 從逆時針那一端開始，填滿的顏色比「開啟」暗。

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 位置 | 外半徑 180，寬 66，角度和寬度由 [panel-layout.md](../../../../../spec/model/panel-layout.md) 決定 |
| 分隔線 | 2 px，兩邊各佔 1 px |
| 內容 | 圖示和一行字。左右兩側放不下時只留圖示 |
| 目前的 control | 白色外框，寬 5 |
| 要給的資料 | 角度、寬度、顏色、圖示、一行字、開或關、填滿的比例（選填） |

## 使用者

這張表由 `build.py` 產生。改了這個元件，表裡的畫面都會一起改變。

<!-- used-by panel-segment -->

| 使用者 | 畫面 |
| --- | --- |
| [Panel](../../../panel/README.md) | [Lights panel，燈光開啟](../../../panel/lights.svg)、[Lights panel，燈光關閉](../../../panel/lights-off.svg)、[Lights panel，Knob UX，目前的 control 是亮度](../../../panel/lights-knob-ux.svg)、[Lights panel，Knob UX，目前的 control 是開關](../../../panel/lights-knob-ux-center.svg)、[Climate panel](../../../panel/climate.svg)、[吸頂燈遙控器 panel，共兩個 panel](../../../panel/ceiling-light-remote.svg) |
| [已斷線](../../../system/offline/README.md) | [Panel，已斷線](../../../system/offline/panel.svg) |

<!-- end -->

[回到Panel](../README.md)
