# 中間：大圖示

程式裡的名稱：`middle-icon`。一個大圖示和一行字，用在沒有數值的動作。

<img src="states.svg" width="660" alt="大圖示的各種狀態">

Switch 開啟時整個畫面填滿顏色，圖示和文字用黑色。Plus / Minus Slider 在左右另外放 − 和 ＋。

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 圖示 | 80 到 120，水平置中 |
| 文字 | 40，放不下時用「…」截斷 |
| 要給的資料 | 圖示、文字、顏色 |

## 使用者

這張表由 `build.py` 產生。改了這個元件，表裡的畫面都會一起改變。

<!-- used-by middle-icon -->

| 使用者 | 畫面 |
| --- | --- |
| [Switch](../../../control/switch/README.md) | [Switch，開啟](../../../control/switch/on.svg)、[Switch，關閉](../../../control/switch/off.svg) |
| [Button](../../../control/button/README.md) | [Button，按住時](../../../control/button/hold.svg)、[Button，觸發時](../../../control/button/trigger.svg) |
| [Plus / Minus Slider](../../../control/plus-minus/README.md) | [Plus / Minus Slider，還沒轉動](../../../control/plus-minus/full-screen.svg)、[Plus / Minus Slider，往右轉一格](../../../control/plus-minus/increase.svg) |

<!-- end -->

[回到中間](../README.md)
