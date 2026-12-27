# Slider

調整一個連續的數值，例如亮度、色溫或目標溫度。

規則以 [spec/device/controls.md](../../../spec/device/controls.md) 為準，設定項目見 [spec/model/control.md](../../../spec/model/control.md)。

## 放在 panel 的樣式

<img src="slider-panel.svg" width="100%" alt="Slider 在 panel 的五種位置">

- 依數值填滿整個區塊。外圈從逆時針那一端開始填，中心從下往上填。
- 填滿的顏色比「開啟」的顏色暗，才不會和開啟的 Switch 混在一起。
- 交界有一小段亮線，標示目前的位置。
- 沒有數值時，例如燈關著，顯示「—」，不填滿。

## 操作

| 操作 | Normal UX | Knob UX |
| --- | --- | --- |
| 普通操作 | 點一下 control，打開後轉旋鈕調整數值 | 短碰任意位置，打開後轉旋鈕調整數值 |
| 快速操作 | 按住 control 並轉旋鈕 | 按住任意位置並轉旋鈕 |
| 直接轉旋鈕 | Slider 是主要 control 時，直接調整數值 | Slider 是目前的 control 時，直接調整數值 |

往右轉是增加，往左轉是減少。

## 全螢幕 UI：勾選 Immediately-Apply

<img src="slider-steps.svg" width="100%" alt="Slider，勾選 Immediately-Apply：操作前、打開、轉動時立即送出、關閉後">

- **轉動時：** 立即送出，家電跟著改變。
- **關閉：** 點任意位置都等於點 OK。快速操作放開後關閉，直接轉旋鈕則在停止 2 秒後關閉。

## 全螢幕 UI：不勾選 Immediately-Apply

<img src="slider-steps-apply.svg" width="100%" alt="Slider，不勾選 Immediately-Apply：打開、轉動後出現打勾、點中間送出、點返回不送出">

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
| 外圈的細縫 | 沒有 | 標示改變前的數值 |

## 不同的數值

<table><tr>
<td align="center" width="33%"><img src="slider-low.svg" width="240" alt="亮度低"><br>亮度低，底色也暗</td>
<td align="center" width="33%"><img src="slider-temperature.svg" width="240" alt="目標溫度"><br>目標溫度，底色固定</td>
<td align="center" width="33%"><img src="slider-color-temperature.svg" width="240" alt="色溫"><br>色溫，外圈和底色是冷暖色</td>
</tr></table>

## 使用的共用樣式

<!-- patterns-of control/slider.md -->

| 位置 | 共用樣式 |
| --- | --- |
| 外圈 | [量](../overlay/ring-level.md) `ring-level`、[光譜](../overlay/ring-spectrum.md) `ring-spectrum` |
| 下方 | [OK](../overlay/bottom.md#bottom-ok) `bottom-ok`、[返回和打勾](../overlay/bottom.md#bottom-apply) `bottom-apply` |

<!-- end -->

[回到所有畫面](../README.md)
