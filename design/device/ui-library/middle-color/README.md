# 中間：色塊

程式裡的名稱：`middle-color`。一個標題和一個圓形色塊，表示選到的顏色。

<img src="states.svg" width="327" alt="色塊的各種狀態">

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 色塊 | 半徑 106，和 panel 的中心相同，四周留 6 的背景色 |
| 標題 | 24，Y 56 |
| 底色 | 選到的顏色混入 8% |
| 要給的資料 | 標題、顏色 |

## 使用者

這張表由 `build.py` 產生。改了這個元件，表裡的畫面都會一起改變。

<!-- used-by middle-color -->

| 使用者 | 畫面 |
| --- | --- |
| [Color](../../control/color/README.md) | [Color，勾選 Immediately-Apply](../../control/color/full-screen.svg)、[Color，不勾選 Immediately-Apply](../../control/color/apply.svg) |

<!-- end -->

[回到 UI library](../README.md)
