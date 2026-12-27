# Plus / Minus Slider

每轉一格執行一次「增」或「減」的動作。適合遙控器這類不知道目前數值的裝置。

規則以 [spec/device/controls.md](../../../../spec/device/controls.md) 為準，設定項目見 [spec/model/control.md](../../../../spec/model/control.md)。

## 放在 panel 的樣式

<img src="panel.svg" width="827" alt="Plus / Minus Slider 在 panel 的五種位置">

- 看起來和 [Button](../button/README.md) 一樣，多一個小的 ± 符號，表示要用轉的。
- 不知道目前的數值，所以不顯示數值，也不填滿。

## 操作

| 操作 | Normal UX | Knob UX |
| --- | --- | --- |
| 普通操作 | 點一下 control，打開後轉旋鈕 | 短碰任意位置，打開後轉旋鈕 |
| 快速操作 | 按住 control 並轉旋鈕 | 按住任意位置並轉旋鈕 |
| 直接轉旋鈕 | 是主要 control 時，每格觸發一次 | 是目前的 control 時，每格觸發一次 |

## 全螢幕 UI

<img src="steps.svg" width="660" alt="Plus / Minus Slider：打開、往右轉一格、往左轉一格、關閉後">

- **轉動時：** 對應的符號和半圈外圈亮一下。每一格都立即送出。
- **關閉：** 點任意位置都等於點 OK。「−」和「＋」只是提示，不是按鈕。

## Immediately-Apply

沒有這個選項，一律和「勾選」相同。

## 使用的共用元件

<!-- patterns-of control/plus-minus/ -->

| 分類 | 共用元件 |
| --- | --- |
| 容器 | [全螢幕 UI](../../ui-library/container/overlay/README.md) `container-overlay` |
| 外圈 | [旋轉方向](../../ui-library/ring/spin-direction/README.md) `ring-spin-direction` |
| 外圈下方 | [按鈕](../../ui-library/ring-bottom/button/README.md) `ring-bottom-button` |
| 中間 | [大圖示](../../ui-library/middle/icon/README.md) `middle-icon` |

<!-- end -->

[回到裝置畫面設計](../../README.md)
