# 外圈：選項

程式裡的名稱：`ring-options`。表示在幾個選項裡選到哪一個，可以用旋鈕改變。刻度集中在右側，每個選項一條，各有自己的顏色。

<img src="states.svg" width="660" alt="選項的各種狀態">

## 狀態

- **查看：** 目前的選項比較長、比較亮，其他的比較短、比較暗。
- **轉動：** 往右轉時，亮的那一條往下移。前一條縮短、下一條變長，和中間的底色同時改變。
- **到底：** 目前的那一條變紅一下，不會繞回另一端。
- **超過 10 個：** 最多顯示 10 條。目前的選項到倒數第三條時，整排刻度跟著移動；沒有位置的那一條直接滑到螢幕外，新的從另一端滑進來。

## 尺寸和參數

| 項目 | 數值 |
| --- | --- |
| 位置 | 以正右方 90° 為中心，每 11° 一條，最多 10 條 |
| 一般刻度 | 外半徑 178，寬 20，4.4°，選項顏色的 60% |
| 目前的刻度 | 寬 40，8°，選項的顏色 |
| 移動的時間 | 200 ms，見 [animation.md](../../../../spec/device/animation.md#切換選項) |
| 指針 | 沒有，長的那一條就是目前的位置 |
| 要給的資料 | 每個選項的顏色、目前第幾個 |

共同的規則見 [UI library](../README.md#外圈)，進場和退場見 [container-overlay](../container-overlay/README.md)。

## 使用者

這張表由 `build.py` 產生。改了這個元件，表裡的畫面都會一起改變。

<!-- used-by ring-options -->

| 使用者 | 畫面 |
| --- | --- |
| [Select、Text-select](../../control/select/README.md) | [Select 和 Text-select，勾選 Immediately-Apply](../../control/select/full-screen.svg)、[Select，第一個選項](../../control/select/first.svg)、[Select，最後一個選項](../../control/select/last.svg)、[Select，選項超過 10 個](../../control/select/many.svg)、[Select 和 Text-select，不勾選 Immediately-Apply](../../control/select/apply.svg) |
| [設定與小工具](../../settings/README.md) | [設定與小工具，亮度](../../settings/list.svg)、[設定與小工具，聲音](../../settings/list-sound.svg)、[設定與小工具，倒數](../../settings/list-countdown.svg) |

<!-- end -->

[回到 UI library](../README.md)
