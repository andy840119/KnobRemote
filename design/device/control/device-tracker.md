# Device tracker

顯示裝置在哪裡、是否在家。

規則以 [spec/device/controls.md](../../../spec/device/controls.md) 為準，設定項目見 [spec/model/control.md](../../../spec/model/control.md)。

## 放在 panel 的樣式

<img src="device-tracker-panel.svg" width="100%" alt="Device tracker 在 panel 的五種位置">

- 唯讀元件用灰底，和可以操作的 control 分開。
- 預設顯示狀態。
- 圖示跟著是否在家改變。

## 操作

| 操作 | Normal UX | Knob UX |
| --- | --- | --- |
| 普通操作 | 點一下 control 顯示，點外面區域關閉 | 短碰任意位置顯示，再短碰一次關閉 |
| 快速操作 | 按住時顯示，放開後關閉 | 按住時顯示，放開後關閉 |

轉旋鈕沒有作用。

## 全螢幕 UI

<img src="device-tracker-states.svg" width="100%" alt="Device tracker：在家、不在家">

上排是圖示和名稱，下面是位置。在家時是房子的圖示，不在家時是位置的圖示。HA 傳來的 `home` 和 `not_home` 由裝置翻譯，其他區域顯示它的名稱。

## Immediately-Apply

只能看，沒有這個選項。

[回到所有畫面](../README.md)
