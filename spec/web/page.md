# Page 頁

從 [Home 頁](home.md)進入一個 page 後，點左上角可以回到 Home。上方有兩個 tab：

- **Info card：** 編輯在 Home 看到的資訊。
- **Control panels：** 編輯這個 page 的所有 panel 和 control。

兩個 tab 的中間都是預覽，看到的位置就是裝置上的位置。使用者從左側或預覽點選項目，再從右側編輯。點選後也可以在預覽上拖曳，右側的數值會同步更新；沒有先點選時，拖曳沒有作用。

## Info card tab

![Info card tab 示意圖：左側資訊清單，中間 info card 預覽，右側屬性](images/info-card.svg)

操作方式像簡化的 UI 設計工具。屬性和規則見 [model/info-card.md](../model/info-card.md)。

- **預覽：** 使用接近裝置畫面的 info card 樣式，直接顯示圖示和數值。
- **排版：** 選自動或自己排。改成自己排時，從自動排版的內容開始修改。
- **位置：** 拖曳項目，或在右側輸入 X、Y。拖曳時會貼齊畫面中央和其他項目的中心。
- **大小：** 拖曳四個角的控制點，或在右側輸入寬、高。
- **Control：** 在左側指定，可以選這個 page 現有的 control，或直接建立新的。

## Control panels tab

![Control panels tab 示意圖：左側 panel 和 control 清單，中間圓形預覽，右側屬性](images/control-panels.svg)

- **左側：** 列出所有 [panel](../model/panel.md)，一次只展開一個；展開另一個時，原本的會自動收起。展開後列出底下的 control，[control group](../model/control-group.md) 底下再列出它的 control。
- **中間：** 固定顯示展開的 panel，而且只顯示已經建立的 control，並標出順序的號碼。
- **右側：** 只設定選取的 control，分成 Info、Control、Layout、Theme [四組屬性](../model/control.md#屬性)。Control group 裡的 control，Control 那一組顯示為不能修改。

### 管理 panel

- **新增：** 點「+ 新增 panel」，跳出 modal 選擇空白 panel 或 [panel 範本](../model/panel.md#建立方式)。
- **順序：** 在清單拖曳。
- **重新命名、複製、刪除：** 從 panel 的選單操作，刪除前需要確認。

### 管理 control

- **新增：** 點「+ 新增 control」，選擇單一 control（例如 Button、Select）或 control group（例如 Lights）。
- **順序：** 在清單拖曳。Control group 可以整組拖曳，也可以調整組內的順序。
- **刪除、複製、剪下：** 選取後操作。剪下的 control 可以貼到其他 panel。

### 編輯位置

Layout 的規則見 [model/panel-layout.md](../model/panel-layout.md)。Border 的 control 可以這樣調整：

- **角度：** 在預覽上拖曳 control，或在右側輸入，每次可以增減 5°。
- **寬度：** 在預覽上拖曳 control 的兩端，或在右側輸入，每次可以增減 5°。
- **貼齊：** 拖曳到另一個 control 旁邊時，自動貼齊它的邊緣。
- **重疊：** 顯示警告並標出重疊的 control，但不阻止。
