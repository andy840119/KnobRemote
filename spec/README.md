# KnobRemote 規格

一個旋鈕管一個房間，放在床頭或書桌，預計控制或讀取約 10 個家電以內，最多 20 個。

## 設計原則

1. **用最少的步驟完成控制。** 用旋鈕加螢幕，以最直覺的方式完成操作。
2. **操作優先，看數據其次。** 和遙控器無關的功能，非必要不加。
3. **支援 HA 的標準控制項。**
4. **一個裝置一個後台。** 使用者在裝置自己的後台完成設定，操作方式借鑒 [ESPControl](https://github.com/jtenniswood/espcontrol)。
5. **盡量不在 HA 安裝第三方應用程式。**

## 文件

規格分成裝置和後台兩部分。裝置描述使用者在旋鈕上看到和操作的東西，後台描述使用者如何設定它。

### 裝置

| 文件 | 內容 |
| --- | --- |
| [device/ui-structure.md](device/ui-structure.md) | 主畫面、page、sub-page、card、版面與 style |
| [device/interaction.md](device/interaction.md) | 觸控與旋鈕規則、全螢幕 UI、Immediately-Apply、斷線與閒置 |
| [device/controls.md](device/controls.md) | 可操作與唯讀元件，以及對應的 HA 類型 |
| [device/settings.md](device/settings.md) | 裝置下拉畫面的設定 |

### 後台

| 文件 | 內容 |
| --- | --- |
| [web/README.md](web/README.md) | 分頁、套用設定、連線與權限 |
| [web/layout.md](web/layout.md) | Layout 頁：編輯 page、card、sub-page 和 control |
| [web/templates.md](web/templates.md) | 家電範本與遙控器範本 |
| [web/screen.md](web/screen.md) | Screen 頁：顏色、亮度、閒置 |
| [web/system.md](web/system.md) | System 頁：名稱、語言、備份、韌體 |

### 共用

| 文件 | 內容 |
| --- | --- |
| [unsupported.md](unsupported.md) | 不支援的類型與理由 |
| [open-questions.md](open-questions.md) | 還沒決定的問題 |

硬體需求放在 [doc/hardware.md](../doc/hardware.md)。

## 名詞

| 名詞 | 意思 |
| --- | --- |
| Page | 通常代表一個家電，在主畫面以一張 card 呈現 |
| Sub-page | Page 裡實際放置 control 的畫面 |
| Control | 可操作或唯讀的元件 |
| 主要 control | 使用者替 sub-page 指定的 control，沒有按住元件時由旋鈕直接調整 |
| 全螢幕 UI | 調整數值或顯示資料時，蓋在 sub-page 上的畫面（overlay） |
