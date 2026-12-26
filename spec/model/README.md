# 物件模型

這個資料夾定義 KnobRemote 有哪些物件，以及每個物件的屬性和規則。裝置和後台都以這裡為準：

- 物件在旋鈕上怎麼顯示和操作，見 [device/](../device/README.md)。
- 使用者在後台怎麼編輯物件，見 [web/](../web/README.md)。

## 物件的關係

```mermaid
flowchart TD
  home["Home"] -->|"1–20 個，有順序"| page["Page"]
  page -->|"1 個"| info["Info card"]
  page -->|"1 個以上，有順序"| panel["Panel"]
  panel -->|"有順序"| control["Control"]
  panel -->|"有順序"| group["Control group"]
  group -->|"有順序"| control
  info -.->|"指定 1 個"| control
```

Layout 和 theme 不是獨立的物件，而是附在其他物件上的設定。

| 文件 | 內容 |
| --- | --- |
| [page.md](page.md) | Home 和 page |
| [info-card.md](info-card.md) | Info card 的項目和 control |
| [panel.md](panel.md) | Panel、主要 control 和 panel 範本 |
| [control.md](control.md) | Control 的四組屬性，以及每種元件的設定 |
| [control-group.md](control-group.md) | 對應同一個家電的一組 control |
| [panel-layout.md](panel-layout.md) | Control 在 panel 裡的位置：border、center 和 absolute |
| [theme.md](theme.md) | 配色、深淺色和 UI 大小的套用規則 |

## 共用規則

- **ID：** Control 的 ID 由後台自動產生，使用者看不到也不用填。名稱可以重複或修改，所以物件之間用 ID 互相指定。
- **順序：** 物件的順序就是在後台清單裡的順序，由上到下。
- **Entity ID：** 由使用者手動輸入，格式和 HA 相同，例如 `light.bedroom`。
- **文字：** 所有文字都在後台預先設定，裝置上不能輸入文字。
