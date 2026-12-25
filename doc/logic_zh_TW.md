# randname 業務邏輯說明（正體中文）

Copyright (C) 2026 HQZ-OhNone <ohnone_hqz@outlook.com>

This program is free software: you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later
version. This program is distributed in the hope that it will be useful, but
WITHOUT ANY WARRANTY; see the GNU General Public License for more details.

本文記錄 randname 3.12.1 的實際行為、隱藏機制與邊界。簡體中文見
`logic_zh_CN.md`，英文見 `logic_en_US.md`。

## 1. 術語與模式

| 內部識別 | 正體介面 | 簡體介面 | English | 頁面 |
| --- | --- | --- | --- | --- |
| `Multi` | 多抽 | 多抽 | Multi | 多抽頁面 |
| `Single` | 單抽 | 单抽 | Single | 多抽頁面（數量 1） |
| `Lift` | 減量抽 | 减量抽 | Lift | 減量抽頁面 |
| `ScrollMulti` | 滾動多抽 | 滚动多抽 | ScrollMulti | 滾動多抽頁面 |
| `ScrollSingle` | 滾動單抽 | 滚动单抽 | ScrollSingle | 滾動多抽頁面（數量 1） |
| `ScrollLift` | 滾動減量抽 | 滚动减量抽 | ScrollLift | 滾動減量抽頁面 |

- 單抽與滾動單抽只是選單快捷方式，不建立獨立頁面或控制器。
- 結果、日誌與記憶仍使用 `Multi`、`Lift`、`ScrollMulti`、`ScrollLift` 作為
  `mode` 欄位。
- 使用者可見文字不再直接顯示 `ScrollMulti` 等內部識別。

## 2. 檔案與職責

| 路徑 | 職責 |
| --- | --- |
| `main.py` | 啟動、主視窗、選單、狀態列、底部模式列、頁面切換、記憶回填 |
| `lib/version.py` | `APP_VERSION = "3.12.1"` |
| `lib/Multi.py` | 多抽演算法 |
| `lib/Lift.py` | 減量抽演算法 |
| `lib/ScrollMulti.py` | 滾動多抽控制器 |
| `lib/ScrollLift.py` | 滾動減量抽控制器（繼承 ScrollMultiController） |
| `lib/OutputView.py` | 非滾動輸出框自適應；滾動模式固定格子 `SlotOutputView` |
| `lib/TextViewer.py` | 唯讀即時說明/授權/日誌檢視器 |
| `lib/UpdateDialog.py` | 檢查更新視窗、GitHub Releases 查詢與版本比較 |
| `lib/StateManager.py` | 設定、記憶結果、日誌 |
| `lib/importnames.py` | 名單載入 |
| `lib/ThemeManager.py` | 主題與 QSS |
| `lib/BackgroundWidget.py` | 主題背景圖、裁切、漸變模糊與陰影 |
| `lib/WindowTheme.py` | Windows 標題欄顏色 |
| `lib/LanguageManager.py` | 語言包與回退 |
| `ui/*.ui` | Qt Designer 原始檔 |
| `lib/ui_*.py` | `pyside6-uic` 產物，建置前重新產生 |
| `config/*.toml` | 設定、名單、主題、語言 |
| `doc/memory.json` | 各模式最近結果（僅供匯出/匯入） |
| `doc/log.log` | 持久日誌 |

## 3. 啟動流程

1. 顯示 GPL 橫幅。
2. `_bootstrap_config()` 先讀取設定（僅 TOML，供啟動框決定尺寸），失敗時讀
   `.config.default.toml`，再失敗使用內建設定。
3. 建立 `QApplication`。
4. `_splash_settings()` 解析 `[splash]` 的 `enabled`/`mode`/`duration_ms` 並夾緊非法值。
5. 立即載入、縮放並顯示啟動畫面；依 `size_mode`/`screen_ratio`/`aspect_ratio`
   保持比例，顯示後執行 `processEvents()`，其餘掃描與載入都排在啟動框之後。
6. `_draw_splash_version()` 在右下角繪製 `v3.12.1`；字號始終依圖片寬度的三分之一
   自動縮放，文字固定為純白色，不提供字號或顏色設定。
7. 啟動框顯示後才匯入 `lib.SingleInstance` 並檢查單實例；同一版本已在執行時
   喚醒既有視窗、關閉啟動框並退出。
8. 載入圖示，再以 `_startup_file_check()` 收集可恢復檔案警告；`required` 目前恆為空。
9. 匯入 `lib` 模組。
10. 圖示、啟動圖、說明、授權、日誌與記憶路徑固定於程式碼，不再有可設定路徑段。
11. 不讀取記憶偏好；每次啟動都從設定檔與獨立設定檔讀取介面狀態。
12. 日誌等級：`[logging].level` > `INFO`；該等級只控制檔案寫入。
13. 主題：`theme.toml` 的 `default` > `config.toml` `app.theme`（舊鍵） > 第一個主題。
14. 語言：`language.toml` 的 `preferred` > `config.toml` `app.language`（舊鍵） > 系統語言 > `en_US`。
15. 名單：`[app].roster` > 第一組名單。
16. 模式：`[app].default_mode` > `Multi`；數量固定從 1 開始。
17. 建立 `MainWindow`、套用主題；主視窗是否立即顯示取決於 `[splash].mode`。
18. `[splash].mode = 1` 時先只顯示啟動畫面，剩餘時間到後才顯示主視窗並關閉啟動畫面；其他模式在主視窗就緒後立即顯示並關閉啟動畫面。
19. 啟動分階段計時：`main()` 內於 entry/app 後記錄 pixmap_load、pixmap_scale、version_draw、splash_show、splash、precheck、libs、data、window、reveal 各點，主視窗顯示後由 `_startup_summary()` 換算為相對 `_START_ANCHOR`（模組匯入起點）的毫秒字串，以一行 `action=startup_timing` 寫入 `doc/log.log`。此功能常開；重複啟動與必要檔缺失等提前退出路徑不記錄。

## 4. 設定優先順序

主題：

```
theme.toml default（有效）
  > config.toml [app].theme（舊鍵）
  > 第一個主題
```

語言：

```
language.toml preferred（有效）
  > config.toml [app].language（舊鍵）
  > 系統語言
  > en_US
```

其他：

- 名單：`[app].roster` > 第一組。
- 模式：`[app].default_mode` > `Multi`。
- 日誌等級：`[logging].level` > `INFO`。
- 數量：固定從 1 開始。
- 視窗：每次啟動都由 `[window]` 計算初始尺寸，不讀取記憶尺寸。

啟動時不會從記憶檔還原主題、名單、日誌等級、模式、語言、數量或視窗尺寸。

## 5. 視窗與狀態列

### 初始尺寸

`_configured_size()`：

1. `size_mode = "fixed"` 且 `width`/`height` 為正整數時直接使用。
2. 否則讀取 `screen_ratio`（預設 0.75，限制 0.05~1.0）與
   `aspect_ratio`（預設 1.5）。
3. `width = screen_width * screen_ratio`。
4. `height = width / aspect_ratio`。
5. 若 `height > screen_height * screen_ratio`，改用高度上限並重算寬度。
6. 回傳至少 1 的整數。

`size_mode = "maximum"` 時不計算上述尺寸；`_window_is_maximized()` 判斷後只設定最小尺寸，`reveal_window()` 以 `showMaximized()` 顯示。重新整理設定時，可見視窗也會立即最大化。

啟動畫面使用相同演算法，預設 `screen_ratio = 0.25`、`aspect_ratio = 2.0`。

啟動畫面關閉時機由 `[splash].mode` 決定：

- `mode = 0`：主視窗就緒後立即 `window.show()` 並關閉啟動畫面。
- `mode = 1`：只顯示啟動畫面，等 `duration_ms - splash_timer.elapsed()` 到點後再 `window.show()` 並 `splash.finish(window)`。
- 延後顯示主視窗是為了避開 Wayland：Wayland 不支援 `QSplashScreen` 置頂，主視窗一旦提前顯示就會完全蓋住啟動畫面。
- `_splash_wait_ms(mode, duration_ms, elapsed_ms)` 計算剩餘毫秒數，其他模式回傳 0。

### 拉伸與持久化

- `resizable = true` 允許拖動邊緣，最小尺寸 640×480。
- `resizable = false` 使用 `setFixedSize()`。
- 內容變化永遠不會改變視窗尺寸。
- 拉伸後尺寸不會寫入記憶；下次啟動仍使用設定檔的初始尺寸。
- 「檔案 > 重新整理程式狀態」不重設視窗尺寸。

### 狀態列

- 左側顯示 `showMessage()` 臨時訊息。
- 右側永久顯示模式、名單、數量、主題、語言、日誌等級、版本，以 `|` 分隔。
- `[statusbar].show_*` 可逐項隱藏。
- 模式、名單、數量、主題、語言、日誌等級或設定變更後呼叫
  `_update_status_info()`。
- 版本來自 `lib/version.py`。

### 底部模式切換列

- 中央區域堆疊頁下方（`gridLayout` 第 1 行、狀態列之上）以裸 `QHBoxLayout` 排入
  `←`、目前模式、`→` 三個按鈕，靠左對齊；不套容器 QWidget，避免主題 QSS 為容器
  刷不透明底色而遮住背景圖。
- 三個按鈕均為 `QPushButton`，樣式由主題全域按鈕 QSS 自動提供，與頁面按鈕同款；
  字型跟隨 `[ui].font_family`，大小取 `[ui].button_font_size` 與 14 的較小值。
- 左右箭頭依 `MODE_NAV_ORDER`（Multi→Lift→ScrollMulti→ScrollLift）循環切換、
  首尾回繞，內部重用 `_switch_mode()`，語意與選單切換完全一致（含目標模式狀態
  重設與 `mode_switch` 日誌）。
- 模式按鈕文字為目前模式名（重用 `mode.*` 語言鍵，由 `_update_status_info()`
  同步整理）；點擊呼叫 `menu_mode.exec()` 在按鈕下方彈出選單列「模式」選單，
  共用同一 QMenu 實例，效果與選單一致。
- 提示氣球使用 `mode_nav.prev` / `mode_nav.current` / `mode_nav.next` 鍵，三語同步。

## 6. 輸出框自適應

### 6.1 非滾動模式（OutputView）

`lib/OutputView.py` 包裝一個 `QLabel`：

1. `setSizePolicy(Expanding, Ignored)`、`setMinimumSize(0, 0)`：保留 `.ui` 的
   160 水平 stretch，垂直高度完全由佈局列 stretch 決定，
   `minimumSizeHint` 不撐大視窗。
2. 基準字號 `[ui].display_font_size`；下限 `display_min_font_size`；步長
   `display_font_step`；行距 `display_line_spacing`；內距 `display_padding`。
3. 姓名依顯示寬度貪婪分行，姓名間兩個空格，不會從姓名中間斷開。
4. 先用基準字號排版；基準字號放不下時依內容所需高度擴張輸出框，而不是一次
   佔滿可用空間；擴張後仍放不下才逐步縮字號。
5. 極端長姓名在最小字號仍超寬時，允許 Qt 在字元間換行。
6. `set_message()` 用於「等待輸入」「暫無結果」，固定使用基準字號。
7. `resizeEvent` 重新排版；收合狀態下才取樣基準高度，避免記錄擴張過渡尺寸。

### 6.2 滾動模式（SlotOutputView）

`SlotOutputView` 沿用原輸出 `QLabel` 作為背景容器，內部用 `_SlotGrid` 手動擺放子 `QLabel`：

1. `begin_round(pool, quantity)` 建立 `quantity` 個固定格子。
2. 第一次 `set_names()` 時計算並鎖定佈局：目標列數以
   `round(sqrt(N * H / W))` 估算；比較所有欄數組合，優先字號最大，字號相同時
   優先真正放得下的佈局，再選擇最接近目標列數者。6 人、寬輸出框通常為 2 列 ×
   3 欄。
3. 每格等寬等高，文字水平/垂直置中；最後一列不足時整列置中。
4. 鎖定後每次 tick 只更新文字，格子幾何不變，已停止的名字不會移動。
5. 基準字號在收合高度下放不進時，依內容所需高度逐步擴張輸出框；擴張後仍
   放不下才縮小字號並重新鎖定。
6. `clear_round()`、下一輪 `start()`、重設或匯入結果時清除鎖定；調整數量不
   立即破壞目前結果，由下一輪 `begin_round()` 重建。
7. 匯入歷史結果時依結果人數建立格子並計算一次佈局。
8. ScrollMulti 與 ScrollLift 共用此視圖。

## 7. 多抽（Multi）

`Multi.Multi(alllist, quantity)`：

1. `quantity > len(alllist)` 時回傳 `outdict = {}`。
2. 否則從完整名單無放回隨機抽取。
3. `outdict` 重新編號為 `"0"`, `"1"`, ...，每項
   `{"code": 原鍵, "name": 姓名}`。
4. 時間格式 `%Y-%m-%d-%H:%M:%S`。
5. 每次抽取都從完整名單開始。

結果：

```json
{
  "mode": "Multi",
  "quantity": {"total": 9, "selected": 3},
  "time": "2026-10-18-12:00:00",
  "outdict": {"0": {"code": "1", "name": "王小明"}}
}
```

## 8. 減量抽（Lift）

`Lift.Lift(alllist, Liftdict, quantity)`：

1. `Liftdict` 是目前剩餘名單；第一次由 `MainWindow` 傳入完整名單。
2. `Liftdict` 為空或 `quantity > len(Liftdict)` 時，`outdict = {}`，
   `Liftdict` 原樣回傳。
3. 否則無放回抽取，`outdict` 每項為單鍵包裹 `{原鍵: 姓名}`。
4. `Liftdict` 更新為未抽中者。
5. `quantity`：
   - `total`：完整名單人數；
   - `wasted`：`total - 抽取前 Liftdict 人數`；
   - `selected`：本次抽取數；
   - `Lift`：`抽取前 Liftdict 人數 - selected`，即本輪後剩餘人數。
6. `alllist` 直接引用完整名單，會寫入記憶。
7. 「重設」清空 `lift_current_dict`，數量不變。
8. 切換名單或重新整理後名單內容有變時清空狀態。

## 9. 滾動多抽（ScrollMulti）

`ScrollMultiController`：

- 建構時複製名單；`quantity` 預設 1；計時器間隔
  `max(1, 1000 // rate)`。
- `start()`：
  1. 名單為空時警告並返回。
  2. `total = min(quantity, len(names))`；請求數過大時警告。
  3. `pool = dict(names)` 作為本輪共享池。
  4. 建立 `total` 個 reel，各有隨機順序與索引。
  5. 呼叫 `view.begin_round(pool.values(), total)` 建立固定格子；第一次 tick 時鎖定本輪佈局與字號。
  6. 立即 `_tick()`，再啟動計時器。
- `_tick()` 推進每個 active reel；順序用完重新洗牌；若鍵已不在池中則重新洗牌。
- `stop_next()`：
  1. 取第一個 active reel。
  2. 標記 inactive。
  3. 若目前鍵已被先前的 reel 固定，從剩餘池補抽。
  4. 從池中移除該鍵。
  5. 重建所有 active reel 的順序，避免再出現已固定姓名。
  6. 刷新輸出。
  7. 沒有 active reel 時完成。
- 按鈕：執行中「停止（剩餘/總數）」，閒置「抽取」。
- `_finish()` 停止計時器、建立結果、恢復按鈕、呼叫
  `on_result(result, meta)`。
- 結果：`mode = "ScrollMulti"`、短橫線時間、
  `quantity.total = len(names)`、`quantity.selected = total`、`outdict`
  依停止順序編號，同一輪 code 不重複。
- `show_result()` 從記憶恢復顯示，不啟動滾動。
- `update_names()` 名單變更時重置；`update_rate()` 只改間隔；`set_quantity()` 在閒置時清除佈局鎖定，下一輪重新佈局。

## 10. 滾動減量抽（ScrollLift）

`ScrollLiftController` 繼承 `ScrollMultiController`，增加跨輪剩餘池：

- `lift_pool` 初始為完整名單。
- `start()`：
  1. `lift_pool` 為空時警告並返回；狀態列顯示「剩餘名單已空，請重設後繼續」。
  2. `available = len(lift_pool)`；`total = min(quantity, available)`。
  3. 記錄 `round_available = available`。
  4. `pool = dict(lift_pool)`。
  5. 建立 reel、鎖定字號、啟動計時器。
- 停止邏輯繼承；本輪固定者從 `pool` 移除。
- `_finish()` 先設 `lift_pool = dict(pool)`，再走父類完成流程。
- 結果：
  - `mode = "ScrollLift"`；
  - `quantity.total = len(names)`；
  - `quantity.wasted = total - round_available`；
  - `quantity.selected = total`；
  - `quantity.Lift = round_available - total`；
  - `outdict`：本輪抽中者；
  - `alllist`：完整名單；
  - `Liftdict`：本輪後剩餘名單。
- `reset()` 恢復 `lift_pool = dict(names)`，清空輸出，數量不變。
- `show_result()` 還原 `Liftdict`；舊記憶沒有 `Liftdict` 時，用完整名單減去
  `outdict` 的 code 還原。
- 匯入記憶只還原結果與剩餘池，不切換目前主題/語言。

## 11. 單抽與滾動單抽別名

- 選單「單抽」→ `_show_single_page()`：多抽數量設 1、更新標籤、切到多抽頁。
- 選單「滾動單抽」→ `_show_scroll_single_page()`：滾動多抽數量設 1、更新
  控制器、切到滾動多抽頁。
- `default_mode` 相容：`Single` → 多抽數量 1；`ScrollSingle` → 滾動多抽數量 1；
  非法值 → 多抽。
- 不建立 `Single.py`、`ScrollSingle.py`、`WidgetScrollSingle.ui` 或獨立頁面。

## 12. 記憶檔

```json
{
  "last_results": {
    "Multi": null,
    "Lift": null,
    "ScrollMulti": null,
    "ScrollLift": null
  }
}
```

- 記憶檔只保存各模式最近結果，不再保存主題、名單、模式、語言、日誌等級、數量或視窗尺寸。
- 執行期結果條目通常為 `{"result": ..., "meta": ...}`；Multi/Lift 使用
  `{"result": ..., "time": ...}`。
- UTF-8、`ensure_ascii=False`、`indent=2`。
- `save_memory()` 先寫 `.tmp` 再原子替換。
- `_normalize_memory()` 只保留 `last_results`，丟棄舊 `preferences` 與 `loaded_config`。
- 舊 `ScrollSingle` 條目會被忽略。
- 每次抽取/滾動完成後儲存結果。
- 主題、名單、語言、日誌等級、模式、數量和視窗尺寸變化都不再寫入記憶檔。
- 匯入/匯出不寫 `config/`，也不改變目前介面狀態。
- 匯入舊記憶檔時只還原 `last_results`；其中的 `preferences`、`loaded_config` 會被忽略。
- 記憶損壞時回退為只含 `last_results` 的預設結構，不阻止啟動。

## 13. 日誌

- `StateManager.configure_logging()` 將根 logger 設為 DEBUG 並安裝 `_SessionLogHandler`。
- Handler 始終將記錄存入 `SESSION_LOG_RECORDS`，再依所選等級寫入 `doc/log.log`。
- `StateManager.log()` 寫出精簡單行：

```
time=2026-10-18 12:00:00 level=INFO action=Multi result=(...)
```

- 欄位順序：`time` → `level` → `action` → `result` → `error`。
- `StateManager.log()` 也會先寫入 `SESSION_LOG_RECORDS`，再判斷檔案等級；因此日誌視窗始終包含本次執行的全部等級。
- 日誌檢視器把工作階段記錄渲染為 HTML，並為行首的 `level=...` 或 `[INFO]` 等級標記上色。
- `_log_value()` 將換行/製表符換成空格，`{}[]` 換成 `()`，保證單行。
- 低於目前等級的記錄不寫入。
- 「關於 > 程式日誌」讀取日誌檔，不只顯示本次工作階段記憶體。
- 檢視器每 `[viewer].refresh_ms` 檢查檔案修改時間/大小。

## 14. 內部文字檢視器

`lib/TextViewer.py`：

- 說明/授權：`QTextBrowser` + `setMarkdown()`。
- 日誌：`QTextBrowser` + `setHtml()` 高亮等級。
- 唯讀、停用復原/重做。
- 非模態，可一邊執行程式一邊查看。
- `QFileSystemWatcher` 監聽檔案與父目錄；`QTimer` 輪詢備援。
- 說明與授權每次開啟都回到頂端；日誌保留跟隨底部，使用者上捲後不強制跳回。
- 尺寸依父視窗螢幕的 `availableGeometry()`；不超過
  `available * max_screen_ratio` 再減 24px，最大 900×680，小螢幕自動縮小。
- 觸控：`lib/Scrolling.py` 依裝置使用 `TouchGesture`／左鍵手勢、24px 單步、22px 捲動條、40px 關閉按鈕。
- 同一路徑重複開啟時啟用既有視窗。
- 說明/授權檔案修改後即時刷新。

## 15. 主題與語言

### 主題

- `config/theme.toml` 集中保存 `default` 與 `[themes.<鍵>]`。
- 每個主題含 `color_format`、多語言 `name`、`colors`。
- 支援 `HexA`、`Hex`、`RGBA`、`RGB`。
- `_stylesheet()` 覆蓋頁面/控件背景、輸出框 ID
  （`label_MultiOutput`、`label_LiftOutput`、`label_ScrollMultiOutput`、
  `label_ScrollLiftOutput`）、按鈕、選單選取、狀態列。
- ID 選擇器優先於 `.ui` 內的 `QLabel` 元素樣式。
- 主題名依目前語言、簡繁備援語言、系統語言、英語、鍵名回退。

### 語言

- `language.toml` 的 `preferred` 是首次啟動語言；舊 `app.language` 僅作後備。
- `LanguageManager.ENGLISH` 是內建備援。
- 缺少翻譯鍵時先找簡體/繁體對方，再回退英語，最後回退鍵名。
- 缺少整個簡體或繁體語言包時，用另一方合成該語言包。
- `{count}`、`{name}` 等佔位符必須保留。
- 切換語言立即刷新選單、按鈕、占位文案與狀態列，不清除目前結果。

## 16. UI 與選單

- 主視窗：`ui/Main.ui` → `lib/ui_main.py`。
- 頁面：多抽、減量抽、滾動多抽、滾動減量抽。
- 四個數量頁面在數量欄右側各有一個縱向 `QSlider`；`_prepare_quantity_slider()` 安裝觸控過濾器，`_set_quantity()` 統一同步數值、標籤、滑動條與滾動控制器。
- `_prepare_quantity_layout()` 把「增加／數量／減少」設為固定高度並在上下插入彈性空白，輸出框擴張時這組控件保持緊湊並置中，不隨輸出框拉伸；縱向滑動條仍隨輸出框高度伸展。
- 文字視窗：`ui/TextViewer.ui`；檢查更新視窗：`ui/Update.ui`。
- 模式選單順序：單抽、多抽、減量抽、分隔線、滾動單抽、滾動多抽、滾動減量抽。
- 關於選單：說明、程式日誌、檢查更新、記錄等級、分隔線、授權、專案原始碼、回饋。
- 專案與回饋網址硬寫在 `main.py` 的 `REPOSITORY_URL`、`FEEDBACK_URL`，
  不是設定項。
- 模式 QAction 未加入 `QActionGroup`；以目前頁面與 `current_mode` 為準。

## 17. 建置與發布

1. `pyside6-uic` 遍歷編譯全部 `ui/*.ui`，檔名轉小寫後輸出為 `lib/ui_<name>.py`；新增 `.ui` 不需修改建置腳本。
2. Nuitka 包含 `ui/randname1.png`、`ui/randname-start.png`、
   `.config.default.toml`、`.name.default.toml`、`config/`、`doc/`。
3. 已刪除 `WidgetScrollSingle.ui`、`ui_widgetscrollsingle.py`、
   `ScrollSingle.py`、`randname-start_v3.6.png`、`randname-start_v3.7.png`。
4. 版本在 `lib/version.py`；提交訊息使用 `3.10.1[upgrade]_...` 觸發發布。檢查更新使用 QtNetwork，建置時不再排除 `PySide6.QtNetwork`。
5. GitHub Actions 直接呼叫 `script/build.sh`（Linux）與 `script/build.bat`（Windows），不再重複打包命令；`build.bat` 在 `CI` 環境不暫停，手動執行仍會暫停。

## 18. 隱藏機制與邊界

### 輸出與視窗

- `Ignored` 尺寸策略是避免視窗被長文字撐大的關鍵，不要改回 `Expanding`。
- `setMinimumSize(0, 0)` 與手動分行共同防止版面最小尺寸傳播。
- 滾動模式每輪開始鎖定字號，避免 tick 時字號跳動。
- 使用者拉伸後重新排版；內容不會改變視窗尺寸。
- 極端長姓名在最小字號仍可能超寬，此時允許字元間換行。

### 滾動

- `ScrollMulti.pool` 是本輪共享池，`start()` 時從完整名單重建。
- 快速點擊可能發生在兩個 tick 之間；`stop_next()` 會檢查鍵是否仍可用。
- 每次停止後重建 active reel 順序，避免重複固定姓名。
- `quantity.total` 是完整名單人數；`quantity.selected` 是本輪實際抽取數。
- `ScrollLift.lift_pool` 跨輪保留；`quantity.wasted` 是此前已減量人數。
- ScrollLift 剩餘池為空時不會自動重設，必須按「重設」。
- 匯入 ScrollLift 記憶會還原 `Liftdict`，可繼續抽取。

### 減量抽

- 數量上限是完整名單長度，不是剩餘長度；剩餘不足時會得到空 `outdict`，
  介面顯示「暫無結果」，需調小數量或重設。
- `quantity.Lift` 是「本輪後剩餘人數」，不是「已減量數」。
- 匯入記憶不會還原 `lift_current_dict`。

### 記憶

- 記憶檔只保存 `last_results`；舊 `preferences`、`loaded_config` 讀取時會被丟棄。
- 匯入不寫 `config/`、不改名單或目前介面狀態。
- 記憶損壞時回退為只含 `last_results` 的預設結構，不阻止啟動。
- `save_memory()` 使用原子替換；不要直接寫 `memory.json`。
- 舊 `ScrollSingle` 條目會被忽略。

### 日誌與檢視器

- 日誌檔固定為 `doc/log.log`；程式日誌視窗顯示目前工作階段記憶體中的全部等級記錄。
- 檢視器非模態，關閉主視窗時一併關閉。
- 檔案被刪除時顯示「目前尚無日誌記錄」，並繼續監聽父目錄。
- 觸控行為依平台而異，需實機驗證。

### 安全

- 程式只會在使用者主動檢查更新或點擊專案、回饋連結時連網。
- 沒有密鑰、權杖、遙測或上傳。
- `config/` 唯讀；只寫入設定的記憶檔與日誌檔。
- `doc/memory.json`、`doc/log.log` 已加入 `.gitignore`。

## 19. 測試

- `script/test_output_fit.py`：非滾動單行/多行/縮字號；滾動固定格子、位置穩定、超長姓名重排、重設佈局。
- `script/test_memory.py`：只保留結果、舊偏好丟棄、匯入/匯出結果。
- `script/test_scroll_lift.py`：剩餘池、逐個停止、重設、數量越界。
- `script/test_config.py`：設定相容、非法值回退、啟動畫面等待、版本號字號換算、最大化模式與數量夾緊。
- `script/test_update.py`：版本號解析與新版本比較。

執行：`QT_QPA_PLATFORM=offscreen python -m unittest discover -s script -p 'test_*.py'`。

## 20. 版本

目前版本：**3.13.6**。

3.8.x 主要變更：

- 修正滾動多抽視窗閃動。
- 修正匯入記憶撐寬視窗與直接顯示字典內容。
- 所有模式共用輸出框自適應。
- 視窗可拉伸，但每次啟動使用設定尺寸。
- 狀態列資訊擴充。
- 單抽/滾動單抽別名。
- 新增滾動減量抽。
- 即時唯讀文字檢視器。
- 啟動畫面新圖與動態版本號。
- 設定註解與精簡。
- 業務邏輯文件多語言化。
- 啟動畫面版本號依圖片寬度三分之一自動縮放並固定純白。

## 21. 3.8.1 增補

- `OutputView` 尺寸策略由 `Ignored` 改為 `Expanding`，並保留 `.ui` 中 160 的水平
  stretch；否則 `QGridLayout` 會把寬度分給左右 spacer，輸出框只剩幾十像素。
- `OutputView` 始終保持 `wordWrap = True`。手動分行仍由 `pack_names()` 完成；
  `wordWrap` 只用於降低 `QLabel.minimumSizeHint()`，避免長姓名撐大視窗。
- 狀態列改為佔滿寬度的 `QWidget` 容器，內部用 `QHBoxLayout` 左對齊臨時訊息與
  全部資訊標籤；不再使用 `QStatusBar.showMessage()`，避免一般 widget 被臨時訊息隱藏。
- 臨時訊息透過 `_show_status_message()` 寫入 `status_message_label`；重新整理設定時
  保存/還原的也是該標籤文字。
- 「關於 > 回饋」改為二級選單：
  - `GitHub Issues`：開啟 `https://github.com/HQZ-OhNone/randname/issues`；
  - `Email`：呼叫系統郵件程式寄信至 `ohnone_hqz@outlook.com`；
  - 無法喚起郵件程式時，彈出資訊框顯示電子郵件地址。
- `EMAIL_ADDRESS` 與專案/回饋網址一樣硬寫在 `main.py`。
- 版本更新為 `3.8.1`。

## 22. 3.8.2 增補

- 啟動畫面 `mode = 1` 不再提前顯示主視窗；`reveal_window()` 在剩餘時間到後才 `window.show()` 並關閉啟動畫面，修正 Wayland 下啟動畫面被主視窗完全遮住、「一閃而過」的問題。
- 新增 `_splash_wait_ms()` 計算啟動畫面剩餘顯示時間；`mode = 0` 和其他模式回傳 0，維持「就緒即關閉」。
- 啟動時語言回到 `language.toml` 的 `preferred`，模式回到 `[app].default_mode`，數量從 1 開始。
- 版本更新為 `3.8.2`。

## 23. 3.8.3 增補

- `_draw_splash_version()` 改為依圖片寬度自動縮放：以 100px 探針字型量測 `v3.8.3`
  的寬度，再依目標寬度（圖片寬度的三分之一）反推實際像素字號；
  `_splash_version_pixel_size()` 負責換算，非法輸入回退為 1px。
- 字號嚴格隨啟動畫面縮放比例變化，不再讀取固定字號，也沒有最小字號跳變。
- 版本號文字固定為純白色 `#FFFFFF`；保留黑色半透明陰影以增強對比。
- 移除 `[splash].version_font_size` 和 `[splash].version_color`；舊設定中的這兩個鍵會被忽略。
- 邊距與陰影偏移依圖片尺寸等比縮放，避免不同解析度下位置偏移。
- 版本更新為 `3.8.3`。

## 24. 3.8.4 增補

- 刪除記憶設定功能：啟動時不再讀取主題、名單、日誌等級、模式、語言、數量或視窗尺寸偏好。
- 主題取 `theme.toml` 的 `default`；語言取 `language.toml` 的 `preferred`；名單、模式、日誌等級與視窗尺寸取 `config.toml`；數量固定從 1 開始。
- 移除 `[app].remember_preferences`、`[window].remember_size`，並刪除視窗尺寸防抖儲存、關閉儲存與啟動還原。
- 記憶檔只保留 `last_results`；舊檔中的 `preferences`、`loaded_config` 在讀取/匯入時被忽略，匯出檔也不再包含它們。
- `lib/OutputView.py` 新增 `SlotOutputView`、`_SlotGrid` 與 `choose_slot_layout()`。
- ScrollMulti 與 ScrollLift 改用固定格子；第一次抽取確定位置，滾動時只更新文字，超長姓名觸發重排並重新鎖定。
- 下一輪抽取、更改數量、重設或匯入結果時清除佈局鎖定。
- 新增固定格子佈局、位置穩定、超長姓名重排與記憶匯出匯入測試。
- 版本更新為 `3.8.4`。

## 25. 3.9.1 增補

- 輸出框 `.ui` 字號由 30 調整為 33，並重新產生 4 個 `lib/ui_*.py`。
- `[ui].display_font_size` 同步改為 33，`BUILTIN_CONFIG` 與 `OutputView` 的 fallback 也改為 33，確保執行時實際生效。
- `tests/` 加入 `.gitignore`，並從新提交取消追蹤；本機測試檔案保留，歷史提交不變。
- 版本更新為 `3.9.1`。

## 26. 3.9.3 增補

- 檢查更新僅在偵測到新版本時啟用「更新」；新增「手動查詢」開啟 Releases 頁面。
- `[update].timeout_ms`（預設 15000）控制 GitHub 請求逾時；修正螢幕與 `QByteArray` 型別問題。
- 姓名排版緊湊化；大螢幕下滾動格子依內容收攏並置中。
- 刪除 `[assets]`、`[paths]`，資源與文件路徑固定於程式碼。
- 日誌等級只過濾檔案輸出；程式日誌視窗顯示目前工作階段全部等級並高亮。
- 模式名稱與識別字統一為 Multi、ScrollMulti、ScrollSingle、Single、Lift、ScrollLift。
- 版本號更新到 3.9.3。

## 27. 3.9.2 增補

- `[window].size_mode` 新增 `maximum`：`_window_is_maximized()` 判斷後跳過尺寸計算，只設最小尺寸；`reveal_window()` 呼叫 `showMaximized()`。重新整理設定時可見視窗立即最大化。
- 四個模式頁在數量欄右側新增縱向 `QSlider`；`_prepare_quantity_slider()` 安裝 `_QuantitySliderTouchFilter`，把觸點縱向位置換算成數值，支援觸控拖動。
- `_set_quantity()` 統一更新數值、標籤、滑動條範圍與滾動控制器；`_refresh_quantity_ranges()` 在切換名單或重新整理設定時夾緊並同步四個模式。
- 新增 `lib/UpdateDialog.py`：以 `QNetworkAccessManager` 非同步查詢 GitHub Releases，`parse_version()`/`is_newer_version()` 比較版本；關閉視窗會中止未完成請求。
- 新增 `ui/Update.ui` 與 `ui/TextViewer.ui`，文字檢視器改用 `.ui`；建置腳本與 CI 遍歷全部 `ui/*.ui`。
- 檢查更新使用 QtNetwork，三個建置設定皆移除 `--nofollow-import-to=PySide6.QtNetwork`。
- 三語新增 `action.check_update`、`update.*` 文案；說明、README、歷史記錄同步到 3.9.2。
- 新增最大化模式、數量夾緊、版本比較測試。

## 28. 3.9.4 增補

- `UpdateDialog` 改用 `QJsonDocument.fromJson()`/`toVariant()` 解析 GitHub 回應，消除 `QByteArray.data()` 的 `memoryview.decode` 型別警告。
- 移除 `json`、`re`、`QFont` 與未使用的 `Qt`；`parse_version()` 改為手寫數字掃描，字型改用現有 `QFont` 副本。
- 快取 GitHub API 與 Releases 的 `QUrl`；更新按鈕狀態、手動查詢與逾時行為不變。
- 全專案 AST 掃描僅發現並移除上述 `Qt` 未使用 import。
- 版本號更新到 3.9.4。

## 29. 3.10.0 發佈說明

- 將 3.9.2–3.9.4 的累積改動合併到 `main`，並以 `3.10.0[upgrade]` 觸發 GitHub Actions 發佈。
- 本版本包含數量滑桿、啟動最大化、檢查更新、姓名緊湊排版、固定資源路徑、完整工作階段日誌高亮與模式名稱標準化。
- 版本號更新到 3.10.0。

## 30. 3.10.1 CI 維護

- 上次 3.10.0 打包的 annotations 僅有 Node.js 20 棄用警告與 `ubuntu-latest` 遷移提示。
- 所有官方 action 升級到 node24 版本：checkout v7.0.1、setup-python v7.1.0、cache v6.1.0、upload-artifact v7.0.2、download-artifact v8.0.2、action-gh-release v3.0.3。
- Ubuntu 任務固定為 `ubuntu-24.04`，避開 2026-10 至 2026-11 的 Ubuntu 26.04 遷移。
- 提交訊息改由 `COMMIT_MSG` 環境變數傳入 shell，避免表達式直接內插造成腳本注入風險。
- `actionlint v1.7.12` 校驗通過；版本更新到 3.10.1，提交不帶 `[upgrade]`，不觸發發佈。

## 31. 3.10.2 結構調整

- 建置腳本移至 `script/build.sh` 與 `script/build.bat`，執行時自動切回儲存庫根目錄。
- 6 支單元測試移至 `script/`，執行方式為 `.venv/bin/python -m unittest discover -s script -p 'test_*.py'`；刪除無引用的 `tests/config_49/`。
- 新增 `doc/project-manifest.json` 作為機器可讀索引，開發前先查此檔再按需讀取。
- 新增 `script/last-history-reader.sh`，歷史摘要只寫入 `/tmp`；`doc/releasenote.md` 僅供 CI 與發佈流程讀取。
- GitHub Release 正文改為從 `doc/releasenote.md` 截取對應版本段落，缺少時使用後備說明。
- 版本更新為 3.10.2。

## 32. 3.10.3 增補

- 主題可選 `[themes.<鍵名>.background]`：`BackgroundWidget` 在中央內容區自繪背景，支援 `cover`、`contain`、`center`、`tile`；`blur_direction` 支援 `uniform`、`horizontal`、`vertical`、`diagonal`、`center-out`、`out-center`。未寫 `blur_radius` 時預設 24，整張均勻模糊。相對 `image` 路徑以 `ui/` 為基準。
- 預設主題 `randname-dark` 沒有 background 表，外觀不變；新增 `randname-bg-light` 範例主題使用 `ui/randname-start.png`。
- 背景圖只覆蓋中央內容區；選單列與狀態列保持主題底色，並由背景圖層在上下邊緣繪製漸層陰影。
- 固定尺寸模式若寬或高大於可用螢幕，`_fixed_size_exceeds_screen()` 會讓視窗暫時最大化；不改寫設定檔，還原時使用不超出螢幕的尺寸。
- 「檔案 > 初始化」呼叫 `StateManager.reset_memory()`，四模式數量回到 1、清除結果與滾動池，並清理 Qt pixmap 快取；不清除日誌，初始化動作寫入 `initialize` 日誌。
- 修正多抽與減量抽滑桿：`_prepare_quantity_slider()` 原本傳入小寫 `"multi"`／`"lift"`，與 `_set_quantity()` 的標準模式常數不符，導致拖動無效。
- Windows 標題欄由 `WindowTheme.apply_titlebar()` 透過 DWM 設定；Win11 使用 caption/text/border color，Win10 回退 immersive dark mode，非 Windows 直接跳過。
- `randname-start.png` 原本就是啟動畫面資源，背景功能直接重用，不再產生額外圖片。測試總數 54。
- 版本更新為 3.10.3。

## 33. 3.11.0 背景資源整理

- 移除 `ui/background-example.png` 與 `script/make_background_example.py`；`randname-bg-light` 直接使用既有的 `ui/randname-start.png`。
- `randname-start.png` 原本已由建置腳本與 CI 打包，移除重複資產後不再需要額外的 data-file 條目。
- Release 流程維持從 `doc/releasenote.md` 截取版本段落，並在 body 末尾保留 `Built from commit: ...`。
- 版本更新為 3.11.0。

## 34. 3.11.1 介面改版

- 「主題」選單改為深色/淺色兩欄：`ThemeManager.is_light_theme()` 依 `colors.background` 亮度分類，`_build_theme_menu()` 以 `QWidgetAction` + `QToolButton` 呈現，切換語言時重建。
- 刪除「中性深色」「中性淺色」兩個主題，主題總數由 15 減為 13。
- 全部淺色主題改為帶主題色的柔和底色（頁面、面板、按鈕、邊框與強調色同步調整），不再使用接近純白的背景。
- 輸出框顏色改由 `[themes.<鍵名>.output]` 的 `background`/`foreground`/`border` 控制；移除 `ui/Widget*.ui` 中寫死的結果框底色、白字與藍色邊框。深色主題統一取值 `#141414FF`/`#FFFFFFFF`/`#4A90E2FF`，外觀與舊版一致；舊 `colors.display_*` 仍作為後備。
- 檢查更新視窗的大字改為跟隨主題前景色，正文框改用 `panel` 底色與 `border` 邊框，不再寫死深色樣式；正文改為顯示最新 Release 說明（查詢成功用 API 的 `body`，離線用 `doc/releasenote.md` 的最新版本段落），不再顯示 `history.md`。
- `lib/WindowTheme.apply_titlebar()` 設定 DWM 屬性後再呼叫 `SetWindowPos(..., SWP_FRAMECHANGED)` 與 `DwmFlush()` 強制重畫標題欄；`_select_theme()` 先上色再刷新背景，並在事件迴圈閒置時補一次，消除切換主題時標題欄的延遲。
- `[window]` 新增 `fullscreen`：為 true 時啟動直接 `showFullScreen()`，優先於 `size_mode`；執行中重新載入設定關閉該項會先 `showNormal()` 再依尺寸模式重排。
- `OutputView` 與 `SlotOutputView` 新增 `_OutputExpansion`：僅在最小字號仍放不下時，把輸出框所在列的 stretch 設為 1 以佔用視窗上下空白；`set_message()`、`clear_round()` 或人數減少時恢復。使用重入旗標避免版面遞迴。
- 版本更新為 3.11.1。


## 35. 3.11.2 啟動與更新改進

- 新增單實例保護：同一版本的 randname 只會存在一個視窗；即使把相同版本複製到其他目錄，也會連到同一個視窗。不同版本可同時執行。
- 檢查更新同時向 GitHub 直連與 `[update].mirror_prefixes` 鏡像發出請求，首個有效回應即採用；全部失敗才顯示失敗並記錄各通道錯誤。
- 更新視窗改用 Markdown 渲染完整的 `doc/releasenote.md`，保留所有 `## vX.Y.Z` 版本標題；查詢成功時用線上最新 Release 正文同步對應版本。
- 更新視窗改用逐像素平滑滾動與觸屏手勢；「更新」按鈕開啟瀏覽器失敗時不再靜默關閉，會留在視窗顯示可選取的網址。
- 「檔案 > 初始化」不再彈窗詢問，仍會重置四模式、清空記憶並在狀態列與日誌記錄。
- 切換模式時先重置目標模式的顯示；Multi、ScrollMulti 清空結果與滾動池，Lift、ScrollLift 保留已抽名單與數量。
- 說明與授權文件每次開啟都回到頂端；程式日誌仍自動跟隨最新行。
- 簡體與繁體語言包互為備援：缺少語言包或單一詞條時自動使用另一方，名單與主題名稱同樣適用。
- 修正名字過多時輸出框被誤收合、改用最小字號擠壓的問題；主題或樣式重繪後會重新排版並保持正常格子。
- 版本更新為 3.11.2。

## 36. 3.11.3 啟動框與打包流程

- 啟動順序改為「讀取最小設定 → 建立 `QApplication` → 立即顯示啟動框 → 單實例檢查 → 圖示與檔案檢查 → 載入 `lib` 與 `MainWindow`」，掃描與載入不再擋在首屏之前。
- 新增 `_splash_settings()`：集中解析 `[splash].enabled`/`mode`/`duration_ms`，非整數或布林值回退 1000，負數夾緊為 0。
- `build.bat` 先安裝相依再編譯 UI，加入 `errorlevel` 檢查；`CI` 環境不執行 `pause`，手動執行仍會在結束或失敗時暫停。
- GitHub Actions 直接呼叫 `script/build.sh` 與 `script/build.bat`，移除重複的安裝、UI 編譯與 Nuitka 命令；產物校驗、命名、上傳與 Release 仍由工作流負責。
- 版本更新為 3.11.3。

## 37. 3.11.4 顯示框版面與日誌改進

- 輸出框垂直尺寸策略由 `Expanding` 改為 `Ignored`：長姓名換行產生的 `minimumSizeHint` 不再撐大視窗或殘留舊行高，名字減少後輸出框能回到原始高度。
- `_OutputExpansion` 的收合基準高度改為防抖取樣，只在未展開、列 stretch 為 0 時記錄；收合時主動 `invalidate()` 與 `activate()`，避免過渡尺寸污染基準。
- 擴張策略改為「基準字號放不下時優先擴張，擴張後仍放不下才縮小字號」；`OutputView` 與 `SlotOutputView` 保持一致。
- `choose_slot_layout()` 評分加入「是否真正放得下」判斷；`_needs_expansion()` 走訪所有欄數，避免選到放不下的格子後誤擴張。
- 滾動模式調整數量時不再立即清除目前結果版面；下一輪 `begin_round()` 統一重建格子，避免已顯示結果被拉伸鋪滿輸出框。
- 四個抽取按鈕支援滾輪上滑觸發一次抽取，下滑保留原行為；連續滾輪以 120 單位累計一格。
- 正常啟動在日誌開頭追加三行空行；重複啟動不寫空行，只記錄一行 `action=startup result=duplicate_instance`。
- 正常操作日誌統一為結構化 `StateManager.log`，移除完整結果字典、模式切換除錯輸出與 `Multi`/`Lift` 的 `print` 除錯資訊；抽取日誌保留數量與詳細名單。
- 數量調整日誌改為掛起合併：調整時不立即寫入，在抽取、切換模式、開啟日誌等操作時寫一行最終值。
- 結構化日誌時間精確到毫秒。
- 版本更新為 3.11.4。

## 38. 3.11.5 動態擴張與滾輪加速

- 非滾動輸出框不再一遇到基準字號放不下就佔滿可用高度；
  `_OutputExpansion.set_target_height()` 依內容所需高度設定可見框最大高度，
  內容減少時同步收合。
- 滾動輸出框同樣依基準字號與格子佈局計算最小所需高度：12 人只擴張到約
  368 px，20 人才繼續增加到上限，而不是所有情況都一次佔滿。
- 輸出框所在列仍使用 stretch=1 留出空間，但 QLabel 最大高度決定實際可見
  背景框；擴張與收合都會主動失效佈局。
- 延遲重排計時器改為綁定輸出 QLabel，避免控件銷毀後回呼已失效的視圖。
- 四個抽取按鈕的滾輪上滑不再觸發點擊或開啟新一輪；滾動模式執行中上滑只呼叫
  `accelerate()` 額外推進目前輪次，下滑保持原行為。
- 一般多抽／減量抽沒有「目前輪次」可加速，滾輪上滑不執行抽取。
- 版本更新為 3.11.5。

## 39. 3.11.6 滾輪觸發目前抽取

- 滾動模式執行中，抽取按鈕上的滾輪上滑會觸發一次按鈕動作，即停止下一個滾動
  姓名；它不會在閒置狀態下啟動新一輪。
- 閒置時上滑只被過濾器消費，不呼叫按鈕，也不觸發「抽取」。
- 下滑保持原行為，不觸發抽取。
- Multi/Lift 同步完成、沒有活躍輪次，滾輪上滑仍不執行抽取。
- 版本更新為 3.11.6。

## 40. 3.12.0 數量控件不隨輸出框拉伸

- 新增 `_prepare_quantity_layout()`：將四個模式頁面的「增加／數量／減少」縱向
  尺寸策略設為 `Fixed`，並在該縱向佈局上下插入彈性空白。
- 輸出框依內容擴張時，數量按鈕與數字標籤保持原有高度並在數量欄中置中，不再
  被縱向拉成長條。
- 縱向數量滑動條仍隨輸出框高度伸展，屬於預期行為。
- 版本更新為 3.12.0。

## 41. 3.12.1 Linux AppImage 打包

- `script/build.sh` 在 Nuitka standalone 建置完成後，把 `build/main.dist` 或
  `build/randname.dist` 組成 `build/AppDir`，並產生 `AppRun`、
  `randname.desktop` 與圖示。
- 腳本自動下載 `appimagetool` 與 AppImage type2 runtime，輸出
  `build/randname-<版本>.linux.x64.AppImage`；可用 `APPIMAGETOOL`、
  `APPIMAGE_RUNTIME` 指定本機已有檔案。
- 設定 `SKIP_APPIMAGE=1` 可只保留 Nuitka standalone 目錄，適合不需要
  AppImage 的本機除錯。
- 打包時使用 `appimagetool --appimage-extract-and-run`，建置過程不要求系統安裝
  FUSE；最終 AppImage 在用戶端仍建議有 FUSE，缺少時可加
  `--appimage-extract-and-run`。
- CI 同時上傳 `tar.zst` 與 AppImage，GitHub Release 一併發布兩種 Linux 包。
- 版本更新為 3.12.1。

## 42. 3.12.2 啟動分階段計時

- `main.py` 模組頂部記錄 `_START_ANCHOR`（PySide6 匯入之前），`main()` 內於 entry/app/splash/precheck/libs/data/window/reveal 里程碑打點；主視窗顯示後寫入一行 `action=startup_timing` 日誌（見 §3 第 19 條）。
- `script/test_config.py` 新增 `_startup_summary()` 純函式單測 3 項。

## 43. 3.12.3 底部模式切換列

- 主視窗左下角新增 `←`/目前模式/`→` 按鈕行，循環切換四個模式頁面，模式按鈕彈出與選單列同源的「模式」選單（詳見 §5.4 底部模式切換列）。
- `config/language.toml` 三語 pack 各新增 `mode_nav.prev/current/next` 3 個鍵。
- 新增 `script/test_mode_nav.py`（7 項，離頻 Qt）。

## 44. 3.12.4 雙端獨立 splash 啟動器（實驗原型）

- 目標：在 Python/Qt 初始化之前以原生程式碼顯示啟動畫面，縮短老裝置體感啟動時間（本機基線：PySide6 匯入約 0.1–0.5s、QApplication 約 1s、首次渲染約 1s）。
- `lib/launcher_linux.c`：X11 override-redirect 視窗 + libpng 直貼；`fork`+`execv` 啟動同目錄 `randname`；就緒訊號用管道（子行程繼承寫端，環境變數 `RANDNAME_READY_FD` 傳遞 fd）；無 DISPLAY 時降級為透明轉發。
- `lib/launcher_win.cpp`：Win32 置頂彈窗 + GDI+ 繪圖；`CreateProcessW` 啟動同目錄 `randname.exe`，注入 `RANDNAME_READY_EVENT` 命名事件；`MsgWaitForMultipleObjects` 等待「事件／子行程退出／使用者關閉／60 秒逾時」。
- Python 端 `main.py` 新增 `_notify_launcher_ready()`：`reveal_window` 後寫管道位元組或 `ctypes OpenEventW/SetEvent`；無啟動器環境時安靜略過。重複啟動等提前退出無需通知——啟動器同時等待子行程HANDLE。
- 關閉時序：啟動器收到就訊號後立即銷毀 splash 視窗，之後仍阻塞等待子行程退出並透傳結束碼（AppImage FUSE 掛載須保持存活）。
- 建置整合：`script/build.sh` 將 dist 目錄定位前移並追加 gcc 編譯（缺 gcc/x11/libpng 時跳過）；`script/build.bat` 偵測 `cl` 後編譯；CI Linux 相依新增 `libx11-dev`、`libpng-dev`，Windows 新增 `ilammy/msvc-dev-cmd` 步驟。
- 預設入口不變（AppRun/desktop/發布說明仍指向主程式），啟動器僅隨包分發；已知差異：啟動器顯示原始 PNG，無 Python 繪製版號。
- 測試：`script/test_launcher_signal.py`（6 項）；Linux 原型本機編譯並通過 XWayland 實測（映射、就緒關閉、結束碼透傳、無 DISPLAY 降級、真實主程式端到端）；Windows 原型僅源碼契約測試，待 CI 編譯與真機驗證。

## 45. 3.12.5 Linux 啟動器白屏修復

- 根因：`XCreateImage` 以 `bitmap_pad=32` 宣告卻傳入 24 位緊湊 RGB 緩衝，Xlib 每像素讀 4 字節導致錯位；視窗正常映射但圖像內容從未正確寫入，使用者看到純白佔位背景。
- 修復：解碼後把 RGB 展開為 32 位 XRGB（小端字節序 B,G,R,0），`bytes_per_line` 改為 `img_w * 4`，並用 `XDestroyImage` 歸還緩衝。實驗對照：修復前視窗中心取樣 `ffffff`，修復後為 PNG 實際中心色 `dea0c8`。
- 回歸防護：`LauncherSourceTests.MARKERS_LINUX` 增加 `img_w * 4`、`xrgb` 標記；重新打包後需複測 splash 像素。

## 46. 3.12.6 消除 QSplashScreen 首顯 1 秒阻塞

- splash 塊細分打點：entry/app 後新增 pixmap_load、pixmap_scale、version_draw、splash_show 四個里程碑。
- 歸因（gdb 棧採樣）：圖片載入+縮放+版本號繪製合計 <30ms；整 1 秒來自 `QSplashScreen::event()` 首次 Show 路徑內的同步 `nanosleep`（PySide6 6.11.1，offscreen 與 xcb 一致，每次首顯都會發生，非一次性初始化；移除事件過濾器、關閉 translucent/stack 屬性、子類空 paintEvent 均不消除）。
- 修復：`FastSplashScreen(QSplashScreen)` 覆寫 `event()` 直接走 `QWidget.event`。本機實測 splash 出現耗時 1137ms→152ms，主視窗就緒 1200ms→229ms。
- 代價：失去該類特有的啟動時隱藏滑鼠指針與 `message()` 提示（本專案未使用）。當時以為顯示與 `finish()` 不變，實際 3.12.6 引入黑框回歸（見 §49），3.12.9 已修復。
- 設定建議（未改動）：`reveal` 剩餘 ~2000ms 為 `[splash] mode=1 + duration_ms=2000` 的刻意停留；欲更快可改 `duration_ms=800` 或 `mode=0`。
- 防回歸：`test_config.py` 首顯斷言現為「耗時 <500ms 且 grab() 中心像素等於填充色」雙條件（見 §49）。

## 47. 3.12.7 Linux 啟動器 Wayland 原生支援

- 動機：KDE/GNOME 等純 Wayland 會話下 X11 路徑依賴 XWayland，且 override-redirect 視窗在部分合成器上不可見；啟動器優先走原生 Wayland。
- 協定來源：vendor freedesktop wayland-protocols 1.44 的 `xdg-shell.xml` 至 `script/wayland/`（1415 行，上游版權頭原樣保留），建置時由 `wayland-scanner` 生成 client-header/private-code，不依賴系統 wayland-protocols 套件。
- 實作（`#ifdef HAVE_WAYLAND`）：registry 綁定 compositor(v3)/shm(v1)/xdg_wm_base(v1)/output(v2)；`memfd_create`+mmap 全螢幕 ARGB8888 緩衝，黑底、PNG 按 ARGB 小端記憶體序 **B,G,R,A** 轉換（曾因按 R,G,B,A 寫入導致 R/B 互換，插樁採樣 center=ffdea0c8 驗證修正）、圖大於輸出時 2 的冪整數縮小採樣置中；xdg ping→pong、toplevel close→退出；主迴圈 poll(wl fd+ready pipe)+waitpid+60s 逾時。
- 關鍵坑（均已修）：create/commit 後必須顯式 `wl_display_flush`，否則收不到首個 configure；compositor 必須 bind v3（set_buffer_scale 為 v3 請求）；首次 configure 前 attach 緩衝為協定錯誤，須先空 commit 觸發 configure，再 ack+set_fullscreen+set_buffer_scale+attach+commit；configure 等待迴圈後 `wl_display_get_error` 非 0 則回退 X11。
- 選擇順序：`WAYLAND_DISPLAY` 存在→Wayland（失敗回退 X11）→ X11 失敗→無顯示降級轉發；`RANDNAME_FORCE_X11=1` 強制 X11 對照。
- 建置整合：`script/build.sh` 偵測 `wayland-scanner`+`pkg-config wayland-client` 才帶 `-DHAVE_WAYLAND` 編譯，缺則僅 X11；CI Linux apt 新增 `libwayland-dev`。
- 驗證：插樁採樣 + 全量迴歸（就緒阻塞、快退透傳 rc、無顯示降級、X11 強制對照、build.sh 同款命令鏈）全數通過；`test_launcher_signal.py` 新增 xdg-shell.xml 斷言與 Wayland markers（131 項）。Wayland 螢幕實際顯示由使用者複測確認。

## 48. 3.12.8 放棄原生 Wayland 並消除雙重 splash

- 真機回饋：經啟動器 Wayland 路徑啟動時主題圖落在螢幕右下角、正中一塊空白/黑色。截屏診斷確認兩層原因：
  1. 啟動器的 `xdg_toplevel.configure` 處理器忽略合成器下來的尺寸/狀態，首個 configure 時 KWin 給的是級聯小窗尺寸，程式卻貼按 output 預建的全螢幕大緩衝 → 空白窗；
  2. Wayland 用戶端無法自設位置，啟動器窗與主程式行程內 splash 窗被級聯擺放 → 觀感錯亂（X11 時代兩者自置中重疊，故未暴露）。
- 決策：完全移除原生 Wayland 段（`launcher_linux.c` 三處 `#ifdef HAVE_WAYLAND` 與 `_GNU_SOURCE`、`script/wayland/xdg-shell.xml`、build.sh scanner 生成、CI `libwayland-dev`），統一走 X11 override-redirect；Wayland 桌面經 XWayland 同樣工作（KDE 下 `DISPLAY=:0` 自動可用）。`RANDNAME_FORCE_X11` 隨之刪除。
- 雙重 splash 根治：`main.py` 新增 `_launcher_present()`（偵測 `RANDNAME_READY_FD`/`RANDNAME_READY_EVENT`），啟動器環境下置 `splash_enabled=False`——主程式不再另開行程內 splash，也不再等 `duration_ms`，視窗就緒即顯示；原生啟動器的秒出 splash 由就緒訊號關閉。獨立啟動（無啟動器）行為完全不變。
- 修復回退路徑時序缺陷：無顯示降級與主迴圈尾端均改為「先 waitpid 再關管道讀端」，避免主程式就緒寫入收到 SIGPIPE 被殺導致結束碼無法透傳。
- 驗證：`gcc -O2 -Wall -Wextra` 零警告且無 wayland 相依；XWayland 實測視窗置中 (460,290)、中心像素 dea0c8；rc=7 透傳（含無顯示降級）；啟動器拉起時 `startup_timing` 無 splash 打點且 reveal≈window，獨立啟動仍含完整 splash 打點與 2000ms 停留；全量 132 項測試通過。

## 49. 3.12.9 修復 FastSplashScreen 黑框回歸

- 現象：經 `randname`/AppImage 直接啟動時 splash 呈黑框（3.12.6 起存在；啟動器為原生 C/X11 不受影響）。
- 根因：覆寫 `event()` 後，繼承的 `QSplashScreen.paintEvent` 不再被觸發（實測呼叫 0 次），視窗只畫背景色；pixmap 資料本身完好。當時僅驗證計時，且 XWayland 下 winId 抓屏對任何視窗恆黑（連 QLabel 對照也黑），掩蓋了問題。
- 修復：`FastSplashScreen` 同時覆寫 `paintEvent()`，`QPainter.drawPixmap(self.rect(), self.pixmap())` 手動繪製（pixmap 已含設定縮放與版本號）。實測 xcb 23ms、offscreen 5ms，grab 中心 = PNG 中心色 dea0c8。
- 防回歸：`test_fast_splash_show_no_one_second_block` 升級為計時+像素雙斷言（純色 pixmap 的 `grab()` 中心必須等於填充色）；反向驗證舊實作會失敗。
- 平台注意：offscreen 下黑框採樣值為 #efefef、xcb 下為背景主題色 #202326，斷言用「不等於填充色」不受平台底色影響。
- Windows 端同次審查（本機無法編譯，靜態複審）發現**嚴重缺陷**：`build_env_block` 把新增條目寫在環境塊結束符（空串）之後，子行程解析不到 `RANDNAME_READY_EVENT` → 就緒通知失效，splash 會滯留到主程式結束。改用 `SetEnvironmentVariableW` + `CreateProcessW(NULL 環境)` 繼承傳遞；另移除未用變量、加大路徑緩衝、去掉不需要的 ole32.lib。`test_launcher_signal.py` 增加 `SetEnvironmentVariableW` 正向與 `GetEnvironmentStringsW`/`CREATE_UNICODE_ENVIRONMENT` 負向守衛。

## 50. 3.13.0 發布說明

- 本版彙總 3.12.1–3.12.9 全部變更：Linux AppImage 打包、啟動分階段計時日誌、主視窗左下角模式切換按鈕欄、雙端獨立 splash 啟動器（實驗性，預設入口不變）、進程內 splash 首顯提速與黑框修復、啟動器雙重 splash 抑制與 X11/XWayland 回退、Windows 啟動器環境塊修復。
- 獨立啟動器方案：Linux 為 X11 override-redirect + libpng（Wayland 桌面經 XWayland），Windows 為 Win32+GDI+；原生 Wayland 嘗試因多視窗級聯/定位限制於 3.12.8 放棄。
- 已知邊界：啟動器顯示原始 PNG（無 Python 繪製版號）；Windows 啟動器需在 CI/真機驗證殺軟行為；`[splash].duration_ms` 刻意停留仍計入 reveal。

## 51. 3.13.1 Windows 建置腳本修復

- v3.13.0 的 Windows 產物缺少 `randname launcher.exe`：CI 日誌顯示 build.bat 在 Nuitka 成功後即結束，連尾部 `echo 構建完成` 都未執行。根因判定為批次檔純 LF 行尾疊加括號塊/標籤新寫法導致 cmd 提前終止（舊版純 LF 但尾部僅簡單單行語法，故歷史建置無恙）。
- 修復：`script/build.bat` 全文轉為 CRLF；啟動器段重寫為單行 `if`+`goto` 風格（`:launcher_no_msvc`/`:launcher_fail`/`:launcher_done`），不再使用括號塊。Windows 啟動器編譯結果需下一次 CI 日誌確認。

## 52. 3.13.2 Windows CI 啟動器編譯兜底

- 3.13.1（CRLF + 無括號塊）後 CI 仍重現同一現象：build.bat 日誌止於 Nuitka `Successfully created`，啟動器段無任何輸出且產物無 `randname launcher.exe`；步驟間無報錯、job 成功。行尾/括號塊假說被證偽，原因未定位（Windows 環境無法本機重現）。
- 兜底：workflow 在 `Build with script\build.bat` 後新增獨立 pwsh 步驟「Build splash launcher (experimental)」，自行定位 dist 目錄、偵測 `cl.exe`、直接 `cmd /c cl ...` 編譯，失敗僅警告並清理殘留，不阻斷發布。
- 診斷：build.bat 在 Nuitka 返回後加 `echo [build.bat] Nuitka returned errorlevel=%errorlevel%`，用於下次 CI 判斷批次檔是否繼續執行。
- build.bat 內的啟動器段保留：本機建置（使用者直接跑 bat）仍可產出啟動器；CI 兩處都編譯時後者冪等覆蓋。

## 53. 3.13.3 Windows 啟動器編譯根因修復

- 3.13.2 的 pwsh 獨立步驟首次取得 cl 真實輸出：`launcher_win.c` 以 C 模式編譯，`gdiplus.h`（含 `Image::FromFile`、`new/delete`、`using namespace Gdiplus`）報大量 C2223/C2061 語法錯誤 → 啟動器仍未產出。**根因：GDI+ 標頭是 C++ 介面，`.c` 副檔名使 cl 按 C 編譯**。
- 修復：檔案重命名 `script/launcher_win.c` → `launcher_win.cpp`（cl 依副檔名自動 C++）；workflow 步驟、build.bat、測試與 manifest 引用同步；編譯參數補 `/DUNICODE /D_UNICODE` 消除寬字元警告。
- 附帶結論：3.13.1/3.13.2 期間「bat 在 Nuitka 後斷流」的疑點仍在（診斷行 `[build.bat] Nuitka returned errorlevel=` 是否出現待下次日誌確認），但 CI 啟動器已不依賴 bat——以 pwsh 步驟為準，bat 段僅服務本機手動建置。

## 54. 3.13.4 啟動器圖示與原始碼遷入 lib

- 目錄整理：啟動器原始碼由 `script/` 遷入 `lib/`（`lib/launcher_linux.c`、`lib/launcher_win.cpp`、新增 `lib/launcher_win.rc`）；`script/` 只保留與程式功能無關的測試與編譯腳本，建置腳本/CI/測試/manifest 參照同步更新。
- Windows 圖示：`lib/launcher_win.rc` 將 `ui/randname1.ico` 嵌入為資源 ID 1（`IDI_LAUNCHER_ICON`），`rc.exe` 在 `cl` 之前編譯（build.bat 與 CI pwsh 步驟）；`launcher_win.cpp` 設定 `WNDCLASSW.hIcon/hIconSm` 並在建窗後 `WM_SETICON`，exe 檔案圖示與視窗/工作列圖示統一為 randname1。
- Linux 圖示：`launcher_linux.c` 的 PNG 載入改為 32 位 RGBA（無 alpha 時補不透明），以 `XChangeProperty` 設定 `_NET_WM_ICON`，來源 `ui/randname1.png`（套件已含），缺圖靜默跳過。
- GitHub Release 整理（非程式）：每個次版本線僅保留最新 Release（13 個），其餘 13 個刪除但保留 git tag；各次版本線被刪版本的 release note 合併入保留版本正文。

## 55. 3.13.5 Windows 啟動器視窗類修復

- v3.13.4 的 Windows CI 暴露編譯錯誤：`WNDCLASSW` 結構沒有 `hIconSm` 成員（該成員屬於 `WNDCLASSEXW`），`launcher_win.cpp` 首次真實 C++ 編譯失敗、啟動器仍走了 warn 分支。
- 修復：改用 `WNDCLASSEXW`（設 `cbSize`）+ `RegisterClassExW`，保留 `hIcon/hIconSm` 與 `WM_SETICON`；`test_launcher_signal.py` 增加 `WNDCLASSEXW`/`RegisterClassExW` 契約守衛。
- 3.13.4 的小版本發佈因 Windows 啟動器缺失將由 3.13.5 取代（發佈正文合併 3.13.4 + 3.13.5 說明）。

## 56. 3.13.6 退出按鈕、啟動器尺寸讀取與發佈命名調整

- 主視窗右下角新增「離開」按鈕：加入模式切換同一底欄佈局（stretch 之後），點擊觸發 `action_exit`（與選單列同源），文字/tooltip 隨語言切換；底欄模式切換與退出按鈕字號上限由 14 調到 15（大字一級），隨 `_apply_ui_config` 套用。
- Launcher 尺寸統一：`lib/launcher_linux.c` 與 `lib/launcher_win.cpp` 現在讀取同目錄 `config/config.toml` 的 `[splash]`（`size_mode`/`screen_ratio`/`aspect_ratio`/`width`/`height`；缺檔回退 `.config.default.toml`，解析失敗保留預設值），與 main.py `_configured_size` 同語義計算顯示尺寸並按原圖比例適配；任一邊上限 `LAUNCHER_MAX_EDGE` = 500px（並保留螢幕 9/10 限制）。Linux 端新增雙線性 `scale_rgba()` 縮放後貼圖，Windows 由 GDI+ `DrawImage` 縮放。實測讀檔+解析耗時約 0.06ms，可忽略。
- Windows 啟動器檔名改為 `randname launcher.exe`（空格，去連字號），同步 build.bat、CI pwsh、測試、manifest 與文件；Linux 仍為 `randname-launcher`。
- Release 產物命名：Windows 為 `randname-x.x.x.win.x64.7z`；Linux 為 `randname-x.x.x.linux.x64.tar.zst`（改用 `tar --zstd`）與 `randname-x.x.x.linux.x64.AppImage`；同步 workflow、build.sh AppImage 輸出名、README 與 manifest。
- 版本更新為 3.13.6。
