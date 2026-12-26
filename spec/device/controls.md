# Controls 的操作方式

每種元件的 HA 類型和設定見 [model/control.md](../model/control.md)。「點一下」和「按住」在 Knob UX 中是指短碰和長碰任意位置，見 [interaction.md](interaction.md)。

## 可操作元件

| 元件 | 點一下 | 按住並轉旋鈕 |
| --- | --- | --- |
| Button | 送出 | 順／逆時針轉一下即送出 |
| Switch | 切換狀態 | 順時針開，逆時針關，放開後套用 |
| Slider | 開啟全螢幕 UI，旋轉改變數值 | 直接調整 |
| Plus / Minus Slider | 開啟全螢幕 UI，每轉一格送出一次增或減 | 每轉一格送出一次增或減 |
| Select | 開啟全螢幕 UI，旋轉換選項 | 直接選擇 |
| Text-select | 同 Select，只能選預先定義的文字 | 同 Select |
| Date | 開啟 picker，點選要改的數字（例如 12/31 的 12）再旋轉 | Normal UX 把手指移到要改的數字上再旋轉；Knob UX 用左右按壓滑動切換數字再旋轉 |
| Color | 開啟全螢幕 UI，旋轉只改變色相；飽和度和亮度用 Slider 調整 | 直接調整 |

## 全螢幕 UI 的顯示條件

| 元件 | 點一下 | 按住 0.5 秒 | 按住並轉旋鈕 |
| --- | --- | --- | --- |
| Button | 不顯示 | 不顯示 | 不顯示 |
| Switch | 不顯示 | 顯示開關狀態 | 顯示開關狀態 |
| Slider、Plus / Minus Slider、Select、Text-select、Date、Color | 顯示 | 顯示 | 顯示 |

Switch 按住時就顯示 UI，旋轉改變 UI 上的狀態，放開後套用。

## 唯讀元件

點一下以全螢幕顯示資料，再點外面區域關閉（Knob UX 是再短碰一次）。按住 0.5 秒顯示同樣的畫面，放開後關閉。
