# KnobRemote 規格

一個旋鈕管一個房間，放在床頭或書桌，預計控制或讀取 10 個以內的家電，最多 20 個。

## 設計原則

1. **用最少的步驟完成控制。** 用旋鈕加螢幕，以最直覺的方式完成操作。
2. **操作優先，看數據其次。** 和遙控器無關的功能，非必要不加。
3. **支援 HA 的標準控制項。**
4. **一個裝置一個後台。** 使用者在裝置自己的後台完成設定，操作方式借鑒 [ESPControl](https://github.com/jtenniswood/espcontrol)。
5. **盡量不在 HA 安裝第三方應用程式。**

## 文件

| 位置 | 回答的問題 |
| --- | --- |
| [model/](model/README.md) | 有哪些物件，各有什麼屬性和規則 |
| [device/](device/README.md) | 使用者在旋鈕上看到什麼、怎麼操作 |
| [web/](web/README.md) | 使用者在後台怎麼設定 |
| [unsupported.md](unsupported.md) | 不支援哪些類型，理由是什麼 |
| [open-questions.md](open-questions.md) | 哪些細節之後再補 |

各資料夾的檔案清單在該資料夾的 README。硬體需求放在 [doc/hardware.md](../doc/hardware.md)。

同一條規則只寫在一個地方：物件的屬性和規則寫在 `model/`，`device/` 和 `web/` 只寫操作方式，並連到 `model/`。

## 名詞

| 名詞 | 意思 |
| --- | --- |
| Home | 最上層的畫面，一次顯示一個 page 的 info card |
| Page | 通常代表一個電器 |
| Info card | 在 Home 看到的 page 摘要，有一個預設的 control，方便使用者按住 card 後快速操作 |
| Panel | Page 裡實際放置 control 的畫面，一個 page 可以有多個 panel |
| Control | 可操作或唯讀的元件 |
| Control group | 對應同一個家電、共用一個 entity ID 的一組 control |
| 主要 control | Panel 裡順序最前面的可操作元件，Normal UX 直接轉旋鈕就能操作 |
| 目前的 control | Knob UX 中選到的 control，轉旋鈕切換 |
| 全螢幕 UI | 操作 control 或顯示資料時，蓋在 panel 上的畫面（overlay） |
