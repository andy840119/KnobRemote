# Controls 的操作方式

每種元件的 HA 類型和設定見 [model/control.md](../model/control.md)。

不管使用 Normal UX 還是 Knob UX，所有 control 都支援兩種操作：

| 操作 | Normal UX | Knob UX |
| --- | --- | --- |
| 普通操作 | 點一下 control | 短碰任意位置，操作目前的 control |
| 快速操作 | 按住 control 並轉旋鈕 | 按住任意位置並轉旋鈕，操作目前的 control |

下面的「點一下」和「按住」，在 Knob UX 中是指短碰和長碰任意位置。沒有按住螢幕、直接轉旋鈕的行為見 [interaction.md](interaction.md#immediately-apply)。

## 全螢幕 UI 的按鈕

| Immediately-Apply | 按鈕 | 怎麼點 |
| --- | --- | --- |
| 勾選 | 下方顯示 OK | 點螢幕任意位置都會點到 OK，關閉畫面。數值在轉動時已經送出 |
| 不勾選 | 中間是 Apply，下方是 Back | Apply 送出並關閉，Back 不送出並關閉 |

Knob UX 不用看準按鈕：短碰任意位置等於 OK 或 Apply，上滑等於 Back。唯讀元件和 Switch 沒有這些按鈕。

## 共用流程

多數 control 都照這兩個流程操作。

```mermaid
flowchart TD
  subgraph normal["普通操作"]
    n1["點一下"] --> n2["打開全螢幕 UI"] --> n3["轉旋鈕改變數值"]
    n3 --> n4{"Immediately-Apply"}
    n4 -->|勾選| n5["轉動時已經送出，<br/>點任意位置（OK）"]
    n4 -->|不勾選| n6["點 Apply 送出，<br/>或點 Back 不送出"]
    n5 --> n7["關閉"]
    n6 --> n7
  end
  subgraph quick["快速操作"]
    q1["按住"] --> q2["打開全螢幕 UI"] --> q3["不放開，轉旋鈕改變數值"] --> q4["放開"]
    q4 --> q5{"Immediately-Apply"}
    q5 -->|勾選| q6["轉動時已經送出，直接關閉"]
    q5 -->|不勾選| q7["畫面留著，等使用者點 Apply 或 Back"]
  end
```

- 按住 0.5 秒會打開全螢幕 UI。沒有轉動就放開時，全螢幕 UI 關閉，不改變數值。
- 勾選 Immediately-Apply 時，轉動就立即送出，見 [interaction.md](interaction.md#immediately-apply)。

## 各元件的流程

| 元件 | 點一下（普通操作） | 按住並轉旋鈕（快速操作） | 和共用流程的差別 |
| --- | --- | --- | --- |
| Slider | 開啟全螢幕 UI，旋轉改變數值 | 直接調整 | 無 |
| Select | 開啟全螢幕 UI，旋轉換選項 | 直接選擇 | 無 |
| Text-select | 同 Select，只能選預先定義的文字 | 同 Select | 無 |
| Color | 開啟全螢幕 UI，旋轉只改變色相 | 直接調整色相 | 飽和度和亮度用 Slider 調整 |
| Plus / Minus Slider | 開啟全螢幕 UI，每轉一格送出一次增或減 | 每轉一格送出一次增或減 | 沒有 Immediately-Apply，一律立即送出 |
| Date、Time、Datetime | 開啟 picker，選數字再旋轉 | 選數字再旋轉 | 沒有 Immediately-Apply，一律按 Apply 才送出；要先選擇改哪個數字，見下方 |
| Button | 送出 | 順／逆時針轉一下即送出 | 沒有全螢幕 UI |
| Switch | 切換狀態 | 順時針開，逆時針關，放開後套用 | 點一下時沒有全螢幕 UI；旋轉只改變 UI 上的狀態 |
| 唯讀元件 | 全螢幕顯示資料，再點外面區域關閉（Knob UX 是再短碰一次） | 按住時顯示資料，放開後關閉 | 轉旋鈕沒有作用 |

### Date、Time、Datetime

一個畫面有好幾個數字，例如 12/31 的 12 和 31，所以轉旋鈕前要先選擇改哪一個。

| 步驟 | Normal UX 普通操作 | Normal UX 快速操作 | Knob UX 普通操作 | Knob UX 快速操作 |
| --- | --- | --- | --- | --- |
| 1. 打開 picker | 點一下 control | 按住 control | 短碰 | 按住 |
| 2. 選擇數字 | 點那個數字 | 不放開，把手指滑到那個數字上 | 上下或左右按壓滑動 | 不放開，上下或左右按壓滑動 |
| 3. 改變數字 | 轉旋鈕 | 轉旋鈕 | 轉旋鈕 | 轉旋鈕 |
| 4. 改其他數字 | 重複步驟 2、3 | 重複步驟 2、3 | 重複步驟 2、3 | 重複步驟 2、3 |
| 5. 結束 | 點 Apply 送出，或點 Back 返回 | 放開，再點 Apply 或 Back | 短碰送出，或上滑返回 | 放開，再短碰送出或上滑返回 |

不支援 Immediately-Apply，所以轉動和放開都不會送出，要按 Apply 才送出。

## 全螢幕 UI 的顯示條件

| 元件 | 點一下 | 按住 0.5 秒 | 按住並轉旋鈕 |
| --- | --- | --- | --- |
| Button | 不顯示 | 不顯示 | 不顯示 |
| Switch | 不顯示 | 顯示開關狀態 | 顯示開關狀態 |
| 其他可操作元件和唯讀元件 | 顯示 | 顯示 | 顯示 |
