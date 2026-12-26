# 網頁後台

後台是裝置自己提供的網頁，使用者在同一個區域網路用瀏覽器開啟，不需要改 YAML。

操作方式參考 [ESPControl 的設定頁](https://github.com/jtenniswood/espcontrol/blob/main/docs/features/setup.md)，並針對圓形螢幕和旋鈕調整。ESPControl 採用 PolyForm Noncommercial 授權，所以只參考操作方式，不複製程式碼。

## 分頁

| 分頁 | 用途 | 規格 |
| --- | --- | --- |
| Layout | 編輯 page、card、sub-page 和 control；打開後台的第一頁 | [layout.md](layout.md)、[templates.md](templates.md) |
| Screen | 顏色、亮度、閒置關閉螢幕 | [screen.md](screen.md) |
| System | 裝置名稱、語言、備份、韌體 | [system.md](system.md) |

## 套用設定

「套用設定」按鈕固定在每個分頁的底部。

1. 使用者修改後，預覽立即更新，裝置還不會改變。
2. 有未套用的修改時，按鈕旁顯示提示，離開頁面前也會提醒。
3. 按下後先檢查設定，有錯誤就標出位置，不送出。
4. 檢查通過後寫入裝置。ESPControl 在這一步會重新啟動裝置，KnobRemote 是否相同[尚未決定](../open-questions.md)。

## 連線與權限

- **HA 權限：** 使用者必須在 HA 的 ESPHome 整合裡，允許裝置[執行 HA action](https://new.esphome.io/components/api/)，旋鈕才能控制家電。這是 HA 內建的設定，不需要安裝第三方應用程式。
- **密碼：** 後台不另外做密碼功能。需要密碼的使用者，在 ESPHome 的設定裡啟用。

## 第一版不做

以下是 ESPControl 有、但和「操作優先」無關或目前不需要的功能：

- 媒體封面、相機和照片螢幕保護
- 觸控螢幕 PIN 碼
- 頂部時鐘列
- 用 AI 助理編輯版面（MCP server）
- 用代碼把 card 複製到另一台裝置；換機先用備份處理
