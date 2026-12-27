# Event

顯示最近一次發生的事件，例如按了哪種按鍵。

規則以 [spec/device/controls.md](../../../spec/device/controls.md) 為準，設定項目見 [spec/model/control.md](../../../spec/model/control.md)。

## 放在 panel 的樣式

<img src="event-panel.svg" width="100%" alt="Event 在 panel 的五種位置">

- 唯讀元件用灰底，和可以操作的 control 分開。
- 預設顯示狀態。
- 放在中心時顯示事件的名稱。外圈空間小，改成顯示多久以前發生。

## 操作

| 操作 | Normal UX | Knob UX |
| --- | --- | --- |
| 普通操作 | 點一下 control 顯示，點外面區域關閉 | 短碰任意位置顯示，再短碰一次關閉 |
| 快速操作 | 按住時顯示，放開後關閉 | 按住時顯示，放開後關閉 |

轉旋鈕沒有作用。

## 全螢幕 UI

<img src="event-states.svg" width="100%" alt="Event：剛發生、三分鐘前">

上排是圖示和多久以前發生，下面是事件。名稱不顯示，因為是從 panel 上那個 control 打開的。常見的事件由裝置翻譯，自訂的事件名稱照原文顯示。

## Immediately-Apply

只能看，沒有這個選項。

[回到所有畫面](../README.md)
