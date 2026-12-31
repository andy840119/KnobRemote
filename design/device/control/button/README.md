# Button

執行一個動作，例如情境或 script。

規則以 [spec/device/controls.md](../../../../spec/device/controls.md) 為準，設定項目見 [spec/model/control.md](../../../../spec/model/control.md)。

## 放在 panel 的樣式

<img src="panel.svg" width="827" alt="Button 在 panel 的五種位置">

- 放在外圈時只有圖示，放在中心時加上名稱。
- 沒有開和關的狀態，一律用暗色。

## 操作

| 操作 | Normal UX | Knob UX |
| --- | --- | --- |
| 普通操作 | 點一下 control，直接觸發 | 短碰任意位置，直接觸發 |
| 快速操作 | 按住 control，轉一格觸發 | 按住任意位置，轉一格觸發 |
| 直接轉旋鈕 | 是主要 control 時，轉第一格時觸發 | 切換目前的 control |

往左或往右轉都一樣。一次按住只觸發一次。

## 全螢幕 UI：點一下

<img src="steps.svg" width="827" alt="點一下 Button：立即送出、外圈亮起、淡出中、回到細圈、自動關閉後">

動作先送出，外圈再亮一下並淡出，約 0.35 秒後關閉。沒有東西移動，因為移動的光圈在實機螢幕上不清楚。播放時仍然可以操作下面的畫面。

## 全螢幕 UI：按住並轉旋鈕

<img src="steps-hold.svg" width="494" alt="按住 Button 並轉旋鈕：按住時顯示提示、轉一格觸發、放開後">

沒有轉動就放開時，不會觸發。

## Immediately-Apply

Button 沒有這個選項，也沒有 OK、返回和打勾。避免重複觸發的規則見 [Button 的回饋](../../../../spec/device/controls.md#button-的回饋)。

## 使用的共用元件

<!-- patterns-of control/button/ -->

| 分類 | 共用元件 |
| --- | --- |
| 容器 | [全螢幕 UI](../../ui-library/container/overlay/README.md) `container-overlay` |
| 外圈 | [觸發](../../ui-library/ring/trigger/README.md) `ring-trigger` |
| 中間 | [大圖示](../../ui-library/middle/icon/README.md) `middle-icon` |

<!-- end -->

[回到裝置畫面設計](../../README.md)
