# Select、Text-select

從幾個選項裡選一個。Select 的選項來自 HA，Text-select 的選項是在後台預先輸入的文字。兩者的畫面和操作相同。

規則以 [spec/device/controls.md](../../../../spec/device/controls.md) 為準，設定項目見 [spec/model/control.md](../../../../spec/model/control.md)。

## 放在 panel 的樣式

<img src="panel.svg" width="827" alt="Select 在 panel 的五種位置，選到冷氣">

<img src="panel-off.svg" width="827" alt="Select 在 panel 的五種位置，選到關閉">

- 預設顯示目前的選項。
- 選到「關閉」時用暗色，選到其他選項時整塊填滿。沒有「關閉」這種選項的 Select，例如風速，一律用暗色。
- 填滿的顏色是 control 的配色。每個選項各自的顏色只用在全螢幕 UI。

## 操作

| 操作 | Normal UX | Knob UX |
| --- | --- | --- |
| 普通操作 | 點一下 control，打開後轉旋鈕換選項 | 短碰任意位置，打開後轉旋鈕換選項 |
| 快速操作 | 按住 control 並轉旋鈕 | 按住任意位置並轉旋鈕 |
| 直接轉旋鈕 | Select 是主要 control 時，直接換選項 | Select 是目前的 control 時，直接換選項 |

往右轉是下一個，往左轉是上一個。

## 全螢幕 UI：勾選 Immediately-Apply

<img src="steps.svg" width="660" alt="Select，勾選 Immediately-Apply：操作前、打開、轉動時立即送出、關閉後">

- **轉動時：** 立即送出，家電跟著改變。
- **關閉：** 點任意位置都等於點 OK。快速操作放開後關閉，直接轉旋鈕則在停止 2 秒後關閉。

## 全螢幕 UI：不勾選 Immediately-Apply

<img src="steps-apply.svg" width="660" alt="Select，不勾選 Immediately-Apply：打開、轉動後出現打勾、點中間送出、點返回不送出">

- **剛打開：** 底部是「返回」。數值還沒改變，所以沒有打勾。
- **轉動後：** 右下角出現打勾，家電還沒改變。
- **送出：** 點中間任何地方，Knob UX 短碰任意位置。
- **不送出：** 點「返回」或上滑。
- 轉動過再放開手指時，畫面會留著，等使用者選擇。沒有轉動就放開，則直接關閉。

## 兩種設定的差別

| | 勾選 | 不勾選 |
| --- | --- | --- |
| 送出的時間 | 轉動時 | 點中間時 |
| 底部的按鈕 | OK | 返回 |
| 右下角的打勾 | 沒有 | 數值改變後出現 |
| 中間的內容 | 相同的大小和位置 | 相同的大小和位置 |

## 第一個和最後一個選項

<table><tr>
<td align="center" width="186"><img src="first.svg" width="160" alt="第一個選項"><br>第一個：上面是背景色</td>
<td align="center" width="186"><img src="last.svg" width="160" alt="最後一個選項"><br>最後一個：下面是背景色</td>
</tr></table>

到底之後繼續轉，不會繞回另一端，目前的刻度變紅一下。

## 選項超過 10 個

右側最多顯示 10 條刻度。目前的選項到倒數第三條時，整排刻度才跟著移動，超出的直接滑到螢幕外：

<img src="many-frames.svg" width="827" alt="選項超過 10 個時，刻度跟著移動的五個瞬間">

## 切換選項的動畫

<img src="frames.svg" width="827" alt="切換選項的五個瞬間：0、60、150、300、600 ms">

時間和移動方式見 [animation.md](../../../../spec/device/animation.md#切換選項)，顏色的規則見 [Select 的顏色](../../../../spec/device/controls.md#select-的顏色)。

## 使用的共用元件

<!-- patterns-of control/select/ -->

| 分類 | 共用元件 |
| --- | --- |
| 容器 | [全螢幕 UI](../../ui-library/container/overlay/README.md) `container-overlay` |
| 外圈 | [Page](../../ui-library/ring/page/README.md) `ring-page` |
| 外圈下方 | [按鈕](../../ui-library/ring-bottom/button/README.md) `ring-bottom-button` |
| 中間 | [選項](../../ui-library/middle/options/README.md) `middle-options`、[打勾](../../ui-library/middle/check/README.md) `middle-check` |

<!-- end -->

[回到裝置畫面設計](../../README.md)
