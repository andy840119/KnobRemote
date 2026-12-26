# 設定

完整設定在裝置的網頁後台完成，裝置螢幕上只放平常順手會調的項目。

## 網頁後台

後台負責以下設定：

- Page 與 sub-page，包含主要 control
- Card 樣式
- Control 的位置、style 和 Immediately-Apply
- 範本

### 選擇 HA entity

做法和 ESPControl 相同：使用者在後台[手動輸入 entity ID](https://github.com/jtenniswood/espcontrol/blob/main/docs/features/setup.md)，例如 `light.kitchen`。

### 密碼

後台不另外做密碼功能。需要密碼的使用者，在 ESPHome 的設定裡啟用。

### HA 權限

使用者必須在 HA 的 ESPHome 整合裡，允許裝置[執行 HA action](https://new.esphome.io/components/api/)，旋鈕才能控制家電。這是 HA 內建的設定，不需要安裝第三方應用程式。

## 裝置端設定

在主畫面或 sub-page 下滑拉出。目前只有螢幕亮度，斷線時也能使用。

下拉畫面是否加入 room 切換或小工具，[尚未決定](open-questions.md)。
