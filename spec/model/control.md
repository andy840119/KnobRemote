# Control

可操作或唯讀的元件，放在 [panel](panel.md) 裡，也可以是 [info card](info-card.md) 的 control。

## 屬性

| 分組 | 屬性 | 說明 |
| --- | --- | --- |
| Info | ID、名稱、圖示、顯示名稱或狀態 | ID 自動產生。名稱留空時，使用 HA 的名稱。顯示的內容見[下方](#顯示名稱或狀態) |
| Control | 元件、entity ID，以及該元件自己的設定 | 見下方各元件的設定 |
| Layout | Type、角度、寬度 | 見 [panel-layout.md](panel-layout.md) |
| Theme | 配色 | 預設跟隨 page，見 [theme.md](theme.md) |

[Control group](control-group.md) 裡的 control 不能修改「Control」這一組。

## 顯示名稱或狀態

Control 在 panel 上除了圖示，只顯示名稱或狀態其中一個，因為空間不夠兩個都放。

| 元件 | 預設 |
| --- | --- |
| Switch | 名稱，因為顏色和圖示已經看得出開或關 |
| Button、Plus / Minus Slider | 固定是名稱，因為沒有狀態可以顯示 |
| 其他 | 狀態 |

這個設定只影響 panel，不影響全螢幕 UI 和 info card。

## 可操作元件

| 元件 | HA 類型 | 需要設定 | Immediately-Apply |
| --- | --- | --- | --- |
| Button | button，或任一 HA action，例如執行 script、觸發 automation | Button entity，或 HA action 與參數 | 不適用 |
| Switch | switch | Entity ID | 不適用 |
| Slider | number，或家電的數值 | Entity ID、要調整的項目（例如燈光的亮度、色溫或飽和度）、最小值、最大值、每格的變化量 | 有 |
| Plus / Minus Slider | 不限 | 增、減各一個 HA action | 沒有，一律立即送出 |
| Select | select，或家電的選項 | Entity ID、要調整的項目（例如空調的模式、風速，或燈光的特效） | 有 |
| Text-select | text | Entity ID、可選的文字清單 | 有 |
| Date | date、time、datetime | Entity ID | 沒有，一律按 Apply 才送出 |
| Color | light | Entity ID；只調整色相 | 有 |

- 亮度、色溫和飽和度各用一個 Slider。不做用手指在 X／Y 平面同時調整的元件，因為使用者很少一次調兩個參數，也難以盲操。
- 每格的變化量以旋鈕的一格為單位，見 [doc/hardware.md](../../doc/hardware.md#旋鈕刻度)。

## 唯讀元件

都需要設定 entity ID。Sensor 還能設定單位、小數位數，和要顯示的屬性（例如空調的 `current_temperature`，不設定時顯示狀態），不設定時使用 HA 的單位和原本的小數。不選圖示時，圖示跟著狀態改變。

| 元件 | 用途 | HA 類型 |
| --- | --- | --- |
| Sensor | 數值或文字 | sensor |
| Binary Sensor | 兩種狀態：有／無、開／關 | binary_sensor |
| Event | 發生過的事件，例如按鍵 | event |
| Device tracker | 裝置位置、是否在家 | device_tracker |
| Weather | 天氣與預報 | weather |

## Immediately-Apply

決定數值何時送出，預設勾選。適用的元件見上表，裝置上的行為見 [interaction.md](../device/interaction.md#immediately-apply)。

每個元件在裝置上怎麼操作，見 [device/controls.md](../device/controls.md)。不支援的類型見 [unsupported.md](../unsupported.md)。
