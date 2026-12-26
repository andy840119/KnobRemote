# Layout 頁

打開後台看到的第一頁。使用者在圓形預覽上直接排版，看到的位置就是裝置上的位置。

![Layout 頁示意圖：左側 page 清單，中間圓形預覽，右側屬性](images/layout.svg)

| 區域 | 內容 |
| --- | --- |
| 左側：page 清單 | 所有 page 與底下的 sub-page。順序就是裝置上轉旋鈕切換的順序 |
| 中間：圓形預覽 | 目前選取的 card 或 sub-page，可以直接拖曳編輯 |
| 右側：屬性 | 選取項目的設定；沒有選取時，顯示 page 或 sub-page 的設定 |

## 和 ESPControl 的差別

| 項目 | ESPControl | KnobRemote |
| --- | --- | --- |
| 預覽 | 方形格線，每格一張 card | 圓形，分成外圈、中心和任意位置 |
| 第一層 | 主畫面同時放多張 card | 一個 page 一張 card，轉旋鈕切換 |
| 新增 | 點空格的「+」 | 點外圈空位、中心或空白處的「+」 |
| 調整大小 | 拖曳 card 右下角 | 拖曳外圈元件的兩端，改變寬度 |
| 旋鈕 | 沒有 | 每個 sub-page 指定一個主要 control |

## 編輯 page

| 要做的事 | 操作 |
| --- | --- |
| 新增 page | 點清單底部的「+ 新增 page」，選擇[範本](templates.md)或空白 |
| 調整順序 | 在清單拖曳 |
| 重新命名 | 點名稱後輸入，Enter 儲存，Esc 取消 |
| 複製、刪除 | 從 page 的選單操作；刪除前需要確認 |
| 新增 sub-page | 從 page 的選單新增，順序就是左右滑的順序 |

Page 數量達到 20 時，不能再新增。

## 編輯 card

在預覽上方切換到「Card」。

- 可以放入圖示、固定文字和 entity 的數值，並拖曳到任意位置。
- 每個項目可以設定大小和顏色。
- 超出圓形範圍的位置不能放。
- Card 只顯示資訊，不能指定點擊動作。點 card 一律進入 page。

## 編輯 sub-page

在預覽上方切換到「Sub-page」。

| 位置 | 新增 | 調整 |
| --- | --- | --- |
| 外圈 | 點空位的「+」 | 沿外圈拖曳改變角度；拖曳兩端改變寬度 |
| 中心 | 點中心的「+」，只能放一個 | 位置固定 |
| 任意位置 | 在空白處新增 | 拖曳到任意位置 |

- 角度以正上方為 0°，順時針增加。拖曳時對齊到 5°，也可以在屬性直接輸入數字。
- 外圈元件不能重疊。放不下時還原到原本的位置。
- 底部的 back button 區域會鎖定，不能放其他元件。
- 選取元件後按 Delete 刪除，或從右鍵選單複製、剪下，再貼到其他 sub-page。

## 元件屬性

所有元件都有名稱、圖示、位置和 style（active／inactive 顏色）。名稱留空時，使用 HA 的名稱。

| 元件 | 另外需要設定 |
| --- | --- |
| Button | button entity，或 HA action 與參數 |
| Switch | Entity ID |
| Slider | Entity ID、最小值、最大值、每格的變化量、Immediately-Apply |
| Plus / Minus Slider | 增、減各一個 HA action |
| Select | Entity ID、Immediately-Apply |
| Text-select | Entity ID、可選的文字清單、Immediately-Apply |
| Date | Entity ID、Immediately-Apply |
| 唯讀元件 | Entity ID、單位、小數位數 |

### Entity ID

和 ESPControl 相同，由使用者手動輸入，例如 `switch.bedroom_fan`。後台檢查格式，以及類型是否符合元件。

由[家電範本](templates.md)產生的元件使用該家電的 entity，例如亮度 Slider 使用 `light.bedroom`。

### 主要 control

每個 sub-page 最多指定一個主要 control，沒有按住元件時由旋鈕直接調整。只有可操作元件能指定，Button 除外。指定新的主要 control 時，原本的自動取消。

## 套用前的檢查

| 狀況 | 處理 |
| --- | --- |
| Entity ID 空白、格式錯誤或類型不符 | 擋下，並標出元件 |
| 必要的 HA action 沒填 | 擋下，並標出元件 |
| Page 裡沒有 sub-page | 擋下 |
| Sub-page 沒有主要 control | 提醒，但可以套用；轉旋鈕時沒有作用 |
