# 容器：全螢幕 UI

程式裡的名稱：`container-overlay`。把外圈、中間和按鈕放在正確的位置，負責進場和退場，並分辨點到中間還是按鈕。

<img src="../../parts.svg" width="660" alt="外圈、中間、按鈕，以及組合後的樣子">

## 進場和退場

所有外圈的進場和退場都相同，下方跟著一起移動：

<img src="enter-frames.svg" width="660" alt="外圈進場的四個瞬間：0、50、100、150 ms">

- **進場：** 外圈和按鈕從螢幕邊緣外滑進來，150 ms。中間的內容立即出現，不用等動畫。
- **退場：** 往外滑出去，100 ms。

規則見 [animation.md](../../../../../spec/device/animation.md#全螢幕-ui-的進場和退場)。

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 外圈 | 外半徑 180，寬 34，從 210° 到 150°，共 300° |
| 中間 | 半徑 144，黑色 |
| 外圈、中間和按鈕之間 | 2 px 的分隔線 |
| 下方的按鈕 | 外半徑 180，寬 66，角度 180°，寬度 60° |
| 要給的資料 | 用哪一種外圈、中間和按鈕 |
| 回報 | 點了中間、點了按鈕 |

## 使用者

這張表由 `build.py` 產生。改了這個元件，表裡的畫面都會一起改變。

<!-- used-by container-overlay -->

| 使用者 | 畫面 |
| --- | --- |
| [Slider](../../../control/slider/README.md) | [Slider，勾選 Immediately-Apply](../../../control/slider/full-screen.svg)、[Slider，不勾選 Immediately-Apply](../../../control/slider/apply.svg)、[Slider，目標溫度](../../../control/slider/temperature.svg)、[Slider，色溫](../../../control/slider/color-temperature.svg) |
| [Select、Text-select](../../../control/select/README.md) | [Select 和 Text-select，勾選 Immediately-Apply](../../../control/select/full-screen.svg)、[Select，第一個選項](../../../control/select/first.svg)、[Select，最後一個選項](../../../control/select/last.svg)、[Select，選項超過 10 個](../../../control/select/many.svg)、[Select 和 Text-select，不勾選 Immediately-Apply](../../../control/select/apply.svg) |
| [Color](../../../control/color/README.md) | [Color，勾選 Immediately-Apply](../../../control/color/full-screen.svg)、[Color，不勾選 Immediately-Apply](../../../control/color/apply.svg) |
| [Switch](../../../control/switch/README.md) | [Switch，開啟](../../../control/switch/on.svg)、[Switch，關閉](../../../control/switch/off.svg) |
| [Button](../../../control/button/README.md) | [Button，按住時](../../../control/button/hold.svg)、[Button，觸發時](../../../control/button/trigger.svg) |
| [Plus / Minus Slider](../../../control/plus-minus/README.md) | [Plus / Minus Slider，還沒轉動](../../../control/plus-minus/full-screen.svg)、[Plus / Minus Slider，往右轉一格](../../../control/plus-minus/increase.svg) |
| [Date、Time、Datetime](../../../control/date-time/README.md) | [Date，選到月](../../../control/date-time/date.svg)、[Date，改年份](../../../control/date-time/year.svg)、[Time，選到小時](../../../control/date-time/time.svg)、[Datetime，選到分鐘](../../../control/date-time/datetime.svg) |
| [設定與小工具](../../../settings/README.md) | [設定清單，亮度](../../../settings/menu.svg)、[設定清單，音量](../../../settings/menu-volume.svg)、[螢幕亮度](../../../settings/brightness.svg)、[音量](../../../settings/volume.svg)、[關閉螢幕](../../../settings/screen-off.svg)、[後台網址](../../../settings/address.svg) |
| [倒數計時](../../../apps/countdown/README.md) | [倒數計時，設定時間](../../../apps/countdown/set.svg)、[倒數計時，設定長時間](../../../apps/countdown/set-long.svg)、[倒數計時，倒數中](../../../apps/countdown/running.svg)、[倒數計時，暫停](../../../apps/countdown/paused.svg)、[倒數計時，精確調整分鐘](../../../apps/countdown/held.svg)、[倒數計時，從 1 分鐘加到 2 分鐘](../../../apps/countdown/more.svg)、[倒數計時，下次再加到 3 分鐘](../../../apps/countdown/more-again.svg)、[倒數計時，時間到](../../../apps/countdown/alert.svg) |
| [連線中](../../../system/connecting/README.md) | [開機連線中](../../../system/connecting/full-screen.svg) |
| [尚未設定](../../../system/not-configured/README.md) | [還沒有任何 page](../../../system/not-configured/full-screen.svg) |

<!-- end -->

[回到容器](../README.md)
