# 震動

這塊板子用 DRV2605 晶片驅動一顆小馬達。這裡整理晶片內建的 123 種效果，以及怎麼做出「只震一下」的手感。
資料來自 TI 的 [DRV2605L datasheet](https://www.ti.com/lit/ds/symlink/drv2605l.pdf)，效果的編號和原文名稱取自 [Adafruit 的範例程式](https://github.com/adafruit/Adafruit_DRV2605_Library/blob/master/examples/basic/basic.ino)。中文名稱是我們翻譯的。
手感還沒有在這塊板子上逐一比較。

## 能不能只震一下

可以。晶片做得到「推一下馬達，馬上煞車」，內建的點擊效果就是這樣設計的，也可以自己設定推多久、多大力。
能多接近 iPhone 則由馬達決定：

| 條件 | 影響 |
| --- | --- |
| 馬達的種類 | 線性馬達（LRA）起停快，適合短的點擊。轉子馬達（ERM）要先轉起來，做不出很短的點擊 |
| 共振頻率 | 線性馬達只在自己的共振頻率附近有力。170 Hz 的馬達擺動一次約 5.9 ms，所以一下至少要幾 ms |
| 校正 | 沒有校正時，晶片用預設值驅動和煞車，容易有餘震 |
| 馬達的力道和外殼 | 軟體無法改變。馬達太小時，短的點擊會很輕 |

## 在測試頁上試

打開網頁的 **震動** 測試：

1. 按 **檢查馬達**，讓晶片量共振頻率並校正。
2. 在 **短震動** 或 **長震動** 選一種效果，再按右邊的 **測試**。選擇時不會震動，但會馬上儲存。
3. 在 **自訂震動** 新增幾組，各按 **測試** 比較。編輯時按 **複製成新的一組**，可以只改一個地方再比較。
4. 滿意後，在短震動或長震動選那一組。

| 自訂的項目 | 範圍 | 說明 |
| --- | --- | --- |
| 組數 | 最多 8 | 每組可以取名，最多 10 個字 |
| 段數 | 1 到 8 | 依序播放。只有一段就是震一下 |
| 力道 | -100 到 100% | 0 是停頓，負的是反向推。段與段之間直接切換，沒有漸變。線性馬達要選「反向推」才能用負的 |
| 時間 | 1 到 500 ms | 20 ms 以內由韌體精確計時，更長的段落可能受畫面更新影響 |
| 煞車 | 不煞車、一般、強、反向推 | 只用於線性馬達。一般和強由晶片在力道下降時處理，反向推由自己設定的負力道處理 |

### 怎麼讓馬達停下來

線性馬達像彈簧上的重物，停止推它之後還會自己晃一下，所以要煞車。它在實機上約 173 Hz，也就是晃一次約 5.8 ms。

| 煞車 | 做法 |
| --- | --- |
| 一般、強 | 晶片依馬達的動作自動煞車。韌體只讓它煞和前一次推一樣久，最多 20 ms，然後關掉輸出 |
| 反向推 | 用負的力道往相反方向推，抵消馬達的動作，力道和時間都自己設定。推完就關掉輸出 |
| 不煞車 | 推完就關掉輸出，讓馬達自己停 |

關掉輸出是必要的。第一版推完後只把力道設成 0，讓晶片繼續控制約 0.1 秒。實機錄到的震動在這段時間完全沒有變小，持續 124 到 131 ms。

新增一組時，預設是推 6 ms 再反向推 5 ms。這是用一般小型馬達的阻尼估算的，實際最適合的時間要在馬達上試，可以用下面的量測比較。

反向推時，韌體直接用量到的頻率驅動馬達，不使用晶片的自動追蹤。這需要 DRV2605L，沒有 L 的 DRV2605 不支援。

### 量馬達實際動了多久

先按 **測試**，再按 **量剛才測試的震動**。裝置會再播放一次，用麥克風錄 0.4 秒，畫出波形，並顯示震動持續多久、約晃了幾下。
震動降到最大的 20% 以下就算停止。量到的是裝置發出的聲音，適合用來比較不同設定，不是馬達位移的精確數值。

力道的 100% 是晶片預設的額定電壓，選反向推時是晶片預設的最高電壓，所以會比較大力。馬達的額定電壓還不知道，所以韌體沒有提高它們。

## 匯出和匯入

**匯出** 會下載 `knobremote-vibration.json`，**匯入** 會取代短震動、長震動和所有自訂震動。馬達的種類和校正屬於各自的裝置，匯入時不會改變。

```json
{
  "format": "knobremote-vibration",
  "version": 1,
  "motor": { "type": "linear", "hz": 170 },
  "short": 128,
  "long": 14,
  "customs": [
    { "name": "輕點", "brake": "normal", "steps": [[60, 10], [0, 60], [60, 10]] }
  ]
}
```

| 欄位 | 內容 |
| --- | --- |
| `motor` | 在哪種馬達上做的：`linear` 或 `rotating`，線性馬達檢查過時也有共振頻率。種類不同時，匯入後會提醒 |
| `short`、`long` | 1 到 123 是內建效果，128 是第一組自訂震動，129 是第二組，以此類推 |
| `customs` | 每組的名稱、煞車（`off`、`normal`、`strong`、`manual`，最後一個是反向推），以及每段的力道（%）和時間（ms） |

同一個設定在線性馬達和轉子馬達上的手感不同，所以每種板子要有自己的檔案。

## 內建的 123 種效果

「力道」是 TI 標示的相對強度，不是實際的力。箭頭表示從多少變到多少。
名稱只有 15 和 16 標示了時間。其他效果的實際長度，以及同一種漸強或漸弱的 1 和 2 差在哪裡，我們沒有找到官方說明，要實際試。
線性馬達用晶片的 6 號效果庫，轉子馬達用 1 號，兩者的編號和名稱相同。

### 點一下

只有一個短脈衝。要找「只震一下」的手感，從這一組開始。

| 編號 | 名稱 | 力道 | 原文 |
| --- | --- | --- | --- |
| 1 | 強力點擊 | 100% | Strong Click - 100% |
| 2 | 強力點擊 | 60% | Strong Click - 60% |
| 3 | 強力點擊 | 30% | Strong Click - 30% |
| 4 | 清脆點擊 | 100% | Sharp Click - 100% |
| 5 | 清脆點擊 | 60% | Sharp Click - 60% |
| 6 | 清脆點擊 | 30% | Sharp Click - 30% |
| 7 | 柔和碰撞 | 100% | Soft Bump - 100% |
| 8 | 柔和碰撞 | 60% | Soft Bump - 60% |
| 9 | 柔和碰撞 | 30% | Soft Bump - 30% |
| 17 | 強力點擊 1 | 100% | Strong Click 1 - 100% |
| 18 | 強力點擊 2 | 80% | Strong Click 2 - 80% |
| 19 | 強力點擊 3 | 60% | Strong Click 3 - 60% |
| 20 | 強力點擊 4 | 30% | Strong Click 4 - 30% |
| 21 | 中等點擊 1 | 100% | Medium Click 1 - 100% |
| 22 | 中等點擊 2 | 80% | Medium Click 2 - 80% |
| 23 | 中等點擊 3 | 60% | Medium Click 3 - 60% |
| 24 | 清脆滴答 1 | 100% | Sharp Tick 1 - 100% |
| 25 | 清脆滴答 2 | 80% | Sharp Tick 2 - 80% |
| 26 | 清脆滴答 3 | 60% | Sharp Tick 3 - 60% |
| 58 | 轉換點擊 1 | 100% | Transition Click 1 - 100% |
| 59 | 轉換點擊 2 | 80% | Transition Click 2 - 80% |
| 60 | 轉換點擊 3 | 60% | Transition Click 3 - 60% |
| 61 | 轉換點擊 4 | 40% | Transition Click 4 - 40% |
| 62 | 轉換點擊 5 | 20% | Transition Click 5 - 20% |
| 63 | 轉換點擊 6 | 10% | Transition Click 6 - 10% |

### 點兩下和點三下

同樣的短脈衝重複兩次或三次。「短的」和「長的」是整個效果的長短。

| 編號 | 名稱 | 力道 | 原文 |
| --- | --- | --- | --- |
| 10 | 點兩下 | 100% | Double Click - 100% |
| 11 | 點兩下 | 60% | Double Click - 60% |
| 12 | 點三下 | 100% | Triple Click - 100% |
| 27 | 短的點兩下，強 1 | 100% | Short Double Click Strong 1 - 100% |
| 28 | 短的點兩下，強 2 | 80% | Short Double Click Strong 2 - 80% |
| 29 | 短的點兩下，強 3 | 60% | Short Double Click Strong 3 - 60% |
| 30 | 短的點兩下，強 4 | 30% | Short Double Click Strong 4 - 30% |
| 31 | 短的點兩下，中 1 | 100% | Short Double Click Medium 1 - 100% |
| 32 | 短的點兩下，中 2 | 80% | Short Double Click Medium 2 - 80% |
| 33 | 短的點兩下，中 3 | 60% | Short Double Click Medium 3 - 60% |
| 34 | 短的兩聲滴答 1 | 100% | Short Double Sharp Tick 1 - 100% |
| 35 | 短的兩聲滴答 2 | 80% | Short Double Sharp Tick 2 - 80% |
| 36 | 短的兩聲滴答 3 | 60% | Short Double Sharp Tick 3 - 60% |
| 37 | 長的點兩下，強 1 | 100% | Long Double Sharp Click Strong 1 - 100% |
| 38 | 長的點兩下，強 2 | 80% | Long Double Sharp Click Strong 2 - 80% |
| 39 | 長的點兩下，強 3 | 60% | Long Double Sharp Click Strong 3 - 60% |
| 40 | 長的點兩下，強 4 | 30% | Long Double Sharp Click Strong 4 - 30% |
| 41 | 長的點兩下，中 1 | 100% | Long Double Sharp Click Medium 1 - 100% |
| 42 | 長的點兩下，中 2 | 80% | Long Double Sharp Click Medium 2 - 80% |
| 43 | 長的點兩下，中 3 | 60% | Long Double Sharp Click Medium 3 - 60% |
| 44 | 長的兩聲滴答 1 | 100% | Long Double Sharp Tick 1 - 100% |
| 45 | 長的兩聲滴答 2 | 80% | Long Double Sharp Tick 2 - 80% |
| 46 | 長的兩聲滴答 3 | 60% | Long Double Sharp Tick 3 - 60% |

### 嗡嗡和提示

持續震動一段時間。118 會一直震到程式停止它，韌體播放別的效果時會停。

| 編號 | 名稱 | 力道 | 原文 |
| --- | --- | --- | --- |
| 13 | 柔和模糊 | 60% | Soft Fuzz - 60% |
| 14 | 強力嗡嗡 | 100% | Strong Buzz - 100% |
| 15 | 提示 750 ms | 100% | 750 ms Alert 100% |
| 16 | 提示 1000 ms | 100% | 1000 ms Alert 100% |
| 47 | 嗡嗡 1 | 100% | Buzz 1 - 100% |
| 48 | 嗡嗡 2 | 80% | Buzz 2 - 80% |
| 49 | 嗡嗡 3 | 60% | Buzz 3 - 60% |
| 50 | 嗡嗡 4 | 40% | Buzz 4 - 40% |
| 51 | 嗡嗡 5 | 20% | Buzz 5 - 20% |
| 118 | 長嗡嗡，由程式停止 | 100% | Long buzz for programmatic stopping - 100% |

### 脈動

重複的短震動。

| 編號 | 名稱 | 力道 | 原文 |
| --- | --- | --- | --- |
| 52 | 脈動，強 1 | 100% | Pulsing Strong 1 - 100% |
| 53 | 脈動，強 2 | 60% | Pulsing Strong 2 - 60% |
| 54 | 脈動，中 1 | 100% | Pulsing Medium 1 - 100% |
| 55 | 脈動，中 2 | 60% | Pulsing Medium 2 - 60% |
| 56 | 脈動，清脆 1 | 100% | Pulsing Sharp 1 - 100% |
| 57 | 脈動，清脆 2 | 60% | Pulsing Sharp 2 - 60% |

### 低鳴

持續、平順的震動。119 到 123 沒有起步的加強和結尾的煞車。

| 編號 | 名稱 | 力道 | 原文 |
| --- | --- | --- | --- |
| 64 | 轉換低鳴 1 | 100% | Transition Hum 1 - 100% |
| 65 | 轉換低鳴 2 | 80% | Transition Hum 2 - 80% |
| 66 | 轉換低鳴 3 | 60% | Transition Hum 3 - 60% |
| 67 | 轉換低鳴 4 | 40% | Transition Hum 4 - 40% |
| 68 | 轉換低鳴 5 | 20% | Transition Hum 5 - 20% |
| 69 | 轉換低鳴 6 | 10% | Transition Hum 6 - 10% |
| 119 | 平順低鳴 1 | 50% | Smooth Hum 1 (No kick or brake pulse) - 50% |
| 120 | 平順低鳴 2 | 40% | Smooth Hum 2 (No kick or brake pulse) - 40% |
| 121 | 平順低鳴 3 | 30% | Smooth Hum 3 (No kick or brake pulse) - 30% |
| 122 | 平順低鳴 4 | 20% | Smooth Hum 4 (No kick or brake pulse) - 20% |
| 123 | 平順低鳴 5 | 10% | Smooth Hum 5 (No kick or brake pulse) - 10% |

### 漸弱

從 100% 或 50% 慢慢變到沒有。

| 編號 | 名稱 | 力道 | 原文 |
| --- | --- | --- | --- |
| 70 | 漸弱，長，柔順 1 | 100 → 0% | Transition Ramp Down Long Smooth 1 - 100 to 0% |
| 71 | 漸弱，長，柔順 2 | 100 → 0% | Transition Ramp Down Long Smooth 2 - 100 to 0% |
| 72 | 漸弱，中，柔順 1 | 100 → 0% | Transition Ramp Down Medium Smooth 1 - 100 to 0% |
| 73 | 漸弱，中，柔順 2 | 100 → 0% | Transition Ramp Down Medium Smooth 2 - 100 to 0% |
| 74 | 漸弱，短，柔順 1 | 100 → 0% | Transition Ramp Down Short Smooth 1 - 100 to 0% |
| 75 | 漸弱，短，柔順 2 | 100 → 0% | Transition Ramp Down Short Smooth 2 - 100 to 0% |
| 76 | 漸弱，長，俐落 1 | 100 → 0% | Transition Ramp Down Long Sharp 1 - 100 to 0% |
| 77 | 漸弱，長，俐落 2 | 100 → 0% | Transition Ramp Down Long Sharp 2 - 100 to 0% |
| 78 | 漸弱，中，俐落 1 | 100 → 0% | Transition Ramp Down Medium Sharp 1 - 100 to 0% |
| 79 | 漸弱，中，俐落 2 | 100 → 0% | Transition Ramp Down Medium Sharp 2 - 100 to 0% |
| 80 | 漸弱，短，俐落 1 | 100 → 0% | Transition Ramp Down Short Sharp 1 - 100 to 0% |
| 81 | 漸弱，短，俐落 2 | 100 → 0% | Transition Ramp Down Short Sharp 2 - 100 to 0% |
| 94 | 漸弱，長，柔順 1 | 50 → 0% | Transition Ramp Down Long Smooth 1 - 50 to 0% |
| 95 | 漸弱，長，柔順 2 | 50 → 0% | Transition Ramp Down Long Smooth 2 - 50 to 0% |
| 96 | 漸弱，中，柔順 1 | 50 → 0% | Transition Ramp Down Medium Smooth 1 - 50 to 0% |
| 97 | 漸弱，中，柔順 2 | 50 → 0% | Transition Ramp Down Medium Smooth 2 - 50 to 0% |
| 98 | 漸弱，短，柔順 1 | 50 → 0% | Transition Ramp Down Short Smooth 1 - 50 to 0% |
| 99 | 漸弱，短，柔順 2 | 50 → 0% | Transition Ramp Down Short Smooth 2 - 50 to 0% |
| 100 | 漸弱，長，俐落 1 | 50 → 0% | Transition Ramp Down Long Sharp 1 - 50 to 0% |
| 101 | 漸弱，長，俐落 2 | 50 → 0% | Transition Ramp Down Long Sharp 2 - 50 to 0% |
| 102 | 漸弱，中，俐落 1 | 50 → 0% | Transition Ramp Down Medium Sharp 1 - 50 to 0% |
| 103 | 漸弱，中，俐落 2 | 50 → 0% | Transition Ramp Down Medium Sharp 2 - 50 to 0% |
| 104 | 漸弱，短，俐落 1 | 50 → 0% | Transition Ramp Down Short Sharp 1 - 50 to 0% |
| 105 | 漸弱，短，俐落 2 | 50 → 0% | Transition Ramp Down Short Sharp 2 - 50 to 0% |

### 漸強

從沒有慢慢變到 100% 或 50%。

| 編號 | 名稱 | 力道 | 原文 |
| --- | --- | --- | --- |
| 82 | 漸強，長，柔順 1 | 0 → 100% | Transition Ramp Up Long Smooth 1 - 0 to 100% |
| 83 | 漸強，長，柔順 2 | 0 → 100% | Transition Ramp Up Long Smooth 2 - 0 to 100% |
| 84 | 漸強，中，柔順 1 | 0 → 100% | Transition Ramp Up Medium Smooth 1 - 0 to 100% |
| 85 | 漸強，中，柔順 2 | 0 → 100% | Transition Ramp Up Medium Smooth 2 - 0 to 100% |
| 86 | 漸強，短，柔順 1 | 0 → 100% | Transition Ramp Up Short Smooth 1 - 0 to 100% |
| 87 | 漸強，短，柔順 2 | 0 → 100% | Transition Ramp Up Short Smooth 2 - 0 to 100% |
| 88 | 漸強，長，俐落 1 | 0 → 100% | Transition Ramp Up Long Sharp 1 - 0 to 100% |
| 89 | 漸強，長，俐落 2 | 0 → 100% | Transition Ramp Up Long Sharp 2 - 0 to 100% |
| 90 | 漸強，中，俐落 1 | 0 → 100% | Transition Ramp Up Medium Sharp 1 - 0 to 100% |
| 91 | 漸強，中，俐落 2 | 0 → 100% | Transition Ramp Up Medium Sharp 2 - 0 to 100% |
| 92 | 漸強，短，俐落 1 | 0 → 100% | Transition Ramp Up Short Sharp 1 - 0 to 100% |
| 93 | 漸強，短，俐落 2 | 0 → 100% | Transition Ramp Up Short Sharp 2 - 0 to 100% |
| 106 | 漸強，長，柔順 1 | 0 → 50% | Transition Ramp Up Long Smooth 1 - 0 to 50% |
| 107 | 漸強，長，柔順 2 | 0 → 50% | Transition Ramp Up Long Smooth 2 - 0 to 50% |
| 108 | 漸強，中，柔順 1 | 0 → 50% | Transition Ramp Up Medium Smooth 1 - 0 to 50% |
| 109 | 漸強，中，柔順 2 | 0 → 50% | Transition Ramp Up Medium Smooth 2 - 0 to 50% |
| 110 | 漸強，短，柔順 1 | 0 → 50% | Transition Ramp Up Short Smooth 1 - 0 to 50% |
| 111 | 漸強，短，柔順 2 | 0 → 50% | Transition Ramp Up Short Smooth 2 - 0 to 50% |
| 112 | 漸強，長，俐落 1 | 0 → 50% | Transition Ramp Up Long Sharp 1 - 0 to 50% |
| 113 | 漸強，長，俐落 2 | 0 → 50% | Transition Ramp Up Long Sharp 2 - 0 to 50% |
| 114 | 漸強，中，俐落 1 | 0 → 50% | Transition Ramp Up Medium Sharp 1 - 0 to 50% |
| 115 | 漸強，中，俐落 2 | 0 → 50% | Transition Ramp Up Medium Sharp 2 - 0 to 50% |
| 116 | 漸強，短，俐落 1 | 0 → 50% | Transition Ramp Up Short Sharp 1 - 0 to 50% |
| 117 | 漸強，短，俐落 2 | 0 → 50% | Transition Ramp Up Short Sharp 2 - 0 to 50% |
