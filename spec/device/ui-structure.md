# 畫面結構

畫面分成 Home、page、panel 三層。進入 page 會直接顯示第一個 panel，所以多數情況下使用者只會感覺到兩層。

```mermaid
flowchart LR
  home["Home<br/>一次顯示一個 page 的 info card"]
  subgraph page["Page：一個家電"]
    panel1["第一個 panel"]
    panel2["其他 panel<br/>多數 page 沒有"]
    panel1 <-->|左右滑| panel2
  end
  overlay["全螢幕 UI<br/>調整數值或顯示資料"]
  home -->|進入 page| panel1
  panel1 -->|回到 Home| home
  panel1 <-->|操作 control／關閉| overlay
```

- **Home：** 轉旋鈕切換 page，畫面顯示該 page 的 [info card](../model/info-card.md)。不必進入 page，就能操作 info card 的 control。
- **Panel：** 外圈和中心放 [control](../model/control.md)，外圈底部是 back button。位置的規則見 [panel-layout.md](../model/panel-layout.md)。
- **全螢幕 UI：** 蓋在 panel 上。可操作元件會顯示 OK，或 Apply 和 Back，見 [controls.md](controls.md#全螢幕-ui-的按鈕)；唯讀元件只顯示資料。

各物件的屬性和規則見 [model/](../model/README.md)，手勢見 [interaction.md](interaction.md)。

## 文字顯示

- 裝置沒有輸入法，也沒有需要即時輸入文字的操作。
- 裝置要能顯示常用的繁體中文、簡體中文和英文字。
- HA 傳來的文字也可能是中文，例如 entity 名稱和 Select 的選項。遇到字型沒有的字，顯示替代符號。
