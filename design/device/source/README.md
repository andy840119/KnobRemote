# 產生和預覽圖片

| 檔案 | 用途 |
| --- | --- |
| [build.py](build.py) | 畫出 `design/device/` 的所有 SVG，並更新 README 裡的表格和圖片大小 |
| [preview.py](preview.py) | 把一種情境的圖拼成一張，修改 style 前後拿來看 |

只需要 Python 3.9 以上和 `pip install fonttools`。第一次執行 `build.py` 會下載字型和圖示。`preview.py` 找得到 Chrome 或 Chromium 時會多存一張 PNG。

## 修改 style 的流程

1. **選情境：** 從下面的表選一種，或直接說出 control、元件的名稱。
2. **看現在的樣子：** `python preview.py slider`。每張圖都有編號，可以說「第 3 張的指針太粗」。
3. **修改：** 改 `build.py`，不要直接改 SVG。
4. **看修改前後：** `python build.py`，再執行 `python preview.py slider --compare`。執行 `python preview.py --compare` 會列出所有受影響的圖，包括沒有預期到的。
5. **確認後才更新文件：** 樣子確定之後，再改 README、`constants/` 和 `spec/` 裡的數值和規則，一起開 PR。

使用 Claude Code 時，直接說想改哪裡的 style 就會照這個流程進行，步驟寫在 [SKILL.md](../../../.claude/skills/device-style/SKILL.md)。

## 情境

`python preview.py` 會列出全部的名稱。

| 情境 | 內容 |
| --- | --- |
| `overview` | 每種畫面一張，看整體風格 |
| `slider`、`select`、`weather` 等 | 一個 control 的所有圖：在 panel 的樣子、全螢幕 UI、操作過程 |
| `home`、`panel`、`settings`、`countdown` 等 | 一個畫面資料夾的所有圖 |
| `ring-level`、`middle-value`、`ring-bottom-button` 等 | 一個 UI 元件的各種狀態，加上所有用到它的畫面 |
| `ring`、`middle` 等 | 一類 UI 元件的所有圖 |
| `combinations` | 外圈、中間、按鈕怎麼組合 |
| `adjust` | 轉旋鈕調整數值的畫面放在一起 |
| `choose` | 從幾個選項裡選一個 |
| `trigger` | 執行動作、開和關 |
| `apply` | 要按套用才送出 |
| `read-only` | 只能看的內容 |
| `status` | 裝置狀態和提醒 |
| `panels` | 所有 panel，以及每種 control 在 panel 的樣子 |
| `animations` | 動畫的分格圖 |
| `light-theme` | 淺色 |

要新增情境時，在 `preview.py` 的 `SITUATIONS` 加一行。新增 control 或元件的資料夾不用另外設定。

## 比較不同的做法

還沒決定時，可以把每種做法各畫到一個資料夾，再放在一起比較：

```sh
python build.py --out /tmp/a      # 改成做法 A 之後
python build.py --out /tmp/b      # 改成做法 B 之後
python preview.py slider --version A=/tmp/a --version B=/tmp/b
```

`--out` 不會動到 `design/device/` 的圖和文件。

[回到裝置畫面設計](../README.md)
