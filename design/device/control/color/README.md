# Color

調整燈光的色相。飽和度和亮度用 [Slider](../slider/README.md) 調整。

規則以 [spec/device/controls.md](../../../../spec/device/controls.md) 為準，設定項目見 [spec/model/control.md](../../../../spec/model/control.md)。

## 放在 panel 的樣式

<img src="panel.svg" width="827" alt="Color 在 panel 的五種位置">

- 放在外圈時，用圓點顯示目前的顏色。
- 放在中心時，整塊就是目前的顏色，圖示自動用黑色或白色。

## 操作

| 操作 | Normal UX | Knob UX |
| --- | --- | --- |
| 普通操作 | 點一下 control，打開後轉旋鈕改變色相 | 短碰任意位置，打開後轉旋鈕改變色相 |
| 快速操作 | 按住 control 並轉旋鈕 | 按住任意位置並轉旋鈕 |
| 直接轉旋鈕 | Color 是主要 control 時，直接改變色相 | Color 是目前的 control 時，直接改變色相 |

往右轉是外圈順時針的方向，往左轉是逆時針的方向。

## 全螢幕 UI：勾選 Immediately-Apply

<img src="steps.svg" width="660" alt="Color，勾選 Immediately-Apply：操作前、打開、轉動時立即送出、關閉後">

- **轉動時：** 立即送出，家電跟著改變。
- **關閉：** 點任意位置都等於點 OK。快速操作放開後關閉，直接轉旋鈕則在停止 2 秒後關閉。

## 全螢幕 UI：不勾選 Immediately-Apply

<img src="steps-apply.svg" width="660" alt="Color，不勾選 Immediately-Apply：打開、轉動後出現打勾、點中間送出、點返回不送出">

- **剛打開：** 底部是「返回」。數值還沒改變，所以沒有打勾。
- **轉動後：** 右下角出現打勾，家電還沒改變。
- **送出：** 點中間任何地方，Knob UX 短碰任意位置。
- **不送出：** 點「返回」或上滑。
- 轉動過再放開手指時，畫面會留著，等使用者選擇。沒有轉動就放開，則直接關閉。

## 兩種設定的差別

| | 勾選 | 不勾選 |
| --- | --- | --- |
| 送出的時間 | 轉動時 | 點中間時 |
| 底部的按鈕 | OK | 返回 |
| 右下角的打勾 | 沒有 | 數值改變後出現 |
| 中間的內容 | 相同的大小和位置 | 相同的大小和位置 |

中間的圓形色塊是選到的顏色，和 panel 的中心一樣大，沒有數值。周圍是同色相的暗色。打勾壓在色塊邊緣，所以多一圈背景色的外框。

色相環把 0–360 的色相排在 298° 裡，底部留給按鈕。

## 使用的共用元件

<!-- patterns-of control/color/ -->

| 分類 | 共用元件 |
| --- | --- |
| 容器 | [全螢幕 UI](../../ui-library/container/overlay/README.md) `container-overlay` |
| 外圈 | [光譜](../../ui-library/ring/spectrum/README.md) `ring-spectrum` |
| 外圈下方 | [按鈕](../../ui-library/ring-bottom/button/README.md) `ring-bottom-button` |
| 中間 | [色塊](../../ui-library/middle/color/README.md) `middle-color`、[打勾](../../ui-library/middle/check/README.md) `middle-check` |

<!-- end -->

[回到裝置畫面設計](../../README.md)
