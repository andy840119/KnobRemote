# 全螢幕 UI 的共用樣式

每個全螢幕 UI 由三個部分組成：外圈、中間、下方。外圈和下方只從這裡的樣式挑選，不為單一畫面另外畫，所以改一個樣式，用到它的畫面都會一起改變。

程式使用和這裡相同的英文名稱。設計改了之後，可以依名稱找到要改的程式。

## 外圈

| 樣式 | 名稱 | 什麼時候用 |
| --- | --- | --- |
| [量](ring-level.md) | `ring-level` | 有一個可以調整的數值 |
| [光譜](ring-spectrum.md) | `ring-spectrum` | 調整的是顏色 |
| [刻度](ring-ticks.md) | `ring-ticks` | 從一串固定的數值裡選一個 |
| [選項](ring-options.md) | `ring-options` | 從幾個選項裡選一個 |
| [方向](ring-direction.md) | `ring-direction` | 只知道往哪邊轉，不知道數值 |
| [觸發](ring-trigger.md) | `ring-trigger` | 執行一個動作，或切換開關 |
| [進度](ring-progress.md) | `ring-progress` | 自己在走，旋鈕不能改變 |
| [等待](ring-waiting.md) | `ring-waiting` | 處理中，不知道還要多久 |
| [提醒](ring-alert.md) | `ring-alert` | 需要使用者注意 |

## 下方

| 樣式 | 名稱 |
| --- | --- |
| [OK](bottom.md#bottom-ok) | `bottom-ok` |
| [返回和打勾](bottom.md#bottom-apply) | `bottom-apply` |
| [開始、暫停](bottom.md#bottom-play) | `bottom-play` |
| [收起](bottom.md#bottom-close) | `bottom-close` |
| [回 Home](bottom.md#bottom-home) | `bottom-home` |
| [第幾個 page](bottom.md#bottom-pages) | `bottom-pages` |
| [第幾天](bottom.md#bottom-days) | `bottom-days` |

## 共同的規則

- **白色指針：** 看到指針，就表示轉旋鈕會移動它。不能用旋鈕改變的外圈沒有指針。
- **到底：** 已經在最後一個還繼續轉時，指針變紅一下；沒有指針的「選項」則是目前那一條變紅。
- **亮色和暗色：** 亮色是目前的數值或選項，暗色是同色相的其餘部分。

## 進場和退場

所有外圈的進場和退場都相同，下方跟著一起移動：

<img src="enter-frames.svg" width="100%" alt="外圈進場的四個瞬間：0、50、100、150 ms">

- **進場：** 外圈和下方從螢幕邊緣外滑進來，150 ms。中間的內容立即出現，不用等動畫。
- **退場：** 往外滑出去，100 ms。

規則見 [animation.md](../../../spec/device/animation.md#全螢幕-ui-的進場和退場)。Home 的 page 刻度和 panel 的 back button 不是全螢幕 UI，沒有這個動畫。

## 裝置狀態的畫面

已斷線、連線中、時間到和尚未設定用同一個設計：中間是和 panel 中心一樣大的圓形色塊（半徑 106），放圖示和一句話。紅色表示需要注意，藍色表示正在進行或等待設定。

| 畫面 | 顏色 | 外圈 |
| --- | --- | --- |
| [已斷線](../system/README.md) | 紅 | 沒有，保留變暗的 Home 或 panel |
| [時間到](../settings/README.md) | 紅 | [提醒](ring-alert.md) |
| [連線中](../system/README.md) | 藍 | [等待](ring-waiting.md) |
| [尚未設定](../system/README.md) | 藍 | 沒有 |

## 增加或修改樣式

1. 在 [`build.py`](../source/build.py) 的 `shared patterns` 區段修改函式，或新增一個並加上 `@pattern("ring-名稱")`。
2. 新增時，在 `PATTERN_NAMES` 加上中文名稱，在 `pattern_demos` 加上各種狀態，再寫一份文件。
3. 重新產生。用到的畫面、狀態圖和「使用者」的表都會一起更新。
