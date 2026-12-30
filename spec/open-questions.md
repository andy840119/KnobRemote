# 之後再補的細節

目前沒有會卡住實作的問題。以下項目決定後，把結論寫回對應的文件，再從這裡刪除。

## 規則還沒寫清楚

| 項目 | 需要決定什麼 | 文件 |
| --- | --- | --- |
| Panel 的 style | 和 page、control 的配色同時設定時誰優先；在後台的哪裡設定 | [panel.md](model/panel.md#style) |
| Home theme | Info card 跟隨 page 的配色，Home theme 的配色用在哪裡 | [theme.md](model/theme.md) |
| UI 大小 | 小、中、大各需要一套中文字型，目前剩下的 flash 放不下。可能的做法是用 LVGL Tiny TTF 縮放同一個字型，速度還沒測過 | [theme.md](model/theme.md#ui-大小) |
| 使用電池時的睡眠 | 目前只關閉螢幕。Deep sleep 會中斷 Wi-Fi，還要實測哪些腳位能喚醒、耗電差多少 | [system.md](web/system.md) |
| Select 上下拖動 | 選項要[跟著手指](device/animation.md#跟著手指)上下移動，但 Knob UX 上滑是 Back，兩者要怎麼分 | [interaction.md](device/interaction.md#兩種模式的操作方式) |
| 應用在背景執行 | 好幾個計時，或之後的其他應用，同時在背景執行時怎麼顯示。平常不能佔用太多空間，可能放在下拉欄。目前 Home 上方只顯示最快結束的計時 | [settings.md](device/settings.md#倒數時做其他事) |
| Back button | 鎖定的範圍是幾度 | [panel-layout.md](model/panel-layout.md#back-button) |

## 先採用，之後可以調整

- [設計畫布](device/canvas.md)用 360 × 360 px，info card 的文字大小不受「UI 大小」影響。
- Lights 和 Climate 的 control group 內容。

## 需要用實機確認

- 各裝置還沒確認的硬體項目，例如 [JC3636F318](../knobs/JC3636F318/README.md#not-confirmed-yet)。
- Button 閃一下的時間，以及怎樣算同一次旋轉，見 [controls.md](device/controls.md#button-的回饋)。
- 新增 entity 時，不重新啟動、只和 HA 重新連線的做法是否可行。
- 滑動和按壓滑動的分界，見 [interaction.md](device/interaction.md#觸控手勢)。
- 拖動畫面時跟得順不順，見 [animation.md](device/animation.md#跟著手指)。
- System 頁的功能：從後台更新韌體、另外取的裝置名稱、時區、夜間亮度、重新啟動和倒數計時的聲音。模擬器只測得到畫面和設定。
- 淺色 theme 在實機螢幕上的漏光和顏色。
- 中文字型的顯示速度。

## 未來再考慮

- 隱藏 back button，或調整它的位置，例如靠左一點。
- 開放調整中心 control 的大小。
- 補上 info card 編輯器的細節，例如圖層順序和文字縮放。
- 讓多張 info card 容易對齊，不必逐張調整。可能的做法是可以設定的對齊尺，或一次編輯多張 card 的介面。
- 定義 absolute layout，讓 control 可以放在任意位置。
- 定義其餘的 control group：Fans、Humidifier、Cover 和 Vacuum。
