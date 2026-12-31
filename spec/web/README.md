# 網頁後台

後台是裝置自己提供的網頁，使用者在同一個區域網路用瀏覽器開啟，不需要改 YAML。操作方式參考 [ESPControl 的設定頁](https://github.com/jtenniswood/espcontrol/blob/main/docs/features/setup.md)，並改成適合圓形螢幕和旋鈕的做法。ESPControl 採用 PolyForm Noncommercial 授權，所以只參考操作方式，不複製程式碼。

後台編輯的物件和它們的規則見 [model/](../model/README.md)。

## 頁面

| 頁面 | 進入方式 | 用途 |
| --- | --- | --- |
| [Home](home.md) | 打開後台的第一頁 | 管理所有 page 和它們的順序 |
| [Page](page.md) | 在 Home 開啟其中一個 page | 編輯這個 page 的 info card、panel 和 control |
| [下拉欄](shade.md) | 上方的分頁 | 決定下拉欄有哪些設定和小工具，以及它們的順序 |
| [System](system.md) | 上方的分頁 | 操作模式、螢幕、震動、聲音、電池、裝置名稱、語言、備份、韌體、每個應用程式共用的設定，以及工程測試 |
| [硬體測試](system.md#工程測試) | System > 工程測試 | 逐項檢查旋鈕、觸控、螢幕、震動、喇叭、麥克風、燈環和電池，也能校正震動馬達和選擇震動效果。裝置同時換成測試畫面，畫面見 [hardware-test](../../design/device/hardware-test/README.md)。測試時不操作家電，離開這一頁就結束 |
| [UI library](system.md#工程測試) | System > 工程測試 | 在裝置上顯示 UI library 的每個元件，試轉動和觸控的效果，並調整色相和亮度。不操作家電，離開這一頁就回到原本的畫面 |

[Theme](theme.md) 不是獨立的頁面。它收在右下角的圓形按鈕（bubble）裡，點開就能調整深色或淺色、UI 大小和配色，並即時預覽。

後台介面提供繁體中文、簡體中文和英文，跟著裝置的語言（System 頁）。套用另一個語言後，網頁會重新載入。使用者自己取的名稱不翻譯。Home、page、panel、control 和 info card 這幾個名稱在每個語言都用英文；規格裡的 System、Theme、Debug 和 control 的類型（例如 Slider）在後台會顯示翻譯後的名稱。

## 套用設定

「套用設定」按鈕固定在每個頁面的底部，一次套用所有頁面的修改。

1. 修改後預覽立即更新，裝置還不會改變。
2. 有未套用的修改時顯示提示，離開頁面前也會提醒。
3. 按下後先檢查設定，有錯誤就標出位置，不送出。
4. 檢查通過後寫入裝置並重新產生畫面，不重新啟動。新增 entity 時，裝置在現有連線通知 HA，不重新連線。

ESPHome 平常只在 HA 連線時送出要追蹤的 entity 清單，所以裝置要自己補送新增的 entity。目前只用模擬的 HA 測過。

| 檢查項目 | 處理 |
| --- | --- |
| 固定時間的倒數計時是 0 秒 | 擋下，並標出項目 |
| 倒數計時的分段順序不對，或每格比那一段長 | 擋下，並標出那一段 |
| 電池的電壓超出範圍，或最高沒有比最低高 0.1 V | 擋下，並打開電池的設定 |
| Entity ID 空白、格式錯誤或類型不符 | 擋下，並標出元件 |
| 必要的 HA action 沒填 | 擋下，並標出元件 |
| [Page](../model/page.md#page) 裡沒有 panel | 擋下 |
| Panel 裡沒有能用旋鈕調整的 control | 提醒，但可以套用；Normal UX 直接轉旋鈕時沒有作用 |
| Control [重疊](../model/panel-layout.md#重疊) | 提醒，並標出 control，但可以套用 |
| 文字包含裝置字型沒有的字 | 提醒，並列出這些字和使用它們的地方。HA 送來的文字不檢查 |

## 權限與密碼

- **HA 權限：** 使用者必須在 HA 的 ESPHome 整合裡，允許裝置[執行 HA action](https://new.esphome.io/components/api/)。這是 HA 內建的設定，不需要安裝第三方應用程式。
- **密碼：** 後台不另外做密碼功能。需要密碼的使用者，在 ESPHome 的設定裡啟用。

## 和 ESPControl 的差別

| 項目 | ESPControl | KnobRemote |
| --- | --- | --- |
| 第一層 | 主畫面同時放多張 card | Home 一次顯示一個 page 的 info card，轉旋鈕切換 |
| 預覽 | 方形格線，每格一張 card | 圓形，分成外圈和中心 |
| 新增 | 點空格的「+」 | 在左側清單點「+ 新增 control」，再選 layout |
| 調整大小 | 拖曳 card 右下角 | 點選 control 後，拖曳兩端或在屬性改變寬度 |
| 旋鈕 | 沒有 | 每個 panel 有一個主要 control，每個 info card 也有一個 control |

## 第一版不做

以下是 ESPControl 有、但第一版不需要的功能：

- 媒體封面、相機和照片螢幕保護
- 觸控螢幕 PIN 碼
- 頂部時鐘列
- 用 AI 助理編輯版面（MCP server）
- 用代碼把 card 複製到另一台裝置；換機先用備份處理
