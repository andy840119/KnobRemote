# Panel：整個 panel

程式裡的名稱：`panel-layout`。依角度和寬度排好[區塊](../segment/README.md)和[中心](../center/README.md)，下方是 [back button](../../ring-bottom/button/README.md)。

<img src="../../../panel/lights.svg" width="160" alt="Lights panel"> <img src="../../../panel/ceiling-light-remote.svg" width="160" alt="吸頂燈遙控器 panel">

只有一個 panel 時，下方只有[按鈕](../../ring-bottom/button/README.md)。有兩個以上時，再把 [ring-page](../../ring/page/README.md) 疊在按鈕的下緣，標示目前是第幾個。

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 區塊和中心之間 | 2 px 的分隔線，粗細一致 |
| 要給的資料 | 每個 control 的位置和內容、總共幾個 panel、目前第幾個 |
| 回報 | 點了或按住哪一個 control、點了 back button |

## 使用者

這張表由 `build.py` 產生。改了這個元件，表裡的畫面都會一起改變。

<!-- used-by panel-layout -->

| 使用者 | 畫面 |
| --- | --- |
| [Panel](../../../panel/README.md) | [Lights panel，燈光開啟](../../../panel/lights.svg)、[Lights panel，燈光關閉](../../../panel/lights-off.svg)、[Lights panel，Knob UX，目前的 control 是亮度](../../../panel/lights-knob-ux.svg)、[Lights panel，Knob UX，目前的 control 是開關](../../../panel/lights-knob-ux-center.svg)、[Climate panel](../../../panel/climate.svg)、[吸頂燈遙控器 panel，共兩個 panel](../../../panel/ceiling-light-remote.svg) |
| [已斷線](../../../system/offline/README.md) | [Panel，已斷線](../../../system/offline/panel.svg) |

<!-- end -->

[回到Panel](../README.md)
