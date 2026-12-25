# randname Business Logic (English)

Copyright (C) 2026 HQZ-OhNone <ohnone_hqz@outlook.com>

This program is free software: you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later
version. This program is distributed in the hope that it will be useful, but
WITHOUT ANY WARRANTY; see the GNU General Public License for more details.

This document records the actual behaviour, hidden mechanisms, and edge cases
of randname 3.12.1. Simplified Chinese: `logic_zh_CN.md`. Traditional Chinese:
`logic_zh_TW.md`.

## 1. Terms and modes

| Internal ID | English UI | Simplified Chinese | Traditional Chinese | Page |
| --- | --- | --- | --- | --- |
| `Multi` | Multi | 多抽 | 多抽 | Multi page |
| `Single` | Single | 单抽 | 單抽 | Multi page (quantity 1) |
| `Lift` | Lift | 减量抽 | 減量抽 | Lift page |
| `ScrollMulti` | ScrollMulti | 滚动多抽 | 滾動多抽 | ScrollMulti page |
| `ScrollSingle` | ScrollSingle | 滚动单抽 | 滾動單抽 | ScrollMulti page (quantity 1) |
| `ScrollLift` | ScrollLift | 滚动减量抽 | 滾動減量抽 | ScrollLift page |

- Single and ScrollSingle are menu shortcuts only. They do not create a
  separate page or controller.
- Result/log/memory `mode` fields still use `Multi`, `Lift`, `ScrollMulti`, and
  `ScrollLift`.
- User-visible text never exposes raw internal identifiers such as `ScrollMulti`.

## 2. Files

| Path | Responsibility |
| --- | --- |
| `main.py` | Startup, main window, menus, status bar, bottom mode bar, page switching, memory restore |
| `lib/version.py` | `APP_VERSION = "3.12.1"` |
| `lib/Multi.py` | Multi draw algorithm |
| `lib/Lift.py` | Lift draw algorithm |
| `lib/ScrollMulti.py` | ScrollMulti controller |
| `lib/ScrollLift.py` | ScrollLift controller (extends ScrollMultiController) |
| `lib/OutputView.py` | Auto-fit output; fixed-slot `SlotOutputView` for rolling modes |
| `lib/TextViewer.py` | Read-only live viewer for help, license, and logs |
| `lib/UpdateDialog.py` | Update dialog, GitHub Releases request, version comparison |
| `lib/StateManager.py` | Configuration, memory results, logging |
| `lib/importnames.py` | Roster loading |
| `lib/ThemeManager.py` | Theme loading and QSS |
| `lib/BackgroundWidget.py` | Theme background image, fitting, gradient blur, shadows |
| `lib/WindowTheme.py` | Windows title-bar colours |
| `lib/LanguageManager.py` | Language packs and fallbacks |
| `ui/*.ui` | Qt Designer sources |
| `lib/ui_*.py` | `pyside6-uic` output; regenerated before builds |
| `config/*.toml` | Configuration, roster, theme, language |
| `doc/memory.json` | Recent results per mode (export/import only) |
| `doc/log.log` | Persistent log |

## 3. Startup

1. Print the GPL banner.
2. `_bootstrap_config()` reads `config/config.toml` first (TOML only, for the
   splash size), then `.config.default.toml`, then the built-in configuration.
3. Create `QApplication`.
4. `_splash_settings()` parses `[splash].enabled`/`mode`/`duration_ms` and clamps
   invalid values.
5. Load, scale, and show the splash immediately, keeping the image aspect ratio
   according to `size_mode`/`screen_ratio`/`aspect_ratio`. `processEvents()` runs
   right after it is shown; all other scanning and loading happens afterwards.
6. `_draw_splash_version()` draws `v3.12.1` in the bottom-right corner. The
   font size always scales with the image width to one third of that width;
   the text is always pure white and has no size or colour configuration.
7. Only after the splash is visible does the app import `lib.SingleInstance` and
   check for an existing instance; a duplicate wakes the existing window, closes
   the splash, and exits.
8. Load the icon, then `_startup_file_check()` collects recoverable-file
   warnings. `required` is currently always empty, so the fatal startup-check
   branch is unreachable.
9. Import `lib` modules.
10. Asset, help, license, log, and memory paths are fixed in code; there is no
    configurable path section.
11. Memory preferences are not read; every startup reads the configuration and
    dedicated theme/language files.
12. Log level: `[logging].level` > `INFO`; it controls file writes only.
13. Theme: `theme.toml` `default` > `config.toml` `app.theme` (legacy) >
    first theme.
14. Language: `language.toml` `preferred` > `config.toml` `app.language`
    (legacy) > system language > `en_US`.
15. Roster: `config.toml` `app.roster` > first roster.
16. Mode: `config.toml` `app.default_mode` > `Multi`; quantities start at 1.
17. Create `MainWindow` and apply the theme; whether the window is shown
    immediately depends on `[splash].mode`.
18. With `[splash].mode = 1`, only the splash is shown until the remaining time
    elapses, then the main window appears and the splash closes. Other modes
    show the window and close the splash as soon as the window is ready.
19. Startup phase timing: `main()` records timestamps at the
    entry/app milestones plus pixmap_load, pixmap_scale, version_draw,
    splash_show, splash, precheck, libs, data, window and reveal; once the
    window is shown, `_startup_summary()` converts them into milliseconds
    relative to `_START_ANCHOR` (module import start) and writes one
    `action=startup_timing` line to `doc/log.log`. Always enabled; early exits
    (duplicate instance, missing required files) are not logged.

## 4. Configuration precedence

Theme:

```
theme.toml default (valid)
  > config.toml [app].theme (legacy)
  > first theme
```

Language:

```
language.toml preferred (valid)
  > config.toml [app].language (legacy)
  > system language
  > en_US
```

Other values:

- Roster: `[app].roster` > first roster.
- Mode: `[app].default_mode` > `Multi`.
- Log level: `[logging].level` > `INFO`.
- Quantities: always start from 1.
- Window: `[window]` computes the initial size on every startup; no remembered
  size is read.

Startup never restores the theme, roster, log level, mode, language, quantity,
or window size from the memory file.

## 5. Window and status bar

### Initial size

`_configured_size(section, screen_width, screen_height)`:

1. If `size_mode = "fixed"` and `width`/`height` are positive, use them.
2. Otherwise read `screen_ratio` (default 0.75, clamped to 0.05–1.0) and
   `aspect_ratio` (default 1.5).
3. `width = screen_width * screen_ratio`.
4. `height = width / aspect_ratio`.
5. If `height > screen_height * screen_ratio`, set
   `height = screen_height * screen_ratio` and `width = height * aspect_ratio`.
6. Return integer sizes, at least 1.

With `size_mode = "maximum"`, `_window_is_maximized()` skips this calculation,
applies only a minimum size, and `reveal_window()` calls `showMaximized()`. A
reload also maximises a visible window.

The splash uses the same algorithm with `screen_ratio = 0.25` and
`aspect_ratio = 2.0` by default.

`[splash].mode` controls when the splash closes:

- `mode = 0`: show the main window and close the splash as soon as the window
  is ready.
- `mode = 1`: keep only the splash visible, then call `window.show()` and
  `splash.finish(window)` after `duration_ms - splash_timer.elapsed()`.
- Delaying the main window avoids Wayland: `QSplashScreen` cannot stay on top
  there, so an early main window would completely cover the splash.
- `_splash_wait_ms(mode, duration_ms, elapsed_ms)` computes the remaining
  milliseconds and returns 0 for every other mode.

### Resizing and persistence

- `resizable = true` allows edge dragging; minimum size is 640×480.
- `resizable = false` uses `setFixedSize()`.
- Content changes never resize the window.
- The resized size is not saved; the next startup uses the configured initial
  size again.
- Refresh application data keeps the current window size.

### Status bar

- The left side shows temporary `showMessage()` text.
- The right side permanently shows mode, roster, quantity, theme, language,
  log level, and version, separated by `|`.
- `[statusbar].show_*` controls each item.
- `_update_status_info()` runs after mode, roster, quantity, theme, language,
  log-level, or configuration changes.
- The version comes from `lib/version.py`.

### Bottom mode navigation bar

- Below the stacked pages in the central area (row 1 of `gridLayout`, above the
  status bar) a bare `QHBoxLayout` holds three left-aligned buttons:
  `←`, current mode, `→`. No container QWidget is used, so theme QSS cannot
  paint an opaque panel over background images.
- All three are `QPushButton`s, so the global theme button QSS styles them
  exactly like the page buttons; the font follows `[ui].font_family` at
  min(`[ui].button_font_size`, 14) points.
- The arrows cycle through `MODE_NAV_ORDER`
  (Multi→Lift→ScrollMulti→ScrollLift) with wrap-around and reuse
  `_switch_mode()`, so behavior matches menu switching (target-mode state
  reset and `mode_switch` logging included).
- The mode button shows the current mode name (reusing the `mode.*` keys,
  refreshed by `_update_status_info()`); clicking it calls `menu_mode.exec()`
  below the button, sharing the same QMenu instance as the menu bar, with the
  same effect.
- Tooltips use the `mode_nav.prev` / `mode_nav.current` / `mode_nav.next`
  keys, kept in sync across all three languages.

## 6. Output auto-fit

### 6.1 Non-rolling modes (OutputView)

`lib/OutputView.py` wraps a `QLabel`:

1. `setSizePolicy(Expanding, Ignored)` and `setMinimumSize(0, 0)` keep the
   `.ui` horizontal stretch of 160, let the layout control the height, and stop
   the label size hint from enlarging the window.
2. Base font: `[ui].display_font_size`; minimum:
   `display_min_font_size`; step: `display_font_step`; line spacing:
   `display_line_spacing`; padding: `display_padding`.
3. Names are packed greedily into lines by rendered width, separated by two
   spaces, never split in the middle of a name.
4. Lay out at the base font first. If it does not fit, expand the output box by
   the content height instead of consuming all available space; shrink the
   font only if the expanded box still does not fit.
5. If even the minimum font cannot fit one extreme name, Qt may wrap inside
   the name so that content remains visible.
6. `set_message()` is used for "Ready", "No result", etc. and always uses the
   base font.
7. `resizeEvent` re-runs layout; the collapsed baseline is sampled only while
   collapsed so transitional sizes are not recorded.

### 6.2 Rolling modes (SlotOutputView)

`SlotOutputView` reuses the original output `QLabel` as a background container
and places child `QLabel`s with `_SlotGrid`:

1. `begin_round(pool, quantity)` creates `quantity` fixed slots.
2. The first `set_names()` computes and locks the layout. The target row count
   is estimated as `round(sqrt(N * H / W))`; every column count is compared,
   preferring the largest font and, on a tie, a grid that truly fits before the
   layout closest to the target row count. Six names in a wide box usually
   become 2 rows × 3 columns.
3. Cells are equal-sized and centre their text horizontally and vertically;
   an incomplete last row is centred as a row.
4. After locking, every tick only changes text. Slot geometry is stable, so
   names already fixed do not move.
5. If the base font cannot fit within the collapsed height, the output box
   expands stepwise by the required content height; only if it still does not
   fit does the font shrink and the layout re-lock.
6. `clear_round()`, the next `start()`, reset, or result import clears the
   lock. A quantity change does not disturb the current result; the next
   `begin_round()` rebuilds it.
7. Imported results create slots from the result count and lock one layout.
8. ScrollMulti and ScrollLift share this view.

## 7. Multi

`Multi.Multi(alllist, quantity)`:

1. If `quantity > len(alllist)`, return `outdict = {}`.
2. Otherwise sample without replacement from the full roster.
3. Re-index `outdict` as `"0"`, `"1"`, ... with
   `{"code": key, "name": name}`.
4. Time format: `%Y-%m-%d-%H:%M:%S`.
5. Every draw starts from the full roster.

Result:

```json
{
  "mode": "Multi",
  "quantity": {"total": 9, "selected": 3},
  "time": "2026-10-18-12:00:00",
  "outdict": {
    "0": {"code": "1", "name": "Alex"}
  }
}
```

## 8. Lift

`Lift.Lift(alllist, Liftdict, quantity)`:

1. `Liftdict` is the current remaining pool. `MainWindow` passes the full
   roster on the first draw.
2. If `Liftdict` is empty or `quantity > len(Liftdict)`, return
   `outdict = {}` and the original `Liftdict`.
3. Otherwise sample without replacement; each `outdict` entry is a single-key
   object `{key: name}` (different from Multi).
4. `Liftdict` becomes the unselected remaining people.
5. Quantity fields:
   - `total`: full roster size;
   - `wasted`: `total - len(Liftdict before draw)`;
   - `selected`: number drawn this round;
   - `Lift`: `len(Liftdict before draw) - selected`, i.e. people remaining
     after this round (the name is easy to misread).
6. `alllist` references the full roster and is written to memory.
7. Reset clears `lift_current_dict`; the quantity stays unchanged.
8. Changing rosters or refreshing changed roster data clears the state.

## 9. ScrollMulti

`ScrollMultiController`:

- Copies the roster; `quantity` defaults to 1; timer interval is
  `max(1, 1000 // rate)`.
- `start()`:
  1. Warn and return when the roster is empty.
  2. `total = min(quantity, len(names))`; warn when the requested count is
     larger.
  3. `pool = dict(names)` for this round.
  4. Create `total` reels, each with its own random order and index.
  5. Call `view.begin_round(pool.values(), total)` to create fixed slots; the
     first tick locks this round's layout and font size.
  6. Tick immediately, then start the timer.
- `_tick()` advances each active reel, reshuffles exhausted orders, and
  guards against stale keys that were already fixed by an earlier stop.
- `stop_next()`:
  1. Pick the first active reel.
  2. Mark it inactive.
  3. If its current key was already taken, draw a fresh key from the remaining
     pool.
  4. Remove the key from the pool.
  5. Rebuild all active reel orders so fixed names cannot appear again.
  6. Refresh the view.
  7. Finish when no active reel remains.
- Button text: `Stop (remaining/total)` while running, `Draw` when idle.
- `_finish()` stops the timer, builds the result, restores the button, and calls
  `on_result(result, meta)`.
- Result: `mode = "ScrollMulti"`, hyphenated time,
  `quantity.total = len(names)`, `quantity.selected = total`, and `outdict`
  keyed by stop order. Codes are unique within the round.
- `show_result()` restores a remembered result without rolling.
- `update_names()` resets on roster changes; `update_rate()` only changes the
  timer interval; `set_quantity()` clears the layout lock while idle so the
  next round re-lays out.

## 10. ScrollLift

`ScrollLiftController` extends `ScrollMultiController` and adds a persistent
remaining pool:

- `lift_pool` starts as the full roster.
- `start()`:
  1. Warn and return when `lift_pool` is empty; the status bar shows
     "No names remain; reset to restore the roster".
  2. `available = len(lift_pool)`; `total = min(quantity, available)`.
  3. Store `round_available = available`.
  4. `pool = dict(lift_pool)`.
  5. Create reels, lock the font, and start the timer.
- Stop logic is inherited; fixed names are removed from `pool`.
- `_finish()` sets `lift_pool = dict(pool)` before the parent finish logic.
- Result:
  - `mode = "ScrollLift"`;
  - `quantity.total = len(names)`;
  - `quantity.wasted = total - round_available`;
  - `quantity.selected = total`;
  - `quantity.Lift = round_available - total`;
  - `outdict`: names drawn this round;
  - `alllist`: full roster;
  - `Liftdict`: remaining names after this round.
- `reset()` restores `lift_pool = dict(names)`, clears the output, and keeps
  the quantity.
- `show_result()` restores `Liftdict`; old memories without `Liftdict` are
  reconstructed by subtracting `outdict` codes from the full roster.
- Importing memory restores the result and remaining pool but does not switch
  the current theme/language.

## 11. Single and ScrollSingle aliases

- Mode > Single calls `_show_single_page()`: set Multi quantity to 1, update
  the label, and switch to the Multi page.
- Mode > ScrollSingle calls `_show_scroll_single_page()`: set ScrollMulti
  quantity to 1, update the controller, and switch to the ScrollMulti page.
- `default_mode` compatibility: `Single` → Multi quantity 1;
  `ScrollSingle` → ScrollMulti quantity 1; any invalid value → Multi.
- No `Single.py`, `ScrollSingle.py`, `WidgetScrollSingle.ui`, or separate page
  exists.

## 12. Memory file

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

- The memory file stores only each mode's most recent result. It no longer
  stores theme, roster, mode, language, log level, quantities, or window size.
- Runtime result entries are usually `{"result": ..., "meta": ...}`; Multi and
  Lift use `{"result": ..., "time": ...}`.
- JSON is written as UTF-8 with `ensure_ascii=False, indent=2`.
- `save_memory()` writes a `.tmp` file and replaces the target atomically.
- `_normalize_memory()` keeps only `last_results` and drops legacy
  `preferences` and `loaded_config`.
- Legacy `ScrollSingle` entries are ignored.
- Draw results are saved after each completed draw/round.
- Theme, roster, language, log-level, mode, quantity, and window-size changes
  are never written to the memory file.
- Import/export never writes to `config/` or changes the current interface
  state.
- Importing an old memory file restores only `last_results`; its `preferences`
  and `loaded_config` are ignored.
- A corrupt memory file falls back to the result-only default structure and
  does not block startup.

## 13. Logging

- `StateManager.configure_logging()` sets the root logger to DEBUG and installs
  `_SessionLogHandler`.
- The handler always stores Python log records in `SESSION_LOG_RECORDS`, then
  writes only records at or above the selected level to `doc/log.log`.
- `StateManager.log()` writes concise single-line records:

```
time=2026-10-18 12:00:00 level=INFO action=Multi result=(...)
```

- Field order: `time` → `level` → `action` → `result` → `error`.
- `StateManager.log()` also appends to `SESSION_LOG_RECORDS` before the file
  level check, so the program log window always shows the full current session.
- The log viewer renders the session buffer as HTML and colours the
  `level=...` or `[INFO]` tag at the start of each line.
- `_log_value()` replaces newlines/tabs with spaces and `{}[]` with `()`, so
  every record stays on one line.
- Records below the current level are dropped.
- About > Program log reads the log file, not only the in-memory session list.
- The viewer polls file modification time/size every `[viewer].refresh_ms`.

## 14. Internal text viewer

`lib/TextViewer.py`:

- Help/license: `QTextBrowser` + `setMarkdown()`.
- Log: `QTextBrowser` + `setHtml()` with level highlighting.
- Read-only; undo/redo disabled.
- Non-modal, so the main program can keep running.
- `QFileSystemWatcher` watches the file and parent directory; a `QTimer`
  provides a fallback.
- Help and licence documents start at the top on every open. The log keeps
  following new content at the bottom; if the user scrolled up, it does not jump.
- Size: based on the parent screen's `availableGeometry()`; at most
  `max_screen_ratio` of the available area minus 24 px margins, capped at
  900×680, and shrunk on small screens.
- Touch: `lib/Scrolling.py` selects a touch or left-mouse gesture, sets a 24 px step and 22 px scrollbars, and the close button is 40 px high.
- Reopening the same path activates the existing window.
- Help/license files refresh live when edited.

## 15. Themes and languages

### Themes

- `config/theme.toml` contains `default` and `[themes.<key>]`.
- Each theme has `color_format`, localized `name`, and `colors`.
- Supported formats: `HexA`, `Hex`, `RGBA`, `RGB`.
- `_stylesheet()` covers page/widget backgrounds, output labels by object name
  (`label_MultiOutput`, `label_LiftOutput`, `label_ScrollMultiOutput`,
  `label_ScrollLiftOutput`), buttons, menu selection, and the status bar.
- ID selectors override the inline `QLabel` element styles from `.ui` files.
- Theme names fall back through current language, its Chinese sibling, system language, English,
  and the key.

### Languages

- `language.toml` `preferred` is the first-startup language; legacy
  `app.language` is only a fallback.
- `LanguageManager.ENGLISH` is the built-in fallback.
- Missing translation keys first use the other Chinese variant, then English, then the key itself.
- A missing zh_CN or zh_TW pack is synthesized from the other one.
- Placeholders such as `{count}` and `{name}` must be preserved.
- Switching language refreshes menus, buttons, placeholders, and the status bar
  immediately; current results are kept.

## 16. UI and menus

- Main window: `ui/Main.ui` → `lib/ui_main.py`.
- Pages: Multi, Lift, ScrollMulti, ScrollLift.
- Every quantity page has a vertical `QSlider` to the right of the quantity
  column. `_prepare_quantity_slider()` installs the touch filter, and
  `_set_quantity()` synchronises value, label, slider, and rolling controller.
- `_prepare_quantity_layout()` fixes the height of the increase/value/decrease
  group and adds elastic space above and below. When the output box expands,
  this group stays compact and centred instead of stretching; the vertical
  slider still follows the output height.
- Text viewer: `ui/TextViewer.ui`; update dialog: `ui/Update.ui`.
- Mode menu order: Single, Multi, Lift, separator, ScrollSingle,
  ScrollMulti, ScrollLift.
- About menu: Help, Program log, Check for updates, Log level, separator,
  License, Source repository, Feedback.
- Repository and feedback URLs are hard-coded in `main.py`
  (`REPOSITORY_URL`, `FEEDBACK_URL`); they are not configuration options.
- Mode actions are not in a `QActionGroup`; `current_mode` and the visible page
  are authoritative.

## 17. Build and release

1. Compile every `ui/*.ui` with `pyside6-uic`, lowercasing the name into
   `lib/ui_<name>.py`. New `.ui` files need no build-script change.
2. Nuitka includes `ui/randname1.png`, `ui/randname-start.png`,
   `.config.default.toml`, `.name.default.toml`, `config/`, and `doc/`.
3. Removed files: `WidgetScrollSingle.ui`, `ui_widgetscrollsingle.py`,
   `ScrollSingle.py`, `randname-start_v3.6.png`, `randname-start_v3.7.png`.
4. Version lives in `lib/version.py`; use `3.10.1[upgrade]_...` in the commit
   message to trigger the release workflow. Update checks use QtNetwork, so
   `PySide6.QtNetwork` is no longer excluded.
5. GitHub Actions calls `script/build.sh` (Linux) and `script/build.bat`
   (Windows) directly instead of duplicating the commands. `build.bat` skips
   `pause` when `CI` is set but still pauses for manual runs.

## 18. Hidden mechanisms and edge cases

### Output and window

- The `Ignored` size policy is essential; do not revert it to `Expanding`.
- `setMinimumSize(0, 0)` plus manual line packing prevents layout minimums
  from enlarging the window.
- Rolling modes lock the font size at round start to avoid jitter.
- Resizing the window re-runs layout; content never resizes the window.
- Extremely long names may still wrap inside a name at the minimum font.

### Rolling

- `ScrollMulti.pool` is per-round and rebuilt from the full roster on start.
- Fast clicks between ticks are handled by checking whether the displayed key
  is still available.
- Active reel orders are rebuilt after every stop so fixed names cannot repeat.
- `quantity.total` is the full roster size; `quantity.selected` is the actual
  count for the round.
- `ScrollLift.lift_pool` persists across rounds; `quantity.wasted` is the
  number eliminated before this round.
- An empty `ScrollLift` pool does not reset automatically; the user must press
  Reset.
- Importing a `ScrollLift` memory restores `Liftdict` so drawing can continue.

### Lift

- Quantity upper bound is the full roster size, not the remaining size. If too
  many remain unavailable, the draw returns an empty `outdict` and the UI shows
  "No result"; reduce the quantity or reset.
- `quantity.Lift` means "remaining after this round", not "already lifted".
- Importing memory does not restore `lift_current_dict`.

### Memory

- The memory file stores only `last_results`; legacy `preferences` and
  `loaded_config` are dropped on load.
- Import never writes `config/`, never changes the roster, and does not change
  the current interface state.
- Corrupt memory falls back to a result-only default without blocking startup.
- `save_memory()` uses atomic replacement; do not write `memory.json` directly.
- Legacy `ScrollSingle` entries are ignored.

### Logs and viewer

- The log path is shared between the writer and viewer.
- The viewer closes with the main window.
- If the file is deleted, the viewer shows "No log entries" and keeps watching
  the parent directory.
- Touch behaviour depends on platform; verify on real hardware.

### Security

- Network access is limited to the user-triggered update check and repository/feedback links.
- No secrets, tokens, telemetry, or uploads.
- `config/` is read-only; only the configured memory and log files are written.
- `doc/memory.json` and `doc/log.log` are git-ignored.

## 19. Tests

- `script/test_output_fit.py`: non-rolling wrapping/shrinking; fixed rolling
  slots, stable geometry, long-name re-layout, and layout reset.
- `script/test_memory.py`: result-only storage, legacy preference removal, and
  import/export.
- `script/test_scroll_lift.py`: remaining pool, one-by-one stops, reset, and
  quantity clamping.
- `script/test_config.py`: configuration compatibility, invalid-value fallback,
  splash wait, version font sizing, maximum mode, and quantity clamping.
- `script/test_update.py`: version parsing and newer-version comparison.

Run: `QT_QPA_PLATFORM=offscreen python -m unittest discover -s script -p 'test_*.py'`.

## 20. Version

Current version: **3.13.6**.

Main changes in the 3.8.x series:

- Fixed rolling-multi window flicker.
- Fixed memory-import window widening and raw dictionary output.
- Shared auto-fit output across all modes.
- Resizable window with a configured startup size.
- Expanded status bar.
- Single / ScrollSingle aliases.
- New ScrollLift mode.
- Live read-only text viewer.
- New splash image with dynamic version.
- Documented, simplified configuration.
- Multilingual business-logic documentation.
- Splash version scaled to one third of the image width and rendered pure white.

## 21. 3.8.1 additions

- `OutputView` now uses an `Expanding` size policy and preserves the 160
  horizontal stretch from the `.ui` file. The previous `Ignored` policy let the
  grid give most width to the left/right spacers, leaving the output box only a
  few dozen pixels wide.
- `OutputView` keeps `wordWrap = True`. Manual line packing is still performed by
  `pack_names()`; `wordWrap` only keeps `QLabel.minimumSizeHint()` small so long
  names cannot enlarge the window.
- The status bar is now a full-width `QWidget` container with a `QHBoxLayout`
  that left-aligns the temporary message and all information labels. It no
  longer uses `QStatusBar.showMessage()`, which would hide normal widgets.
- Temporary messages go through `_show_status_message()` into
  `status_message_label`; configuration refresh saves/restores that label text.
- About > Feedback is now a submenu:
  - `GitHub Issues`: opens `https://github.com/HQZ-OhNone/randname/issues`;
  - `Email`: opens the system mail client for `ohnone_hqz@outlook.com`;
  - if no mail client can be opened, an information dialog shows the address.
- `EMAIL_ADDRESS` is hard-coded in `main.py`, like the repository/feedback URLs.
- Version is now `3.8.1`.

## 22. 3.8.2 additions

- With `mode = 1`, the splash no longer shows the main window early;
  `reveal_window()` waits for the remaining time, then calls `window.show()`
  and closes the splash. This fixes the splash being completely covered by the
  main window and appearing to "flash by" on Wayland.
- Added `_splash_wait_ms()` to compute the remaining splash time; `mode = 0`
  and other modes return 0 and keep the close-as-soon-as-ready behaviour.
- Startup language comes from `language.toml` `preferred`, mode from
  `[app].default_mode`, and quantities start at 1.
- Version is now `3.8.2`.

## 23. 3.8.3 additions

- `_draw_splash_version()` now scales automatically from the image width: a
  100px probe font measures the width of `v3.8.3`, then the actual pixel size
  is derived from the target width (one third of the image width).
  `_splash_version_pixel_size()` performs the conversion and falls back to 1px
  for invalid input.
- The font size now follows the splash scale exactly, with no fixed size and no
  minimum-size jump.
- The version text is always pure white `#FFFFFF`; the translucent black shadow
  remains for contrast.
- Removed `[splash].version_font_size` and `[splash].version_color`; those keys
  are ignored in older configuration files.
- Margins and shadow offset scale with the image to keep placement consistent
  at different resolutions.
- Version is now `3.8.3`.

## 24. 3.8.4 additions

- Removed memory-based configuration: startup no longer reads remembered
  theme, roster, log level, mode, language, quantity, or window size.
- Theme comes from `theme.toml` `default`; language from `language.toml`
  `preferred`; roster, mode, log level, and window size from `config.toml`;
  quantities start at 1.
- Removed `[app].remember_preferences` and `[window].remember_size`, including
  debounced window-size saving, close-time saving, and startup restore.
- The memory file now stores only `last_results`; legacy `preferences` and
  `loaded_config` are ignored on load/import and omitted from exports.
- Added `SlotOutputView`, `_SlotGrid`, and `choose_slot_layout()` to
  `lib/OutputView.py`.
- ScrollMulti and ScrollLift now use fixed slots. The first draw decides the
  positions; ticks only change text; an overlong name re-lays out and locks the
  new layout.
- The next draw, a quantity change, reset, or result import clears the layout
  lock.
- Added tests for fixed-slot layout, stable positions, long-name re-layout, and
  result-only memory import/export.
- Version is now `3.8.4`.

## 25. 3.9.1 additions

- Raised the output-label `.ui` font size from 30 to 33 and regenerated all
  four `lib/ui_*.py` files.
- Synchronized `[ui].display_font_size` to 33 and changed `BUILTIN_CONFIG`
  and the `OutputView` fallback to 33 so the runtime actually uses it.
- Added `tests/` to `.gitignore` and untracked it in the new commit while
  keeping local test files; history is unchanged.
- Version is now `3.9.1`.

## 26. 3.9.3 additions

- Update button is enabled only when a newer release exists; a Manual check
  button opens the Releases page without closing the dialog.
- `[update].timeout_ms` (default 15000) controls the GitHub request timeout;
  screen lookup and `QByteArray` handling are type-safe.
- Name spacing is compact; rolling grids are capped by content and centred on
  large screens.
- Removed `[assets]` and `[paths]`; all asset/document paths are constants.
- Log level filters file output only; the program log viewer shows the whole
  current session with coloured level tags.
- Canonical mode names and identifiers: Multi, ScrollMulti, ScrollSingle,
  Single, Lift, ScrollLift.
- Version bumped to 3.9.3.

## 27. 3.9.2 additions

- Added `[window].size_mode = "maximum"`; `_window_is_maximized()` skips size calculation and `reveal_window()` uses `showMaximized()`.
- Added a vertical quantity slider beside the quantity column on all four pages. `_QuantitySliderTouchFilter` maps touch positions to values, and `_set_quantity()` synchronises value, label, slider range, and rolling controller.
- `_refresh_quantity_ranges()` clamps and synchronises all four quantities after roster changes or configuration reloads.
- Added `lib/UpdateDialog.py` using an asynchronous `QNetworkAccessManager` request to GitHub Releases. `parse_version()` and `is_newer_version()` compare tags; closing aborts a pending request.
- Added `ui/Update.ui` and `ui/TextViewer.ui`; the viewer now loads its `.ui`. Build scripts and CI compile every `ui/*.ui`.
- QtNetwork is no longer excluded from any build configuration.
- Added trilingual update texts; help, README, and history are updated to 3.9.2.
- Added maximum-mode, quantity-clamping, and version-comparison tests.

## 28. 3.9.4 additions

- `UpdateDialog` now parses GitHub responses with `QJsonDocument.fromJson()`/`toVariant()`, removing the `memoryview.decode` type warning caused by `QByteArray.data()`.
- Removed `json`, `re`, `QFont`, and the unused `Qt`; `parse_version()` uses a manual digit scanner and the font uses a copy of the existing `QFont`.
- Cached the GitHub API and Releases `QUrl` objects; update-button gating, manual check, and timeout behaviour are unchanged.
- A project-wide AST scan found no other unused imports.
- Version bumped to 3.9.4.

## 29. 3.10.0 release notes

- Merged the accumulated 3.9.2–3.9.4 changes into `main` and triggered the GitHub Actions release with `3.10.0[upgrade]`.
- This release includes quantity sliders, maximum startup, the update checker, compact name layout, fixed asset/document paths, full-session highlighted logs, and canonical mode names.
- Version bumped to 3.10.0.

## 30. 3.10.1 CI maintenance

- The previous 3.10.0 build annotations contained only Node.js 20 deprecation warnings and the `ubuntu-latest` migration notice.
- All official actions were upgraded to node24 releases: checkout v7.0.1, setup-python v7.1.0, cache v6.1.0, upload-artifact v7.0.2, download-artifact v8.0.2, and action-gh-release v3.0.3.
- Ubuntu jobs are pinned to `ubuntu-24.04` to avoid the Ubuntu 26.04 migration from October to November 2026.
- The commit message is passed to shell steps through the `COMMIT_MSG` environment variable, avoiding expression interpolation and script-injection risk.
- `actionlint v1.7.12` reports no issues. Version bumped to 3.10.1 with no `[upgrade]` tag, so no release is triggered.

## 31. 3.10.2 structural changes

- Build scripts moved to `script/build.sh` and `script/build.bat`; both return to the repository root automatically.
- The six unit-test files moved to `script/` and run with `.venv/bin/python -m unittest discover -s script -p 'test_*.py'`; the unreferenced `tests/config_49/` was removed.
- Added `doc/project-manifest.json` as the machine-readable index; consult it first, then read only the needed files.
- Added `script/last-history-reader.sh`, which writes history summaries to `/tmp`; `doc/releasenote.md` is read only by CI and release tooling.
- GitHub Release bodies are extracted from the matching version section in `doc/releasenote.md`, with a fallback body when absent.
- Version bumped to 3.10.2.

## 32. 3.10.3 additions

- Themes may define `[themes.<key>.background]`. `BackgroundWidget` paints the central content area and supports `cover`, `contain`, `center`, and `tile`; `blur_direction` accepts `uniform`, `horizontal`, `vertical`, `diagonal`, `center-out`, and `out-center`. A missing `blur_radius` defaults to 24, giving a uniformly blurred image. Relative `image` paths resolve under `ui/`.
- The default `randname-dark` theme has no background table, so its appearance is unchanged. The new `randname-bg-light` example theme uses `ui/randname-start.png`.
- The image covers only the central content area. The menu bar and status bar keep their theme background and receive a gradient shadow drawn by the background layer.
- In fixed-size mode, if the configured width or height exceeds the available screen, `_fixed_size_exceeds_screen()` temporarily maximises the window without rewriting the configuration; restoring uses an on-screen size.
- **File > Initialize** calls `StateManager.reset_memory()`, returns all four modes to quantity 1, clears results and rolling pools, and clears Qt pixmap caches. Logs are preserved, and the initialization itself is written as an `initialize` log entry.
- Fixed the Multi and Lift quantity sliders: `_prepare_quantity_slider()` passed lowercase `"multi"`/`"lift"` while `_set_quantity()` expects the canonical mode constants, so dragging had no effect.
- `WindowTheme.apply_titlebar()` sets the Windows title bar through DWM: Windows 11 uses caption/text/border colors and Windows 10 falls back to immersive dark mode; non-Windows platforms are a no-op.
- `randname-start.png` is already the splash asset and is reused directly; no extra background image is generated. Test count is 54.
- Version bumped to 3.10.3.

## 33. 3.11.0 background asset cleanup

- Removed `ui/background-example.png` and `script/make_background_example.py`; `randname-bg-light` now uses the existing `ui/randname-start.png`.
- `randname-start.png` was already packaged by the build scripts and CI, so the duplicate data-file entries are no longer needed.
- The release workflow still extracts the matching section from `doc/releasenote.md` and keeps the `Built from commit: ...` footer.
- Version bumped to 3.11.0.

## 34. 3.11.1 UI refresh

- The Theme menu now shows dark and light themes in two columns. `ThemeManager.is_light_theme()` classifies themes by the lightness of `colors.background`, and `_build_theme_menu()` renders them with `QWidgetAction` + `QToolButton`, rebuilding on language changes.
- Removed the Neutral Dark and Neutral Light themes, taking the catalog from 15 to 13 themes.
- Every light theme now uses a softer, tinted background (page, panel, buttons, borders, and accent adjusted together) instead of near-white surfaces.
- Output-box colours come from `[themes.<key>.output]` (`background`, `foreground`, `border`). The hard-coded result-box background, white text, and blue border were removed from `ui/Widget*.ui`. Dark themes use `#141414FF`/`#FFFFFFFF`/`#4A90E2FF`, matching the previous look, and the legacy `colors.display_*` keys still work as fallbacks.
- The update dialog's headline follows the theme foreground colour, and its text area uses the `panel` background with the theme `border`; the hard-coded dark styling is gone. The text area now shows the latest release notes (the API `body` on success, otherwise the newest `doc/releasenote.md` section) instead of `history.md`.
- `lib/WindowTheme.apply_titlebar()` now calls `SetWindowPos(..., SWP_FRAMECHANGED)` and `DwmFlush()` after setting DWM attributes to force a title-bar repaint. `_select_theme()` colours the title bar before refreshing the background and re-applies it once the event loop is idle, removing the delay when switching themes.
- `[window]` gained `fullscreen`. When true, startup calls `showFullScreen()` and it takes precedence over `size_mode`; reloading the configuration with it disabled calls `showNormal()` and re-applies the size mode.
- `OutputView` and `SlotOutputView` gained `_OutputExpansion`: when even the minimum font size does not fit, the output row's stretch becomes 1 so the box uses the blank space above and below, restoring on `set_message()`, `clear_round()`, or fewer names. A re-entry guard prevents layout recursion.
- Version bumped to 3.11.1.


## 35. 3.11.2 startup and update improvements

- Added a single-instance guard: one window per version. Copies of the same version in other directories connect to that same window, while different versions can run side by side.
- Update checks now query GitHub directly and through every `[update].mirror_prefixes` entry at the same time; the first valid response wins, and failures are logged per channel.
- The update window renders the complete `doc/releasenote.md` as Markdown, keeping every `## vX.Y.Z` heading. A successful query syncs the matching version with the online release body.
- The update window uses per-pixel smooth scrolling and touch gestures. If the Update button cannot open a browser, the dialog stays open and shows the selectable URL instead of closing silently.
- **File > Initialize** no longer asks for confirmation; it still resets all modes, clears memory, and reports in the status bar and log.
- Switching modes resets the target mode first: Multi and ScrollMulti clear results and rolling pools, while Lift and ScrollLift keep the drawn pool and quantity.
- Help and licence documents start at the top every time; the program log still follows the newest line.
- Simplified and Traditional Chinese language packs back each other up for missing packs or individual keys, including roster and theme names.
- Fixed the output box collapsing incorrectly and squeezing text at the minimum font size when many names are drawn; theme or stylesheet repaints now trigger a clean relayout.
- Version bumped to 3.11.2.

## 36. 3.11.3 splash timing and build flow

- Startup now runs "read minimal config → create `QApplication` → show the
  splash immediately → single-instance check → icon and file checks → load
  `lib` and `MainWindow`", so scanning and loading no longer delay the first
  frame.
- Added `_splash_settings()`: it parses `[splash].enabled`/`mode`/`duration_ms`,
  falls back to 1000 for non-integers or booleans, and clamps negatives to 0.
- `build.bat` installs dependencies before compiling the UI and checks
  `errorlevel` after each step. It skips `pause` when `CI` is set and still
  pauses after success or failure for manual runs.
- GitHub Actions calls `script/build.sh` and `script/build.bat` directly,
  removing the duplicated install, UI compilation, and Nuitka commands.
  Artifact verification, naming, upload, and Release creation stay in the
  workflow.
- Version bumped to 3.11.3.

## 37. 3.11.4 output layout and logging

- The output label's vertical size policy changed from `Expanding` to
  `Ignored`. Wrapped long names no longer grow the window or leave stale row
  heights, and the box returns to its original height when names decrease.
- `_OutputExpansion` now debounces its collapsed baseline and records it only
  while collapsed with a zero row stretch. Collapsing invalidates and
  re-activates the layout so transitional sizes cannot poison the baseline.
- The expansion rule is now "expand at the base font size first; shrink the
  font only if the expanded box still does not fit" for both `OutputView` and
  `SlotOutputView`.
- `choose_slot_layout()` now scores whether a grid truly fits, and
  `_needs_expansion()` checks every column count instead of trusting one
  candidate, preventing false expansion in scroll modes.
- Changing the quantity in scroll modes no longer clears the current result
  layout. The next round's `begin_round()` rebuilds the grid, so displayed
  results are not stretched across the whole output box.
- All four draw buttons accept wheel-up to trigger one draw; wheel-down keeps
  its previous behaviour. Wheel deltas accumulate to one 120-unit notch.
- A normal start appends three blank lines to the log; a duplicate start writes
  only one `action=startup result=duplicate_instance` line.
- Normal operation logs use structured `StateManager.log` lines only. Full
  result dictionaries, mode-switch debug output, and `Multi`/`Lift` debug
  `print` calls were removed; draw logs keep the count and detailed names.
- Quantity adjustments are buffered and written as one final-value line when a
  draw, mode switch, log viewer, or other operation follows.
- Structured log timestamps now include milliseconds.
- Version bumped to 3.11.4.

## 38. 3.11.5 dynamic expansion and wheel acceleration

- Non-rolling output boxes no longer consume all available height as soon as
  the base font does not fit. `_OutputExpansion.set_target_height()` caps the
  visible label at the content height and collapses in step when content
  shrinks.
- Rolling output boxes also compute the minimum height needed at the base font
  for their grid: 12 names expand to about 368 px while 20 names continue to
  the limit, instead of every case filling the page at once.
- The output row still uses stretch=1 to reserve space, but the QLabel maximum
  height decides the visible box. Both expansion and collapse invalidate the
  layout explicitly.
- Deferred relayout timers are now children of the output QLabel, so a
  destroyed widget cannot call back into an invalid view.
- Wheel-up on the four draw buttons no longer clicks the button or starts a
  new round. During a rolling round it only calls `accelerate()` to advance the
  current round further; wheel-down keeps its previous behaviour.
- Plain Multi/Lift have no current round to accelerate, so wheel-up performs no
  draw there.
- Version bumped to 3.11.5.

## 39. 3.11.6 wheel triggers the active round

- During a rolling round, wheel-up on the draw button triggers one button
  action, stopping the next rolling name. It never starts a new round while
  idle.
- While idle, wheel-up is consumed by the filter without calling the button or
  triggering a draw.
- Wheel-down keeps its previous behaviour and does not draw.
- Multi/Lift finish synchronously and have no active round, so wheel-up still
  performs no draw there.
- Version bumped to 3.11.6.

## 40. 3.12.0 quantity controls stay compact

- Added `_prepare_quantity_layout()`: on all four mode pages the
  increase/value/decrease group gets a fixed vertical size policy and elastic
  space above and below.
- When the output box expands with content, the quantity buttons and number
  label keep their original height and stay centred in the quantity column
  instead of stretching into tall bars.
- The vertical quantity slider still follows the output height; this is
  intentional.
- Version bumped to 3.12.0.

## 41. 3.12.1 Linux AppImage packaging

- After the Nuitka standalone build, `script/build.sh` assembles
  `build/main.dist` or `build/randname.dist` into `build/AppDir` and generates
  `AppRun`, `randname.desktop`, and the icon.
- The script downloads `appimagetool` and the AppImage type2 runtime and writes
  `build/randname-<version>.linux.x64.AppImage`. `APPIMAGETOOL` and
  `APPIMAGE_RUNTIME` can point at local copies.
- `SKIP_APPIMAGE=1` keeps only the Nuitka standalone directory for local
  debugging.
- Packaging uses `appimagetool --appimage-extract-and-run`, so the build host
  does not need FUSE. End users should have FUSE; without it they can pass
  `--appimage-extract-and-run`.
- CI uploads both the `tar.zst` and the AppImage, and the GitHub Release publishes
  both Linux packages.
- Version bumped to 3.12.1.

## 42. 3.12.2 Startup phase timing

- `main.py` records `_START_ANCHOR` at module top (before the PySide6 imports)
  and stamps entry/app/splash/precheck/libs/data/window/reveal milestones inside
  `main()`; one `action=startup_timing` log line is written after the window is
  shown (see item 19 in §3).
- `script/test_config.py` gains 3 unit tests for the pure `_startup_summary()`
  helper.

## 43. 3.12.3 Bottom mode navigation bar

- Added a `←`/current mode/`→` button row at the bottom-left of the main
  window; arrows cycle the four mode pages and the mode button pops the same
  "Mode" menu as the menu bar (see the "Bottom mode navigation bar" subsection
  in §5).
- `config/language.toml` gains `mode_nav.prev/current/next` keys in all three
  language packs.
- Added `script/test_mode_nav.py` (7 tests, offscreen Qt).

## 44. 3.12.4 Cross-platform standalone splash launchers (experimental)

- Goal: show the startup image with native code before Python/Qt
  initialization to cut perceived startup time on slow devices (local
  baseline: PySide6 import ~0.1-0.5s, QApplication ~1s, first paint ~1s).
- `lib/launcher_linux.c`: X11 override-redirect window plus libpng blit;
  `fork`+`execv` starts the sibling `randname`; readiness uses a pipe (the
  child inherits the write end, fd passed via `RANDNAME_READY_FD`); with no
  DISPLAY it degrades to a transparent forwarder.
- `lib/launcher_win.cpp`: topmost Win32 popup plus GDI+ drawing;
  `CreateProcessW` starts the sibling `randname.exe` with the
  `RANDNAME_READY_EVENT` named event injected;
  `MsgWaitForMultipleObjects` waits for event / child exit / user dismiss /
  60s timeout.
- Python side: `main.py` gains `_notify_launcher_ready()`, called after
  `reveal_window` to write the pipe byte or `ctypes OpenEventW/SetEvent`; it
  no-ops without a launcher environment. Early exits (duplicate instance)
  need no signal because the launchers also wait on the child handle.
- Close timing: the launcher destroys the splash immediately on the ready
  signal, then still blocks until the child exits and propagates its exit
  code (AppImage FUSE mounts must stay alive).
- Build integration: `script/build.sh` moved dist detection earlier and added
  a gcc step (skipped without gcc/x11/libpng); `script/build.bat` compiles
  when `cl` is found; CI adds `libx11-dev`/`libpng-dev` on Linux and an
  `ilammy/msvc-dev-cmd` step on Windows.
- Default entry points stay unchanged (AppRun/desktop/release notes still
  point at the main program); launchers ship alongside. Known gap: launcher
  splash shows the raw PNG without the Python-drawn version text.
- Testing: `script/test_launcher_signal.py` (6 tests); the Linux prototype was
  compiled and verified locally on XWayland (mapping, ready-close timing,
  exit-code propagation, no-DISPLAY fallback, real end-to-end app); the
  Windows prototype has source-contract tests only and awaits CI compilation
  and field verification.

## 45. 3.12.5 Linux launcher blank-splash fix

- Root cause: `XCreateImage` declared `bitmap_pad=32` but received the 24-bit
  packed RGB buffer, so Xlib read 4 bytes per pixel and garbled the blit; the
  window mapped fine but no image content was ever written, leaving the white
  placeholder background.
- Fix: expand decoded RGB into a 32-bit XRGB buffer (little-endian B,G,R,0),
  set `bytes_per_line` to `img_w * 4`, and release it via `XDestroyImage`.
  Measured contrast: window center sampled `ffffff` before the fix versus the
  PNG's real center color `dea0c8` after.
- Regression guard: `LauncherSourceTests.MARKERS_LINUX` now includes
  `img_w * 4` and `xrgb`; packaged builds must re-verify splash pixels.

## 46. 3.12.6 Removing the 1-second QSplashScreen first-show block

- Finer splash milestones: pixmap_load, pixmap_scale, version_draw and
  splash_show were added after entry/app.
- Attribution (gdb stack sampling): image load + scale + version drawing total
  under 30ms; the whole second comes from a synchronous `nanosleep` inside
  `QSplashScreen::event()` on its first Show path (PySide6 6.11.1, identical on
  offscreen and xcb, re-occurring for every fresh instance; not removed by
  dropping the event filter, translucent/stack attributes, or an empty
  paintEvent override).
- Fix: `FastSplashScreen(QSplashScreen)` overrides `event()` to dispatch
  straight through `QWidget.event`. Local measurement: splash appears in
  152ms (was 1137ms) and the window is ready in 229ms (was 1200ms).
- Cost: the class-specific blank-cursor-on-activate and unused `message()`
  feature are dropped. The claim that display and `finish()` behavior were
  unchanged was wrong: 3.12.6 introduced a black-box regression (see §49),
  fixed in 3.12.9.
- Configuration note (unchanged): the remaining ~2000ms before reveal is the
  deliberate `[splash] mode=1 + duration_ms=2000` hold; set
  `duration_ms=800` or `mode=0` to shorten it.
- Regression guard: `test_config.py` asserts first-show under 500ms and that
  the rendered center pixel equals the fill color (see §49).

## 47. 3.12.7 Native Wayland support for the Linux launcher

- Motivation: on pure Wayland sessions (KDE/GNOME) the X11 path relies on
  XWayland, and override-redirect windows are invisible on some compositors;
  the launcher now prefers native Wayland.
- Protocol source: the freedesktop wayland-protocols 1.44 `xdg-shell.xml` is
  vendored to `script/wayland/` (1415 lines, upstream copyright header kept
  verbatim);
  `wayland-scanner` generates the client bindings at build time, so no system
  wayland-protocols package is required.
- Implementation (`#ifdef HAVE_WAYLAND`): registry binds compositor(v3)/
  shm(v1)/xdg_wm_base(v1)/output(v2); a fullscreen ARGB8888 buffer is built in
  a `memfd_create` + mmap (black background; the PNG converted to the ARGB
  little-endian memory order **B,G,R,A** — writing R,G,B,A first swapped the
  red/blue channels, fixed and verified by instrumented sampling
  center=ffdea0c8; power-of-two integer downsampling when larger than the
  output); xdg ping→pong, toplevel close→exit; the main loop is
  poll(wl fd + ready pipe) + waitpid + 60s timeout.
- Key pitfalls (all fixed): explicit `wl_display_flush` after create/commit or
  the first configure never arrives; the compositor must be bound at v3
  (set_buffer_scale is a v3 request); attaching a buffer before the first
  configure is a protocol error — commit empty first, then after configure do
  ack + set_fullscreen + set_buffer_scale + attach + commit; if
  `wl_display_get_error` is set after the configure wait loop the launcher
  falls back to X11.
- Selection order: `WAYLAND_DISPLAY` present → Wayland (falls back to X11 on
  failure) → X11 failure → display-less forwarder; `RANDNAME_FORCE_X11=1`
  forces X11 for comparison.
- Build integration: `script/build.sh` adds `-DHAVE_WAYLAND` only when
  `wayland-scanner` and `pkg-config wayland-client` are available, otherwise
  X11 only; CI Linux gains `libwayland-dev`.
- Verification: instrumented pixel sampling plus full regressions (ready-signal
  blocking, fast-exit code propagation, no-display fallback, forced X11, and
  the exact build.sh command chain) all pass; `test_launcher_signal.py` adds
  xdg-shell.xml assertions and Wayland markers (131 tests). Real on-screen
  Wayland display is left for user field testing.

## 48. 3.12.8 Dropping native Wayland, removing the double splash

- Field feedback: when launched through the launcher's Wayland path the theme
  image landed in the bottom-right corner with a blank/black block in the
  screen centre. Screenshot diagnosis confirmed two layers of causes:
  1. the launcher's `xdg_toplevel.configure` handler ignored the
     compositor-supplied size/states; on the first configure KWin reports a
     small cascaded size while the code attached the pre-built fullscreen
     output-sized buffer → blank window;
  2. Wayland clients cannot position themselves, so the launcher window and
     the main program's in-process splash window got cascaded by the
     compositor (with X11 both centered and overlapped, hiding the issue).
- Decision: remove the native Wayland code entirely (the three
  `#ifdef HAVE_WAYLAND` blocks and `_GNU_SOURCE` in `launcher_linux.c`,
  `script/wayland/xdg-shell.xml`, the scanner step in build.sh, CI's
  `libwayland-dev`); all desktops use the X11 override-redirect path —
  Wayland sessions work through XWayland (KDE exposes `DISPLAY=:0`).
  `RANDNAME_FORCE_X11` was removed accordingly.
- Double-splash root fix: `main.py` gains `_launcher_present()` (checks
  `RANDNAME_READY_FD`/`RANDNAME_READY_EVENT`); under a launcher environment
  `splash_enabled` is forced to False — the main program no longer opens its
  own splash and no longer waits `duration_ms`, showing the window as soon as
  it is ready while the launcher's instant splash closes on the ready signal.
  Standalone launches are unchanged.
- Fallback timing defect fixed: both the no-display fallback and the main-path
  tail now `waitpid` before closing the pipe read end, so a child write can no
  longer hit SIGPIPE and lose its exit code.
- Verification: `gcc -O2 -Wall -Wextra` zero warnings and no wayland
  dependency; on XWayland the window is centered at (460,290) with center
  pixel dea0c8; rc=7 propagates (including no-display fallback); under the
  launcher `startup_timing` has no splash marks and reveal≈window, standalone
  keeps full splash marks plus the 2000 ms dwell; full suite 132 tests pass.

## 49. 3.12.9 Fixing the FastSplashScreen black-box regression

- Symptom: launching `randname`/AppImage directly showed a black splash box
  (present since 3.12.6; the native C/X11 launcher was unaffected).
- Root cause: after overriding `event()`, the inherited
  `QSplashScreen.paintEvent` was never dispatched (measured 0 calls), so only
  the background painted while the pixmap data stayed correct. The earlier
  check only measured timing, and XWayland `winId` grabs return black for any
  window (even a QLabel control), which masked it.
- Fix: `FastSplashScreen` now also overrides `paintEvent()` and draws
  `self.pixmap()` via `QPainter.drawPixmap(self.rect(), ...)` (the pixmap
  already carries config scaling and the version text). Measured xcb 23ms and
  offscreen 5ms, with grab center matching the PNG color dea0c8.
- Regression guard: `test_fast_splash_show_no_one_second_block` now asserts
  both timing and that the `grab()` center equals the solid fill color; a
  reverse check confirms the old implementation fails it.
- Platform note: offscreen samples #efefef and xcb samples the theme
  background #202326 for an unpainted splash; asserting "not the fill color"
  avoids depending on the platform background.
- Windows review (same commit; not compilable locally, static audit) found a
  **critical defect**: `build_env_block` appended the new entry after the
  environment block's terminating empty string, so the child never parsed
  `RANDNAME_READY_EVENT` — readiness never signaled and the splash would
  linger until the app exited. Switched to `SetEnvironmentVariableW` plus
  `CreateProcessW` with a NULL environment (inheritance); also dropped an
  unused variable, enlarged path buffers, and removed the unnecessary
  ole32.lib. `test_launcher_signal.py` gained a positive `SetEnvironmentVariableW`
  marker and negative `GetEnvironmentStringsW`/`CREATE_UNICODE_ENVIRONMENT` guards.

## 50. 3.13.0 release notes

- This release bundles everything from 3.12.1–3.12.9: Linux AppImage packaging,
  staged startup timing logs, the bottom-left mode navigation bar, the
  experimental standalone splash launchers for both platforms (default entry
  points unchanged), the in-process splash first-show speedup and black-box
  fix, the launcher double-splash suppression with the X11/XWayland fallback,
  and the Windows launcher environment-block fix.
- Launcher design: Linux uses an X11 override-redirect window plus libpng
  (via XWayland on Wayland desktops); Windows uses Win32+GDI+. The native
  Wayland attempt was dropped in 3.12.8 due to cascading-window and
  positioning limitations.
- Known edges: the launcher shows the raw PNG without the Python-drawn version
  text; the Windows launcher still needs CI/on-device verification including
  antivirus behavior; the intentional `[splash].duration_ms` hold still counts
  toward the reveal timestamp.

## 51. 3.13.1 Windows build script fix

- The v3.13.0 Windows package lacked `randname launcher.exe`: CI logs show
  build.bat stopped right after Nuitka succeeded, not even reaching the final
  `echo` line. Root cause assessment: the batch file used pure LF endings, and
  the newly introduced parenthesized blocks with labels made cmd terminate the
  script early (the old pure-LF file survived only because its tail used simple
  single-line commands).
- Fix: `script/build.bat` converted to CRLF throughout; the launcher section
  rewritten in single-line `if`+`goto` style (`:launcher_no_msvc` /
  `:launcher_fail` / `:launcher_done`) without parenthesized blocks. Whether
  the Windows launcher actually compiles must be confirmed in the next CI run.

## 52. 3.13.2 Windows CI launcher-build fallback

- Even with 3.13.1 (CRLF + no parenthesized blocks) the CI run reproduced the
  same symptom: the build.bat log stops at Nuitka's `Successfully created`,
  the launcher section produced no output, and the 7z had no
  `randname launcher.exe`; no error anywhere and the job succeeded. The
  line-ending/block hypothesis is thus falsified; the real cause is unknown
  and cannot be reproduced locally (no Windows environment).
- Fallback: the workflow now has a dedicated pwsh step
  "Build splash launcher (experimental)" after "Build with script\build.bat"
  that locates the dist dir, checks for `cl.exe`, compiles via
  `cmd /c cl ...`, and only warns plus cleans up on failure (never blocks the
  release).
- Diagnostics: build.bat echoes `[build.bat] Nuitka returned errorlevel=%errorlevel%`
  right after Nuitka so the next CI log shows whether the batch continues past
  that point.
- The launcher section stays in build.bat: local Windows builds still get the
  launcher from it, and if both paths run on CI the result is idempotent.

## 53. 3.13.3 Windows launcher compile root-cause fix

- The 3.13.2 pwsh step finally surfaced real cl output: `launcher_win.c` was
  compiled as C, and `gdiplus.h` (which uses `Image::FromFile`, `new/delete`,
  `using namespace Gdiplus`) produced masses of C2223/C2061 errors, so the
  launcher still never shipped. **Root cause: GDI+ headers are a C++ interface;
  the `.c` extension forced C mode.**
- Fix: renamed `script/launcher_win.c` → `launcher_win.cpp` (cl auto-selects
  C++ by extension); workflow step, build.bat, tests and manifest references
  updated; added `/DUNICODE /D_UNICODE` to silence wide-char warnings.
- Side note: why build.bat silently stops after Nuitka on the runner remains
  open (pending the `[build.bat] Nuitka returned errorlevel=` diagnostic line
  in the next log), but the CI launcher no longer depends on the batch file —
  the pwsh step is authoritative and the bat section only serves local builds.

## 54. 3.13.4 Launcher icons and source moved into lib

- Layout: launcher sources moved from `script/` into `lib/` (`lib/launcher_linux.c`, `lib/launcher_win.cpp`, new `lib/launcher_win.rc`); `script/` keeps only feature-unrelated test and build scripts, with build scripts/CI/tests/manifest references updated.
- Windows icon: `lib/launcher_win.rc` embeds `ui/randname1.ico` as resource ID 1 (`IDI_LAUNCHER_ICON`); `rc.exe` runs before `cl` (build.bat and the CI pwsh step). `launcher_win.cpp` sets `WNDCLASSW.hIcon/hIconSm` and `WM_SETICON` after window creation, giving the exe file and window/taskbar the randname1 icon.
- Linux icon: `launcher_linux.c` now loads PNGs as 32-bit RGBA (opaque filler when no alpha) and sets `_NET_WM_ICON` via `XChangeProperty` from `ui/randname1.png` (already packaged); silently skipped when missing.
- GitHub Release cleanup (not code): each minor line keeps only its latest Release (13 total); the other 13 releases were deleted while git tags were preserved, and their notes were merged into the kept release bodies.

## 55. 3.13.5 Windows launcher window-class fix

- The v3.13.4 Windows CI exposed a compile error: `WNDCLASSW` has no `hIconSm` member (it belongs to `WNDCLASSEXW`), so `launcher_win.cpp` failed its first real C++ compile and the launcher took the warn branch again.
- Fix: switched to `WNDCLASSEXW` (with `cbSize`) plus `RegisterClassExW`, keeping `hIcon/hIconSm` and `WM_SETICON`; `test_launcher_signal.py` gained `WNDCLASSEXW`/`RegisterClassExW` contract guards.
- The v3.13.4 minor release, missing the Windows launcher, is superseded by 3.13.5 (release notes combine 3.13.4 + 3.13.5).

## 56. 3.13.6 Exit button, launcher sizing config and release naming

- Added an Exit button at the bottom-right of the main window: placed in the same bottom bar layout as the mode nav (after the stretch), clicking triggers `action_exit` (same source as the menu bar), and text/tooltip follow the language; the bottom-bar font cap for mode and exit buttons went from 14 to 15 (one size larger), applied in `_apply_ui_config`.
- Unified launcher sizing: `lib/launcher_linux.c` and `lib/launcher_win.cpp` now read `[splash]` from sibling `config/config.toml` (`size_mode`/`screen_ratio`/`aspect_ratio`/`width`/`height`; fallback to `.config.default.toml` when missing, keep defaults on parse failure), matching main.py `_configured_size` semantics and fitting the original aspect ratio; either edge is capped at `LAUNCHER_MAX_EDGE` = 500px (keeping the 9/10 screen guard). Linux uses a new bilinear `scale_rgba()` before blitting; Windows relies on GDI+ `DrawImage` scaling. Measured config read+parse cost is ~0.06ms, negligible.
- Windows launcher output renamed to `randname launcher.exe` (space, no hyphen), with build.bat, CI pwsh, tests, manifest and docs updated; Linux remains `randname-launcher`.
- Release asset naming: Windows `randname-x.x.x.win.x64.7z`; Linux `randname-x.x.x.linux.x64.tar.zst` (via `tar --zstd`) and `randname-x.x.x.linux.x64.AppImage`; workflow, build.sh AppImage output name, README and manifest updated.
- Version bumped to 3.13.6.
