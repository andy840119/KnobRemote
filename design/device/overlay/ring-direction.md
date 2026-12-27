# 外圈：方向

程式裡的名稱：`ring-direction`。表示往哪邊轉了一格，不表示數值。用在不知道目前數值的時候。

<img src="ring-direction.svg" width="100%" alt="方向的各種狀態">

## 狀態

- **等待：** 左右兩半都是暗色。
- **往右或往左一格：** 那一邊的半圈亮一下。連續轉動時，每一格都重新亮。

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 左半圈 | 從 211° 到 359°，寬 32 |
| 右半圈 | 從 1° 到 149°，寬 32 |
| 到底 | 沒有，因為不知道範圍 |
| 要給的資料 | 轉動的方向、顏色 |

共同的位置、進場和退場見 [全螢幕 UI 的共用樣式](README.md)。

## 使用者

這張表由 `build.py` 產生。改了這個樣式，表裡的畫面都會一起改變。

<!-- used-by ring-direction -->

| 使用者 | 畫面 |
| --- | --- |
| [Plus / Minus Slider](../control/plus-minus/README.md) | [Plus / Minus Slider，還沒轉動](../control/plus-minus/full-screen.svg)、[Plus / Minus Slider，往右轉一格](../control/plus-minus/increase.svg) |

<!-- end -->

[回到共用樣式](README.md)
