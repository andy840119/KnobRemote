# KnobRemote 規格

一個旋鈕管一個房間，放在床頭或書桌，預計控制或讀取 10 個以內的家電，最多 20 個。

## 設計原則

1. **用最少的步驟完成控制。** 用旋鈕加螢幕，以最直覺的方式完成操作。
2. **操作優先，看數據其次。** 和遙控器無關的功能，非必要不加。
3. **支援 HA 的標準控制項。**
4. **一個裝置一個後台。** 使用者在裝置自己的後台完成設定，操作方式借鑒 [ESPControl](https://github.com/jtenniswood/espcontrol)。
5. **盡量不在 HA 安裝第三方應用程式。**

## 文件

| 資料夾 | 回答的問題 |
| --- | --- |
| [model/](model/README.md) | 有哪些物件，各有什麼屬性和規則 |
| [device/](device/ui-structure.md) | 使用者在旋鈕上看到什麼、怎麼操作 |
| [web/](web/README.md) | 使用者在後台怎麼設定 |

同一條規則只寫在一個地方：物件的屬性和規則寫在 `model/`，`device/` 和 `web/` 只寫操作方式，並連到 `model/`。

### 物件模型

| 文件 | 內容 |
| --- | --- |
| [model/README.md](model/README.md) | 物件的關係與共用規則 |
| [model/page.md](model/page.md) | Home 和 page |
| [model/info-panel.md](model/info-panel.md) | Info panel 與設計畫布 |
| [model/panel.md](model/panel.md) | Panel、主要 control 與 panel 範本 |
| [model/control.md](model/control.md) | Control 的屬性與各種元件 |
| [model/control-group.md](model/control-group.md) | Control group，例如 Lights 和 Climate |
| [model/layout.md](model/layout.md) | Border、center 和 absolute 的規則 |
| [model/theme.md](model/theme.md) | Theme 的範圍與套用順序 |

### 裝置

| 文件 | 內容 |
| --- | --- |
| [device/ui-structure.md](device/ui-structure.md) | Home、page 和 panel 三層畫面，文字顯示 |
| [device/interaction.md](device/interaction.md) | Normal UX 和 Knob UX、手勢、Immediately-Apply、斷線與閒置 |
| [device/controls.md](device/controls.md) | 每種元件的操作方式與全螢幕 UI |
| [device/settings.md](device/settings.md) | 下拉的設定與小工具 |

### 後台

| 文件 | 內容 |
| --- | --- |
| [web/README.md](web/README.md) | 頁面、套用設定、權限 |
| [web/home.md](web/home.md) | Home 頁：管理 page |
| [web/page.md](web/page.md) | Page 頁：編輯 info panel、panel 和 control |
| [web/theme.md](web/theme.md) | Theme 按鈕 |
| [web/system.md](web/system.md) | System 頁：操作模式、螢幕、語言、備份、韌體 |

### 共用

| 文件 | 內容 |
| --- | --- |
| [unsupported.md](unsupported.md) | 不支援的類型與理由 |
| [open-questions.md](open-questions.md) | 之後再補的細節 |

硬體需求放在 [doc/hardware.md](../doc/hardware.md)。

## 名詞

| 名詞 | 意思 |
| --- | --- |
| Home | 最上層的畫面，一次顯示一個 page 的 info panel |
| Page | 通常代表一個家電 |
| Info panel | 在 Home 看到的 page 摘要，也能操作一個 control |
| Panel | Page 裡實際放置 control 的畫面 |
| Control | 可操作或唯讀的元件 |
| Control group | 對應同一個家電、共用一個 entity ID 的一組 control |
| 主要 control | Panel 裡順序最前面、而且能用旋鈕調整的 control |
| 目前的 control | Knob UX 中正在操作的 control |
| 全螢幕 UI | 調整數值或顯示資料時，蓋在 panel 上的畫面（overlay） |
