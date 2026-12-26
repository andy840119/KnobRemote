# Controls

## 可操作元件

| 元件 | 點一下 | 按住並轉旋鈕 | HA 類型 | Immediately-Apply |
| --- | --- | --- | --- | --- |
| Button | 送出 | 順／逆時針轉一下即送出 | button，或任一 HA action，例如執行 script、觸發 automation | 不適用 |
| Switch | 切換狀態 | 順時針開，逆時針關 | switch | 不適用 |
| Slider | 開啟全螢幕 UI，旋轉改變數值 | 直接調整 | number | 有 |
| Plus / Minus Slider | 開啟全螢幕 UI，每轉一格送出一次增或減 | 每轉一格送出一次增或減 | 增、減各指定一個 HA action | 沒有 |
| Select | 開啟全螢幕 UI，旋轉換選項 | 直接選擇 | select | 有 |
| Text-select | 同 Select，只能選預先定義的文字 | 同 Select | text | 有 |
| Date | 開啟 picker，點選要改的數字（例如 12/31 的 12）再旋轉 | 手指移到要改的數字上再旋轉，放開後套用 | date、time、datetime | 有 |

### 全螢幕 UI 的顯示條件

| 元件 | 點一下 | 按住 0.5 秒 | 按住並轉旋鈕 |
| --- | --- | --- | --- |
| Button（提案） | 不顯示 | 不顯示 | 不顯示 |
| Switch（提案） | 不顯示 | 不顯示 | 顯示開關狀態 |
| Slider | 顯示 | 顯示 | 顯示 |
| Plus / Minus Slider | 顯示 | 顯示 | 顯示 |
| Select | 顯示 | 顯示 | 顯示 |
| Text-select | 顯示 | 顯示 | 顯示 |
| Date | 顯示 | 顯示 | 顯示 |

標示「提案」的列尚未確認，見 [open-questions.md](../open-questions.md)。

## 唯讀元件

點一下以全螢幕顯示資料，再點外面區域關閉。按住 0.5 秒顯示同樣的畫面，放開後關閉。

| 元件 | 用途 | HA 類型 |
| --- | --- | --- |
| Sensor | 數值或文字 | sensor |
| Binary Sensor | 兩種狀態：有／無、開／關 | binary_sensor |
| Event | 發生過的事件，例如按鍵 | event |
| Device tracker | 裝置位置、是否在家 | device_tracker |
| Weather | 天氣與預報 | weather |

不支援的類型見 [unsupported.md](../unsupported.md)。
