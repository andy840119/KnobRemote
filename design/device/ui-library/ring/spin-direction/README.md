# 外圈：旋轉方向

程式裡的名稱：`ring-spin-direction`。旋鈕每轉一格就觸發，表示往哪一邊轉，不表示數值。用在不知道目前數值的時候。

<img src="states.svg" width="494" alt="旋轉方向的各種狀態">

## 狀態

- **等待：** 左右兩半都是暗色。
- **往右或往左一格：** 那一邊的半圈亮一下。連續轉動時，每一格都重新亮。

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 左半圈 | 從 210° 到 0°，寬 34 |
| 右半圈 | 從 0° 到 150°，寬 34 |
| 中間 | 2 px 的分隔線 |
| 到底 | 沒有，因為不知道範圍 |
| 要給的資料 | 轉動的方向、顏色 |

共同的規則見[外圈](../README.md)，進場和退場見[全螢幕 UI](../../container/overlay/README.md)。

## 使用者

這張表由 `build.py` 產生。改了這個元件，表裡的畫面都會一起改變。

<!-- used-by ring-spin-direction -->

| 使用者 | 畫面 |
| --- | --- |
| [Plus / Minus Slider](../../../control/plus-minus/README.md) | [Plus / Minus Slider，還沒轉動](../../../control/plus-minus/full-screen.svg)、[Plus / Minus Slider，往右轉一格](../../../control/plus-minus/increase.svg) |

<!-- end -->

[回到外圈](../README.md)
