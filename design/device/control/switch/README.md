# Switch

開或關。

規則以 [spec/device/controls.md](../../../../spec/device/controls.md) 為準，設定項目見 [spec/model/control.md](../../../../spec/model/control.md)。

## 放在 panel 的樣式

<img src="panel.svg" width="827" alt="Switch 在 panel 的五種位置，開啟">

<img src="panel-off.svg" width="827" alt="Switch 在 panel 的五種位置，關閉">

- 開啟時整塊填滿，關閉時用同色相的暗色。
- 預設顯示名稱，因為顏色和圖示已經看得出開或關。
- 名稱超過兩個中文字時，放在外圈左右兩側會放不下，只顯示圖示。

## 操作

| 操作 | Normal UX | Knob UX | 送出的時間 |
| --- | --- | --- | --- |
| 普通操作 | 點一下 control，切換狀態 | 短碰任意位置，切換狀態 | 立即 |
| 快速操作 | 按住 control，往右轉開、往左轉關 | 按住任意位置，往右轉開、往左轉關 | 放開時 |
| 直接轉旋鈕 | 是主要 control 時，往右開、往左關 | 切換目前的 control | 立即 |

## 全螢幕 UI：點一下

<img src="steps.svg" width="494" alt="點一下 Switch：操作前、立即送出並顯示新的狀態、自動關閉後">

全螢幕 UI 顯示新的狀態，閃一下就關閉。

## 全螢幕 UI：按住並轉旋鈕

<img src="steps-hold.svg" width="494" alt="按住 Switch 並轉旋鈕：按住、往右轉、放開後送出">

轉動時只改畫面，放開後才送出最後的狀態。沒有轉動就放開時，不改變狀態。

## Immediately-Apply

Switch 沒有這個選項，也沒有 OK、返回和打勾。

## 使用的共用元件

<!-- patterns-of control/switch/ -->

| 分類 | 共用元件 |
| --- | --- |
| 容器 | [全螢幕 UI](../../ui-library/container/overlay/README.md) `container-overlay` |
| 外圈 | [觸發](../../ui-library/ring/trigger/README.md) `ring-trigger` |
| 中間 | [大圖示](../../ui-library/middle/icon/README.md) `middle-icon` |

<!-- end -->

[回到裝置畫面設計](../../README.md)
