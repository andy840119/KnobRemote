# Weather

顯示目前的天氣和預報。

規則以 [spec/device/controls.md](../../../spec/device/controls.md) 為準，設定項目見 [spec/model/control.md](../../../spec/model/control.md)。

## 放在 panel 的樣式

<img src="weather-panel.svg" width="100%" alt="Weather 在 panel 的五種位置">

- 唯讀元件用灰底，和可以操作的 control 分開。
- 顯示目前的天氣圖示和溫度。放在中心時，多顯示天氣的名稱。

## 操作

| 操作 | Normal UX | Knob UX |
| --- | --- | --- |
| 普通操作 | 點一下 control 顯示，點外面區域關閉 | 短碰任意位置顯示，再短碰一次關閉 |
| 快速操作 | 按住時顯示，放開後關閉 | 按住時顯示，放開後關閉 |

轉旋鈕沒有作用。

## 全螢幕 UI

<img src="weather.svg" width="240" alt="Weather：目前天氣和三天預報">

上半部是目前的天氣，下半部是接下來三天的預報。

## Immediately-Apply

只能看，沒有這個選項。

[回到所有畫面](../README.md)
