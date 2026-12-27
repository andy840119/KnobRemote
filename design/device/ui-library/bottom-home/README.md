# 下方：回 Home

程式裡的名稱：`bottom-home`。Panel 的 back button。Page 有兩個以上的 panel 時，下緣多一排刻度，白色的長刻度是目前的 panel。只有一個 panel 時只有圖示。刻度每 9° 一條，長 10，目前的長 16。

<img src="states.svg" width="494" alt="回 Home的各種狀態">

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 位置 | 外半徑 178，寬 64，角度 180°，寬度 60°，貼齊螢幕底部 |
| 點了之後 | 回 Home |
| 要給的資料 | 總共幾個 panel、目前第幾個 |

## 使用者

這張表由 `build.py` 產生。改了這個元件，表裡的畫面都會一起改變。

<!-- used-by bottom-home -->

| 使用者 | 畫面 |
| --- | --- |
| [Panel](../../panel/README.md) | [Lights panel，燈光開啟](../../panel/lights.svg)、[Lights panel，燈光關閉](../../panel/lights-off.svg)、[Lights panel，Knob UX，目前的 control 是亮度](../../panel/lights-knob-ux.svg)、[Lights panel，Knob UX，目前的 control 是開關](../../panel/lights-knob-ux-center.svg)、[Climate panel](../../panel/climate.svg)、[吸頂燈遙控器 panel，共兩個 panel](../../panel/ceiling-light-remote.svg) |
| [已斷線](../../system/offline/README.md) | [Panel，已斷線](../../system/offline/panel.svg) |

<!-- end -->

[回到 UI library](../README.md)
