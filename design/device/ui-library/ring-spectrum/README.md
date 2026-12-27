# 外圈：光譜

程式裡的名稱：`ring-spectrum`。表示在一段連續顏色裡的位置，可以用旋鈕改變。顏色本身就是選項，所以沒有亮色和暗色的分別。

<img src="states.svg" width="494" alt="光譜的各種狀態">

## 狀態

- **查看：** 白色指針在目前的顏色上。
- **轉動：** 只有指針移動，顏色不動。
- **到底：** 指針變紅一下，數值停在那裡，不會繞回另一端。

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 外圈 | 外半徑 178，寬 32，從 211° 到 149°，共 298° |
| 指針 | 白色，8°，寬 46，四周留一圈背景色 |
| 要給的資料 | 整段顏色、目前位置的比例 |

共同的規則見 [UI library](../README.md#外圈)，進場和退場見 [container-overlay](../container-overlay/README.md)。

## 使用者

這張表由 `build.py` 產生。改了這個元件，表裡的畫面都會一起改變。

<!-- used-by ring-spectrum -->

| 使用者 | 畫面 |
| --- | --- |
| [Slider](../../control/slider/README.md) | [Slider，色溫](../../control/slider/color-temperature.svg) |
| [Color](../../control/color/README.md) | [Color，勾選 Immediately-Apply](../../control/color/full-screen.svg)、[Color，不勾選 Immediately-Apply](../../control/color/apply.svg) |

<!-- end -->

[回到 UI library](../README.md)
