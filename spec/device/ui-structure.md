# 畫面結構

畫面分成主畫面、page、sub-page 三層。進入 page 會直接顯示第一個 sub-page，所以多數情況下使用者只會感覺到兩層。

```mermaid
flowchart LR
  main["主畫面<br/>一張 card 代表一個 page"]
  subgraph page["Page：一個家電"]
    sub1["第一個 sub-page"]
    sub2["其他 sub-page<br/>多數 page 沒有"]
    sub1 <-->|左右滑| sub2
  end
  overlay["全螢幕 UI<br/>調整數值或顯示資料"]
  main -->|點 card| sub1
  sub1 -->|back button 或上滑| main
  sub1 <-->|操作 control／關閉| overlay
```

## 主畫面

- 每個 page 以一張 card 呈現，用來快速看狀態，例如燈光的亮度和色溫。
- 使用者可以自訂 card 上每項資訊的位置。
- 點 card 進入 page。Card 上不能直接操作家電。

## Page

- 通常代表一個家電，例如燈光或冷氣，也可以是針對某個裝置的控制。
- 一個 page 有一個或多個 sub-page。

## Sub-page

一個 sub-page 可以放多個 control，並指定其中一個為主要 control。編輯方式見[後台的 Layout 頁](../web/layout.md)。

| 位置 | 規則 |
| --- | --- |
| 外圈 | 可設定角度和寬度（幾度）；底部角度保留給 back button |
| 中心 | 只放一個 control |
| 任意位置 | 自由擺放，適合只顯示溫溼度這類資訊的畫面 |

Back button 固定在外圈底部，點一下回到主畫面。

### Style

| 區域 | 可設定的內容 |
| --- | --- |
| 外框 | 大小、按鈕基礎顏色（例如 active／inactive） |
| 內框 | 按鈕基礎顏色（例如 active／inactive） |
