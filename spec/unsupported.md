# 不支援的類型

判斷標準是使用者會不會在床頭或書桌操作它。

| 分類 | 意思 |
| --- | --- |
| 之後支援 | 之後可以考慮支援，但沒有計畫主動做 |
| 沒計畫 | 目前沒有安排 |
| 不考慮支援 | 不符合使用場景 |

## 之後支援

| HA 類型 | 理由 |
| --- | --- |
| media_player | 用旋鈕調音量符合使用場景，但播放控制需要另外設計 |
| camera、image | 可能會有快速查看的需求，但目前不明確 |
| siren | 由 HA 控制[警報器或門鈴發聲](https://www.home-assistant.io/integrations/siren/)，不是接收警報。只有開和關，做法和 Switch 相近，有需求再做 |

## 沒計畫

| HA 類型 | 理由 |
| --- | --- |
| lock | 裝置就在房間內，在房間內不會有開鎖的場景 |
| alarm_control_panel | 裝置就在房間內，在房間內不會有解除保全的場景 |
| scene | 第一版沒有專用元件 |
| remote | 遙控器設定比較複雜，目前先沒計畫 |
| air_quality | 空氣品質現在多以 sensor 提供，用 Sensor 元件即可 |

## 不考慮支援

| HA 類型 | 理由 |
| --- | --- |
| cover 中的車庫門與電動柵門 | 在車庫或大門操作，不在房間 |
| valve | 水閥、瓦斯閥不在房間操作 |
| water_heater | 熱水器通常不在房間操作 |
| lawn_mower | 在戶外使用 |
| geo_location | 地震等地理事件和控制房間家電無關 |
| image_processing | 影像辨識結果和遙控器無關 |
| tag | NFC／QR 標籤用來觸發自動化，不需要從旋鈕操作 |

硬體方面不支援的項目見 [doc/hardware.md](../doc/hardware.md)。
