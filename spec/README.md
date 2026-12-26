# KnobRemote 規格

一個旋鈕管一個房間，放在床頭或書桌，預計控制或讀取約 10 個家電以內，最多 20 個。

## 設計原則

1. **用最少的步驟完成控制。** 用旋鈕加螢幕，以最直覺的方式完成操作。
2. **操作優先，看數據其次。** 和遙控器無關的功能，非必要不加。
3. **支援 HA 的標準控制項。**
4. **一個裝置一個後台。** 使用者在裝置自己的後台完成設定，操作方式借鑒 [ESPControl](https://github.com/jtenniswood/espcontrol)。
5. **盡量不在 HA 安裝第三方應用程式。**

## 文件

| 文件 | 內容 |
| --- | --- |
| [ui-structure.md](ui-structure.md) | 主畫面、page、sub-page、card、版面與 style |
| [interaction.md](interaction.md) | 觸控與旋鈕規則、全螢幕 UI、Immediately-Apply、斷線與閒置 |
| [controls.md](controls.md) | 可操作與唯讀元件，以及對應的 HA 類型 |
| [templates.md](templates.md) | 家電範本與遙控器範本 |
| [settings.md](settings.md) | 網頁後台與裝置端設定 |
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
