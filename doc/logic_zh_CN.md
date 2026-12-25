# randname 业务逻辑说明（简体中文）

Copyright (C) 2026 HQZ-OhNone <ohnone_hqz@outlook.com>

This program is free software: you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later
version. This program is distributed in the hope that it will be useful, but
WITHOUT ANY WARRANTY; see the GNU General Public License for more details.

本文记录 randname 3.12.1 的实际业务逻辑、隐藏机制和容易踩坑的边界。英文版见
`logic_en_US.md`，正體中文版见 `logic_zh_TW.md`。

## 1. 术语与模式

| 内部标识 | 简体界面 | 繁體界面 | English | 页面 |
| --- | --- | --- | --- | --- |
| `Multi` | 多抽 | 多抽 | Multi | 多抽页面 |
| `Single` | 单抽 | 單抽 | Single | 多抽页面（数量 1） |
| `Lift` | 减量抽 | 減量抽 | Lift | 减量抽页面 |
| `ScrollMulti` | 滚动多抽 | 滾動多抽 | ScrollMulti | 滚动多抽页面 |
| `ScrollSingle` | 滚动单抽 | 滾動單抽 | ScrollSingle | 滚动多抽页面（数量 1） |
| `ScrollLift` | 滚动减量抽 | 滾動減量抽 | ScrollLift | 滚动减量抽页面 |

- “单抽”和“滚动单抽”只是菜单快捷方式，不创建独立控制器或页面。
- 内部结果、日志和记忆仍使用 `Multi`、`Lift`、`ScrollMulti`、`ScrollLift` 作为 `mode` 字段。
- 用户可见文本不再出现裸 `ScrollMulti` 等内部标识。

## 2. 文件与职责

| 路径 | 职责 |
| --- | --- |
| `main.py` | 启动、主窗口、菜单、状态栏、底部模式栏、页面切换、记忆回填、查看器入口 |
| `lib/version.py` | `APP_VERSION = "3.12.1"` |
| `lib/Multi.py` | 多抽算法 |
| `lib/Lift.py` | 减量抽算法 |
| `lib/ScrollMulti.py` | 滚动多抽控制器 |
| `lib/ScrollLift.py` | 滚动减量抽控制器（继承 ScrollMultiController） |
| `lib/OutputView.py` | 非滚动输出框自适应；滚动模式固定格子 `SlotOutputView` |
| `lib/TextViewer.py` | 只读、实时刷新的帮助/许可证/日志查看器 |
| `lib/UpdateDialog.py` | 检查更新窗口、GitHub Releases 查询与版本比较 |
| `lib/StateManager.py` | 配置、记忆结果、日志 |
| `lib/importnames.py` | 启动时加载名单 |
| `lib/ThemeManager.py` | 主题读取、样式表 |
| `lib/BackgroundWidget.py` | 主题背景图、裁切、渐变模糊与阴影 |
| `lib/WindowTheme.py` | Windows 标题栏颜色 |
| `lib/LanguageManager.py` | 语言包、翻译、回退 |
| `ui/*.ui` | Qt Designer 源文件 |
| `lib/ui_*.py` | `pyside6-uic` 编译产物，构建前重新生成 |
| `config/config.toml` | 主配置 |
| `config/name.toml` | 名单 |
| `config/theme.toml` | 主题 |
| `config/language.toml` | 语言包 |
| `doc/memory.json` | 各模式最近结果（仅用于导出/导入） |
| `doc/log.log` | 持久日志 |
| `doc/logic_*.md` | 本业务逻辑文档 |

## 3. 启动流程

1. `main.py` 打印 GPL 横幅。
2. `_bootstrap_config()` 先读取配置（仅 TOML，供启动画面决定尺寸）；失败时读取 `.config.default.toml`，再失败使用内建配置。
3. 创建 `QApplication`。
4. `_splash_settings()` 解析 `[splash]` 的 `enabled`/`mode`/`duration_ms` 并夹紧非法值。
5. 立即加载、缩放并显示启动画面；按 `[splash]` 的 `size_mode`/`screen_ratio`/`aspect_ratio` 保持宽高比，显示后执行 `processEvents()`，其余扫描与加载都排在启动画面之后。
6. `_draw_splash_version()` 在缩放后的图片右下角绘制 `v3.12.1`；字号始终按图片宽度的三分之一自动缩放，文字固定为纯白色，不提供字号或颜色配置。
7. 启动画面显示后才导入 `lib.SingleInstance` 并检查单实例；同一版本已在运行时唤醒既有窗口、关闭启动画面并退出。
8. 加载图标，再以 `_startup_file_check()` 收集可恢复文件警告。`required` 当前恒为空，因此“启动检查失败”分支不可达。
9. 导入 `lib` 模块。
10. 图标、启动图、帮助、许可证、日志与记忆路径固定于代码，不再有可配置路径段。
11. 不读取记忆偏好；每次启动都从配置档与独立配置档读取界面状态。
12. 日志等级：`[logging].level` > `INFO`；该等级只控制文件写入。
13. 主题：`theme.toml` 的 `default` > `config.toml` `app.theme`（旧键，兼容） > 主题目录第一项。
14. 语言：`language.toml` 的 `preferred` > `config.toml` `app.language`（旧键，兼容） > 系统语言 > `en_US`。
15. 名单：`config.toml` 的 `app.roster` > 名单目录第一项。
16. 模式：`config.toml` 的 `app.default_mode` > `Multi`；数量固定从 1 开始。
17. 创建 `MainWindow`，应用主题；主窗口是否立即显示取决于 `[splash].mode`。
18. `[splash].mode = 1` 时先只显示启动画面，剩余时间到后才显示主窗口并关闭启动画面；其他模式在主窗口准备好后立即显示并关闭启动画面。
19. 启动分阶段计时：`main()` 内在 entry/app 后记录 pixmap_load、pixmap_scale、version_draw、splash_show、splash、precheck、libs、data、window、reveal 各点，主窗口显示后由 `_startup_summary()` 换算为相对 `_START_ANCHOR`（模块导入起点）的毫秒串，以一行 `action=startup_timing` 写入 `doc/log.log`。常开；重复启动与必要文件缺失等提前退出路径不记录。

## 4. 配置优先级

### 4.1 主题

```
theme.toml 的 default（有效）
  > config.toml [app].theme（旧键，兼容）
  > 主题目录第一项
```

### 4.2 语言

```
language.toml 的 preferred（有效）
  > config.toml [app].language（旧键，兼容）
  > 系统语言
  > en_US
```

### 4.3 其他

- 名单：`config.toml [app].roster` > 第一组名单。
- 模式：`config.toml [app].default_mode` > `Multi`。
- 日志等级：`config.toml [logging].level` > `INFO`。
- 数量：固定从 1 开始。
- 窗口：每次启动都由 `config.toml [window]` 计算初始尺寸，不读取记忆尺寸。

启动时不会从记忆文件恢复主题、名单、日志等级、模式、语言、数量或窗口尺寸。

## 5. 窗口尺寸与状态栏

### 5.1 初始尺寸

`_configured_size(section, screen_width, screen_height)`：

1. `size_mode = "fixed"` 且 `width`/`height` 为正整数：直接使用。
2. 否则读取 `screen_ratio`（默认 0.75，范围 0.05~1.0）和 `aspect_ratio`（默认 1.5）。
3. `width = screen_width * screen_ratio`。
4. `height = width / aspect_ratio`。
5. 若 `height > screen_height * screen_ratio`，则 `height = screen_height * screen_ratio`，`width = height * aspect_ratio`。
6. 结果转整数，至少为 1。

`size_mode = "maximum"` 时不计算上述尺寸；`_window_is_maximized()` 判断后只设置最小尺寸，并在 `reveal_window()` 中用 `showMaximized()` 显示主窗口。刷新配置时若可见，也会立即最大化。

启动画面使用相同算法，默认 `screen_ratio = 0.25`、`aspect_ratio = 2.0`。

启动画面关闭时机由 `[splash].mode` 决定：

- `mode = 0`：主窗口准备好后立即 `window.show()` 并关闭启动画面。
- `mode = 1`：只显示启动画面，等 `duration_ms - splash_timer.elapsed()` 到点后再 `window.show()` 并 `splash.finish(window)`。
- 延后显示主窗口是为了避开 Wayland：Wayland 不支持 `QSplashScreen` 置顶，主窗口一旦提前显示就会完全盖住启动画面。
- `_splash_wait_ms(mode, duration_ms, elapsed_ms)` 负责计算剩余毫秒数，其他模式返回 0。

### 5.2 拉伸与持久化

- `[window].resizable = true` 时允许用户拖动边缘；最小尺寸 640×480。
- `resizable = false` 时 `setFixedSize()`。
- 内容变化（长名字、导入记忆、滚动 tick、字号变化）不会改变窗口尺寸。
- 用户拉伸后，`resizeEvent` 启动 450ms 单次定时器；定时器触发时写入记忆。
- 窗口状态变化（最大化/还原）也触发保存。
- 关闭窗口时再次保存。
- 最大化时保存 `normalGeometry()` 的宽高和 `maximized: true`；还原时保存当前宽高和 `maximized: false`。
- 启动时记忆尺寸会被夹紧到当前屏幕可用区域，避免窗口超出屏幕。
- “文件 > 刷新程序状态”不重置当前窗口尺寸。

### 5.3 状态栏

- 左侧是 `QStatusBar.showMessage()` 临时消息。
- 右侧永久控件依次为：模式、名单、数量、主题、语言、日志等级、版本；每项前有 `|` 分隔符。
- `[statusbar]` 的 `show_*` 控制显示/隐藏。
- 切换模式、名单、数量、主题、语言、日志等级、刷新配置后调用 `_update_status_info()`。
- 版本来自 `lib/version.py`。

### 5.4 底部模式切换栏

- 中央区域堆叠页下方（`gridLayout` 第 1 行，状态栏之上）以裸 `QHBoxLayout` 排入一行按钮：`←`、当前模式、`→`，左对齐。不套容器 QWidget，避免主题 QSS 给容器刷不透明底色遮住背景图。
- 三个按钮都是 `QPushButton`，样式由主题全局按钮 QSS 自动提供，与页面按钮同款；字体跟随 `[ui].font_family`，字号取 `[ui].button_font_size` 与 14 的较小值。
- 左右箭头按 `MODE_NAV_ORDER`（Multi→Lift→ScrollMulti→ScrollLift）循环切换、首尾回绕，内部复用 `_switch_mode()`，语义与菜单切换完全一致（含目标模式状态重置与 `mode_switch` 日志）。
- 模式按钮文本为当前模式名（复用 `mode.*` 语言键，`_update_status_info()` 同步刷新）；点击调用 `menu_mode.exec()` 在按钮下方弹出菜单栏“模式”菜单，共用同一 QMenu 实例，效果与菜单一致。
- 提示气泡使用 `mode_nav.prev` / `mode_nav.current` / `mode_nav.next` 键，三语同步。

## 6. 输出框自适应

### 6.1 非滚动模式（OutputView）

`lib/OutputView.py` 包装一个 `QLabel`：

1. `setSizePolicy(Expanding, Ignored)`、`setMinimumSize(0, 0)`：保留 `.ui` 的 160 水平 stretch，垂直高度完全由布局行 stretch 决定，`minimumSizeHint` 不撑大窗口。
2. 基准字号 `[ui].display_font_size`；下限 `display_min_font_size`；步长 `display_font_step`；行距 `display_line_spacing`；内边距 `display_padding`。
3. 显示姓名列表时按显示宽度贪婪分行，姓名之间两个空格，不会从姓名中间断开。
4. 先用基准字号排版；基准字号放不下时按内容所需高度扩张输出框，而不是一次占满可用空间；扩张后仍放不下才逐步缩小字号。
5. 极端情况下单个姓名仍比结果框宽时，允许 Qt 在字符间换行，避免内容完全不可见。
6. `set_message()` 用于“等待输入”“暂无结果”等占位文案，始终使用基准字号。
7. `resizeEvent` 触发重新排版；收合状态下才采样基准高度，避免记录扩张过渡尺寸。

### 6.2 滚动模式（SlotOutputView）

`SlotOutputView` 复用原输出 `QLabel` 作为背景容器，内部用 `_SlotGrid` 手动摆放子 `QLabel`：

1. `begin_round(pool, quantity)` 创建 `quantity` 个固定格子。
2. 第一次 `set_names()` 时计算布局并锁定：目标行数按 `round(sqrt(N * H / W))` 估算；比较所有栏数组合，优先字号最大，字号相同时优先真正放得下的布局，再选择最接近目标行数的配置。6 人、宽输出框通常为 2 行 × 3 列。
3. 每个格子等宽等高，文字水平/垂直居中；最后一行不足时整行居中。
4. 锁定后每次 tick 只更新格子文字，格子几何不变，已停止的名字不会移动。
5. 基准字号在收合高度下放不进时，按内容所需高度逐步扩张输出框；扩张后仍放不下才缩小字号并重新锁定。
6. `clear_round()`、下一轮 `start()`、重置或导入结果时清除锁定；调整数量不立即破坏当前结果，由下一轮 `begin_round()` 重建。
7. `set_message()` 显示占位文案；导入历史结果时按结果人数建立格子并计算一次布局。
8. ScrollMulti 与 ScrollLift 共用该视图。

## 7. 多抽（Multi）

`Multi.Multi(alllist, quantity)`：

1. 若 `quantity > len(alllist)`：`outdict = {}`，返回。
2. 否则从完整名单键中无放回随机抽取 `quantity` 个。
3. `outdict` 下标重排为 `"0"`, `"1"`, ...，每项为 `{"code": 原键, "name": 姓名}`。
4. 时间格式 `%Y-%m-%d-%H:%M:%S`（短横线分隔）。
5. 每次抽取都从完整名单开始，不消耗名单。

结果：

```json
{
  "mode": "Multi",
  "quantity": {"total": 9, "selected": 3},
  "time": "2026-10-18-12:00:00",
  "outdict": {
    "0": {"code": "1", "name": "张三"}
  }
}
```

## 8. 减量抽（Lift）

`Lift.Lift(alllist, Liftdict, quantity)`：

1. `Liftdict` 是当前剩余名单；首次为空时由 `MainWindow` 传入完整名单。
2. 若 `Liftdict` 为空或 `quantity > len(Liftdict)`：`outdict = {}`，`Liftdict` 原样返回，界面显示“暂无结果”。
3. 否则从 `Liftdict` 无放回抽取，`outdict` 每项为单键包裹 `{原键: 姓名}`（与 Multi 不同）。
4. `Liftdict` 更新为未抽中的人。
5. `quantity` 字段：
   - `total`：完整名单人数；
   - `wasted`：`total - len(抽取前 Liftdict)`；
   - `selected`：本次抽取数；
   - `Lift`：`len(抽取前 Liftdict) - selected`，即本轮之后剩余人数（命名容易误解）。
6. `alllist` 直接引用完整名单字典，会随结果写入记忆。
7. “重置”清空 `lift_current_dict`，下一次从完整名单开始；数量不变。
8. 切换名单或刷新后名单内容变化时，`lift_current_dict` 清空。

## 9. 滚动多抽（ScrollMulti）

`ScrollMultiController`：

- 构造时复制名单，`quantity` 默认 1，定时器间隔 `max(1, 1000 // rate)`。
- `start()`：
  1. 名单为空时调用 `on_warning(0)` 并返回。
  2. `total = min(quantity, len(names))`；请求数超过名单时警告。
  3. `pool = dict(names)`，为本轮建立共享池。
  4. 创建 `total` 个 reel，每个 reel 有独立随机顺序、当前索引、当前键/姓名。
  5. 调用 `view.begin_round(pool.values(), total)` 建立固定格子；第一次 tick 时锁定本轮布局与字号。
  6. 立即 `_tick()` 显示第一帧，再启动定时器。
- `_tick()`：
  - 对每个 active reel 取顺序中的下一个键；
  - 顺序用完则重新洗牌；
  - 若键已不在池中（快速点击造成的过期键），重新洗牌并跳过；
  - 更新 reel 的键/姓名；
  - 刷新输出框。
- `stop_next()`：
  1. 取第一个 active reel；
  2. 标记为 inactive；
  3. 若它当前键已被更早停止的 reel 占用，则从剩余池随机补一个；
  4. 从池中移除该键；
  5. 为所有仍 active 的 reel 重建顺序，保证不会再落到已固定名字；
  6. 刷新输出；
  7. 若没有 active reel，调用 `_finish()`；否则更新按钮文案。
- 按钮文案：运行中 `停止（剩余/总数）`，空闲 `抽取`。
- `_finish()`：停止定时器、置 `running = False`、构造结果、恢复按钮、回调 `on_result(result, meta)`。
- 结果：
  - `mode = "ScrollMulti"`；
  - `time` 短横线格式；
  - `quantity.total = len(names)`，`quantity.selected = total`；
  - `outdict` 按停止顺序 `"0"`, `"1"`, ...，每项 `{"code", "name"}`；
  - 同一轮 code 不重复。
- `show_result(result)`：从记忆恢复显示，不启动滚动；`outdict` 支持 `{"name","code"}` 和单键包裹两种旧格式。
- `update_names()`：名单变化时更新并重置；`update_rate()` 只改间隔；`set_quantity()` 在空闲时清除布局锁定，下一轮重新布局。

## 10. 滚动减量抽（ScrollLift）

`ScrollLiftController` 继承 `ScrollMultiController`，复用滚动/逐个停止逻辑，并增加“跨轮剩余池”：

- `lift_pool` 初始为完整名单。
- `start()`：
  1. `lift_pool` 为空时警告并返回；主窗口显示“剩余名单已空，请重置后继续”。
  2. `available = len(lift_pool)`；`total = min(quantity, available)`；请求数超过剩余时警告。
  3. 保存 `round_available = available`。
  4. 本轮池 `pool = dict(lift_pool)`。
  5. 创建 reel、锁定字号、启动定时器。
- 停止逻辑与 ScrollMulti 相同；本轮固定的人从 `pool` 移除。
- `_finish()`：先把 `lift_pool = dict(pool)`（本轮结束后剩余的人），再走父类完成逻辑。
- 结果：
  - `mode = "ScrollLift"`；
  - `quantity.total = len(names)`；
  - `quantity.wasted = total - round_available`；
  - `quantity.selected = total`；
  - `quantity.Lift = round_available - total`；
  - `outdict` 为本轮抽中者；
  - `alllist` 为完整名单；
  - `Liftdict` 为本轮之后剩余名单。
- `reset()`：恢复 `lift_pool = dict(names)`，清空输出，数量不变。
- `show_result()`：显示记忆结果；若存在 `Liftdict` 则恢复剩余池；旧记忆没有 `Liftdict` 时用完整名单减去 `outdict` 的 code 恢复。
- 切换名单/刷新后名单变化：`update_names()` 会重置剩余池。
- 导入记忆不会立即改变当前主题/语言；只恢复结果和剩余池。

## 11. 单抽与滚动单抽别名

- 菜单“单抽” → `_show_single_page()`：
  - `multi_quantity = 1`；
  - 更新数量标签；
  - 切到多抽页面。
- 菜单“滚动单抽” → `_show_scroll_single_page()`：
  - `scroll_multi_quantity = 1`；
  - 更新控制器数量；
  - 切到滚动多抽页面。
- `default_mode` 兼容：
  - `"Single"` → Multi 数量 1；
  - `"ScrollSingle"` → ScrollMulti 数量 1；
  - 其他非法值 → Multi。
- 不创建 `Single.py`、`ScrollSingle.py`、`WidgetScrollSingle.ui` 或对应页面。

## 12. 记忆文件

### 12.1 结构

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

- 记忆文件只保存各模式的最近结果，不再保存主题、名单、模式、语言、日志等级、数量或窗口尺寸。
- `last_results.*` 的运行期条目通常为 `{"result": ..., "meta": ...}`；Multi/Lift 使用 `{"result": ..., "time": ...}`。
- 写入使用 `json.dumps(..., ensure_ascii=False, indent=2)`，UTF-8。
- `save_memory()` 先写 `.tmp` 再 `replace()`，避免中断留下半个 JSON。
- 读取时 `_normalize_memory()` 只保留 `last_results`，丢弃旧的 `preferences` 与 `loaded_config`。
- 旧版 `ScrollSingle` 结果不再单独恢复；旧版 `last_results` 中的其他键会被忽略。

### 12.2 保存与导入

- 每次抽取/滚动停止后保存最近结果。
- 主题、名单、语言、日志等级、模式、数量和窗口尺寸变化都不再写入记忆文件。
- 导入/导出记忆不会写入 `config/`，也不会改变当前界面状态。
- 导入旧记忆文件时只恢复 `last_results`；其中的 `preferences`、`loaded_config` 会被忽略。
- 记忆文件损坏时回退到只含 `last_results` 的默认结构，不阻止程序启动。

## 13. 日志

- `StateManager.configure_logging(level)` 把根 logger 设为 DEBUG，并安装 `_SessionLogHandler`。
- `_SessionLogHandler` 始终把 Python logging 记录保存到 `SESSION_LOG_RECORDS`，再按所选等级写入 `doc/log.log`。
- `StateManager.log(level, action, result=None, error=None)` 写入精简单行：

```
time=2026-10-18 12:00:00 level=INFO action=Multi result=(...)
```

- 字段顺序固定：`time` → `level` → `action` → `result` → `error`。
- `StateManager.log()` 也会先写入 `SESSION_LOG_RECORDS`，再判断文件等级；因此日志窗口始终包含本次运行的全部等级。
- 日志查看器把会话记录渲染为 HTML，并给行首的 `level=...` 或 `[INFO]` 等级标记上色。
- `_log_value()` 把换行/制表符替换为空格，把 `{}[]` 替换为 `()`，保证严格单行。
- 日志等级低于当前等级时不写入。
- “关于 > 程序日志”读取日志文件，不是只读内存中的会话记录；因此可以看到程序启动以来的完整持久日志。
- 日志查看器每 `[viewer].refresh_ms` 毫秒检查一次文件修改时间/大小；文件追加、替换、删除都会刷新。

## 14. 内部文本查看器

`lib/TextViewer.py`：

- 帮助/许可证使用 `QTextBrowser` + `setMarkdown()`；日志使用 `QTextBrowser` + `setHtml()` 高亮等级。
- 只读：`setReadOnly(True)`、禁用撤销/重做。
- 非模态：`setModal(False)`，可一边运行主程序一边查看。
- `QFileSystemWatcher` 监听文件和父目录；同时用 `QTimer` 轮询兜底。
- 帮助与许可证每次打开都回到顶部；日志保持跟随底部，用户上滚后不强制跳回。
- 尺寸：
  - 使用父窗口所在屏幕的 `availableGeometry()`；
  - 宽高不超过 `available * max_screen_ratio`，再减 24px 边距；
  - 最大 900×680，最小尺寸按可用区域收缩；
  - 居中显示。
- 触屏：`QScroller.grabGesture(viewport, LeftMouseButtonGesture)`；滚动条宽 22px；关闭按钮最小高度 40px。
- 同一路径重复打开时激活已有窗口，不重复创建。
- 帮助/许可证文件内容变化时实时刷新，不需要重新打开。

## 15. 主题与语言

### 15.1 主题

- `config/theme.toml` 集中保存 `default` 与 `[themes.<键>]`。
- 每个主题含 `color_format`、`name`（多语言）和 `colors`。
- 支持 `HexA`、`Hex`、`RGBA`、`RGB`。
- `_stylesheet()` 生成全局 QSS：
  - 页面/控件背景、文字；
  - 输出框 ID 选择器：`label_MultiOutput`、`label_LiftOutput`、`label_ScrollMultiOutput`、`label_ScrollLiftOutput`；
  - 按钮正常/悬停/按下；
  - 菜单选中强调色；
  - 状态栏背景。
- ID 选择器优先级高于控件内联的 `QLabel` 元素选择器，因此主题色会覆盖 `.ui` 中的默认背景。
- 主题名按当前语言、简繁备援语言、系统语言、英语、主题键回退。

### 15.2 语言

- `config/language.toml` 的 `preferred` 是首次启动首选；旧 `app.language` 仅作为后备。
- `LanguageManager.ENGLISH` 是内建兜底包；语言文件缺失时仍可用英语。
- 翻译键缺失时先找简体/繁体对方，再回退到 `ENGLISH`，最后回退键名。
- 缺少整个简体或繁体语言包时，用另一方合成该语言包。
- `{count}`、`{name}` 等占位符必须保留；格式化失败时返回原文。
- 切换语言立即刷新菜单、按钮、占位文案和状态栏，不清除当前结果。

## 16. UI 与菜单

- 主窗口：`ui/Main.ui` → `lib/ui_main.py`。
- 页面：
  - `ui/WidgetMulti.ui` → 多抽；
  - `ui/WidgetLift.ui` → 减量抽；
  - `ui/WidgetScrollMulti.ui` → 滚动多抽；
  - `ui/WidgetScrollLift.ui` → 滚动减量抽（比滚动多抽多一个“重置”按钮）。
- 四个数量页面在数量列右侧各有一个纵向 `QSlider`，范围 `1..len(names)`；`_prepare_quantity_slider()` 安装触控过滤器，`_set_quantity()` 统一同步数值、标签、滑条和滚动控制器。
- `_prepare_quantity_layout()` 把“增加/数量/减少”设为固定高度并在上下插入弹性空白，输出框扩张时这组控件保持紧凑并居中，不随输出框拉伸；纵向滑条仍随输出框高度伸展。
- 文本窗口：`ui/TextViewer.ui` → `lib/ui_textviewer.py`；检查更新窗口：`ui/Update.ui` → `lib/ui_update.py`。
- 模式菜单顺序：单抽、多抽、减量抽、分隔线、滚动单抽、滚动多抽、滚动减量抽。
- 关于菜单：帮助、程序日志、检查更新、日志等级、分隔线、许可证、项目仓库、反馈。
- 仓库/反馈地址硬编码在 `main.py`：
  - `REPOSITORY_URL`
  - `FEEDBACK_URL`
- 配置文件中不再提供这两个网址。
- 模式 QAction 未归入 `QActionGroup`，可能出现多个勾选态；程序以当前页面/`current_mode` 为准。

## 17. 构建与发布

1. 用 `pyside6-uic` 遍历编译全部 `ui/*.ui`，文件名小写后输出为 `lib/ui_<name>.py`；新增 `.ui` 无需修改构建脚本。
2. Nuitka 打包时包含：
   - `ui/randname1.png`
   - `ui/randname-start.png`
   - `.config.default.toml`
   - `.name.default.toml`
   - `config/`
   - `doc/`
3. 旧文件 `WidgetScrollSingle.ui`、`ui_widgetscrollsingle.py`、`ScrollSingle.py`、`randname-start_v3.6.png`、`randname-start_v3.7.png` 已删除。
4. 版本号在 `lib/version.py`；提交信息使用 `3.10.1[upgrade]_...` 触发发布流程。检查更新使用 QtNetwork，构建时不再排除 `PySide6.QtNetwork`。
5. CI 在提交信息含 `[upgrade]` 时构建 Linux/Windows 包并创建 Release。
6. GitHub Actions 直接调用 `script/build.sh`（Linux）与 `script/build.bat`（Windows），不再重复打包命令；`build.bat` 在 `CI` 环境不暂停，手动执行仍会暂停。

## 18. 隐藏机制与边界

### 18.1 输出与窗口

- 输出框的 `Ignored` 尺寸策略是防止窗口被长文本撑大的关键；不要改回默认 `Expanding`。
- `QLabel.setMinimumSize(0, 0)` 与手动分行共同保证布局不传播巨大最小尺寸。
- 滚动模式字号在每轮开始时锁定，避免 tick 过程中字号上下跳动。
- 用户拉伸窗口后，输出框会按新尺寸重新排版；窗口尺寸本身不会被内容修改。
- 极端长姓名在最小字号下可能仍超宽，此时允许字符间换行；不要假设一定能完整单行显示。

### 18.2 滚动

- ScrollMulti 的 `pool` 是本轮共享池，`start()` 时从完整名单重建。
- 快速点击“停止”可能发生在两个 tick 之间；`stop_next()` 会检查当前键是否仍可用，必要时从剩余池补抽。
- 每次停止后重建所有 active reel 的顺序，保证不会再次落到已固定名字。
- `quantity.total` 是完整名单人数，不是本轮实际抽取数；实际抽取数看 `quantity.selected`。
- ScrollLift 的 `lift_pool` 跨轮保留；`quantity.wasted` 表示此前已经减量掉的人数。
- ScrollLift 剩余池为空时不会自动重置，必须点“重置”。
- 导入记忆恢复 ScrollLift 时会恢复 `Liftdict`，因此可以继续上一轮的剩余名单。

### 18.3 减量抽

- `_set_quantity`（原 `_adjust_quantity`）的上限是完整名单长度，不是剩余长度；剩余不足时点“抽取”会走 `outdict={}` 分支显示“暂无结果”，需要手动调小数量或重置。
- `Lift` 结果的 `quantity.Lift` 是“本轮之后剩余人数”，不是“已减量数”。
- 导入历史记忆不会恢复 `lift_current_dict`；减量抽剩余状态只能通过当前会话继续。

### 18.4 记忆

- 记忆文件只保存 `last_results`；旧的 `preferences`、`loaded_config` 读取时会被丢弃。
- 导入记忆不会写入 `config/`，不会改变名单或当前界面状态。
- 记忆文件损坏时回退为只含 `last_results` 的默认结构，不阻止程序启动。
- `save_memory()` 原子替换；不要在别处直接 `write_text()` 写 `memory.json`。
- 旧版 `ScrollSingle` 记忆条目会被忽略；旧版 `scrollsingle` 小写键也不再生效。

### 18.5 日志与查看器

- 日志文件固定为 `doc/log.log`；程序日志窗口显示当前会话内存中的全部等级记录。
- 日志查看器是非模态的，关闭主窗口时会一并关闭。
- 文件被删除后查看器显示“暂无日志”，并继续监听父目录；文件重新创建后自动恢复。
- 触屏拖动依赖 `QScroller`；Windows/Linux 的触摸板/触屏行为可能不同，需要实机验证。

### 18.6 安全与隐私

- 程序只会在用户主动检查更新或点击“项目仓库”“反馈”时访问网络。
- 没有密钥、令牌、遥测或自动上传。
- `config/` 全程只读；程序只写固定的 `doc/memory.json` 和 `doc/log.log`。
- `doc/memory.json`、`doc/log.log` 已加入 `.gitignore`。

### 18.7 编码与格式

- 所有文本文件使用 UTF-8 + LF。
- TOML 由 `tomllib` 直接解析，不要使用 BOM。
- 记忆 JSON 使用 `ensure_ascii=False`，中文原样保存。
- 新代码文件包含 GPL 标识；配置/文档包含版权与许可说明。

## 19. 测试

- `script/test_output_fit.py`：非滚动单行/多行/缩字号；滚动固定格子、位置稳定、超长姓名重排、重置布局。
- `script/test_memory.py`：只保留结果、旧偏好丢弃、导入/导出结果。
- `script/test_scroll_lift.py`：剩余池、逐个停止、重置、数量越界。
- `script/test_config.py`：新旧配置键兼容、非法值回退、启动画面等待时间、版本号字号换算、最大化模式与数量夹紧。
- `script/test_update.py`：版本号解析与新版本比较。
- 运行：`QT_QPA_PLATFORM=offscreen python -m unittest discover -s script -p 'test_*.py'`。

## 20. 版本

当前版本：**3.13.6**。

3.8.x 主要变化：

- 修复滚动多抽窗口闪动；
- 修复导入记忆撑宽窗口和打印字典内容；
- 输出框全模式自适应；
- 窗口可拉伸，但每次启动使用配置尺寸；
- 状态栏信息扩展；
- 单抽/滚动单抽别名；
- 新增滚动减量抽；
- 实时只读文本查看器；
- 启动画面新图与动态版本号；
- 配置注释与精简；
- 业务逻辑文档多语言化；
- 启动画面版本号按图片宽度三分之一自动缩放并固定纯白。

## 21. 3.8.1 增补

- `OutputView` 尺寸策略从 `Ignored` 改为 `Expanding`，并保留 `.ui` 中 160 的水平 stretch；否则 `QGridLayout` 会把宽度分给左右 spacer，输出框只剩几十像素。
- `OutputView` 始终保持 `wordWrap = True`。手动分行仍由 `pack_names()` 完成；`wordWrap` 只用于降低 `QLabel.minimumSizeHint()`，避免长姓名撑大窗口。
- 状态栏改为一个占满宽度的 `QWidget` 容器，内部用 `QHBoxLayout` 左对齐临时消息和全部信息标签；不再使用 `QStatusBar.showMessage()`，避免普通 widget 被临时消息隐藏。
- 临时消息通过 `_show_status_message()` 写入 `status_message_label`；“刷新程序状态”保存/恢复的也是该标签文本。
- “关于 > 反馈”改为二级菜单：
  - `GitHub Issues`：打开 `https://github.com/HQZ-OhNone/randname/issues`；
  - `Email`：调用系统邮件客户端向 `ohnone_hqz@outlook.com` 发送邮件；
  - 邮件客户端无法唤起时，弹出信息框显示邮箱地址。
- 新增常量 `EMAIL_ADDRESS`；与仓库/反馈网址一样硬编码在 `main.py`。
- 版本号更新为 `3.8.1`。

## 22. 3.8.2 增补

- 启动画面 `mode = 1` 时不再提前显示主窗口；`reveal_window()` 在剩余时间到后才 `window.show()` 并关闭启动画面，修复 Wayland 下启动画面被主窗口完全遮住、“一闪而过”的问题。
- 新增 `_splash_wait_ms()` 计算启动画面剩余显示时间；`mode = 0` 和其他模式返回 0，保持“就绪即关闭”。
- 启动时语言回到 `language.toml` 的 `preferred`，模式回到 `[app].default_mode`，数量从 1 开始。
- 版本号更新为 `3.8.2`。

## 23. 3.8.3 增补

- `_draw_splash_version()` 改为按图片宽度自动缩放：用 100px 探针字体测量 `v3.8.3` 的宽度，再按目标宽度（图片宽度的三分之一）反推实际像素字号；`_splash_version_pixel_size()` 负责换算，非法输入回退为 1px。
- 字号严格随启动画面缩放比例变化，不再读取固定字号，也没有最小字号跳变。
- 版本号文字固定为纯白色 `#FFFFFF`；保留黑色半透明阴影以增强对比度。
- 移除 `[splash].version_font_size` 和 `[splash].version_color`；旧配置中的这两个键会被忽略。
- 边距与阴影偏移按图片尺寸等比缩放，避免不同分辨率下位置偏移。
- 版本号更新为 `3.8.3`。

## 24. 3.8.4 增补

- 删除记忆配置功能：启动时不再读取主题、名单、日志等级、模式、语言、数量或窗口尺寸偏好。
- 主题取 `theme.toml` 的 `default`；语言取 `language.toml` 的 `preferred`；名单、模式、日志等级与窗口尺寸取 `config.toml`；数量固定从 1 开始。
- 移除 `[app].remember_preferences`、`[window].remember_size`，并删除窗口尺寸防抖保存、关闭保存和启动恢复。
- 记忆文件只保留 `last_results`；旧文件中的 `preferences`、`loaded_config` 在读取/导入时被忽略，导出文件也不再包含它们。
- `lib/OutputView.py` 新增 `SlotOutputView`、`_SlotGrid` 与 `choose_slot_layout()`。
- ScrollMulti 与 ScrollLift 改用固定格子；第一次抽取确定位置，滚动时只更新文字，超长姓名触发重排并重新锁定。
- 下一轮抽取、更改数量、重置或导入结果时清除布局锁定。
- 新增固定格子布局、位置稳定、超长姓名重排与记忆导出导入测试。
- 版本号更新为 `3.8.4`。

## 25. 3.9.1 增补

- 输出框 `.ui` 字号由 30 调整为 33，并重新生成 4 个 `lib/ui_*.py`。
- `[ui].display_font_size` 同步改为 33，`BUILTIN_CONFIG` 与 `OutputView` 的 fallback 也改为 33，确保执行时实际生效。
- `tests/` 加入 `.gitignore`，并从新提交取消追踪；本机测试文件保留，历史提交不变。
- 版本号更新为 `3.9.1`。

## 26. 3.9.3 增补

- 检查更新仅在检测到新版本时启用“更新”；新增“手动查询”打开 Releases 页面。
- `[update].timeout_ms`（默认 15000）控制 GitHub 请求超时；修正屏幕与 `QByteArray` 类型问题。
- 姓名排版紧凑化；大屏下滚动格子按内容收拢并居中。
- 删除 `[assets]`、`[paths]`，资源与文档路径固定于代码。
- 日志等级只过滤文件输出；程序日志窗口显示当前会话全部等级并高亮。
- 模式名称与标识符统一为 Multi、ScrollMulti、ScrollSingle、Single、Lift、ScrollLift。
- 版本号更新到 3.9.3。

## 27. 3.9.2 增补

- `[window].size_mode` 新增 `maximum`：`_window_is_maximized()` 判断后跳过尺寸计算，只设最小尺寸；`reveal_window()` 调用 `showMaximized()`。刷新配置时可见窗口会立即最大化。
- 四个模式页在数量列右侧新增纵向 `QSlider`；`_prepare_quantity_slider()` 安装 `_QuantitySliderTouchFilter`，把触点纵向位置换算成数值，支持触控拖动。
- `_set_quantity()` 统一更新数量值、标签、滑条范围和滚动控制器；`_refresh_quantity_ranges()` 在切换名单或刷新配置时夹紧并同步四个模式。
- 新增 `lib/UpdateDialog.py`：用 `QNetworkAccessManager` 异步请求 GitHub Releases，`parse_version()`/`is_newer_version()` 比较版本；关闭窗口会中止未完成请求。
- 新增 `ui/Update.ui` 与 `ui/TextViewer.ui`，文本查看器改用 `.ui`；构建脚本与 CI 遍历全部 `ui/*.ui`。
- 检查更新使用 QtNetwork，三个构建配置均移除 `--nofollow-import-to=PySide6.QtNetwork`。
- 三语新增 `action.check_update`、`update.*` 文案；帮助、README、历史记录同步到 3.9.2。
- 新增最大化模式、数量夹紧、版本比较测试。

## 28. 3.9.4 增补

- `UpdateDialog` 改用 `QJsonDocument.fromJson()`/`toVariant()` 解析 GitHub 响应，消除 `QByteArray.data()` 的 `memoryview.decode` 类型警告。
- 移除 `json`、`re`、`QFont` 与未使用的 `Qt`；`parse_version()` 改为手写数字扫描，字体改用现有 `QFont` 副本。
- 缓存 GitHub API 与 Releases 的 `QUrl`；更新按钮状态、手动查询与超时行为不变。
- 全项目 AST 扫描仅发现并移除上述 `Qt` 未使用 import。
- 版本号更新到 3.9.4。

## 29. 3.10.0 发布说明

- 将 3.9.2–3.9.4 的累积改动合并到 `main`，并以 `3.10.0[upgrade]` 触发 GitHub Actions 发布。
- 本版本包含数量滑条、启动最大化、检查更新、姓名紧凑排版、固定资源路径、全量会话日志高亮与模式名称标准化。
- 版本号更新到 3.10.0。

## 30. 3.10.1 CI 维护

- 上次 3.10.0 打包的 annotations 仅有 Node.js 20 弃用警告与 `ubuntu-latest` 迁移提示。
- 所有官方 action 升级到 node24 版本：checkout v7.0.1、setup-python v7.1.0、cache v6.1.0、upload-artifact v7.0.2、download-artifact v8.0.2、action-gh-release v3.0.3。
- Ubuntu 任务固定为 `ubuntu-24.04`，避开 2026-10 至 2026-11 的 Ubuntu 26.04 迁移。
- 提交信息改由 `COMMIT_MSG` 环境变量传入 shell，避免表达式直接内插造成脚本注入风险。
- `actionlint v1.7.12` 校验通过；版本更新到 3.10.1，提交不带 `[upgrade]`，不触发发布。

## 31. 3.10.2 结构调整

- 构建脚本移至 `script/build.sh` 与 `script/build.bat`，执行时自动切回仓库根目录。
- 6 支单元测试移至 `script/`，运行方式为 `.venv/bin/python -m unittest discover -s script -p 'test_*.py'`；删除无引用的 `tests/config_49/`。
- 新增 `doc/project-manifest.json` 作为机器可读索引，开发前先查此文件再按需读取。
- 新增 `script/last-history-reader.sh`，历史摘要只写入 `/tmp`；`doc/releasenote.md` 仅供 CI 与发布流程读取。
- GitHub Release 的正文改为从 `doc/releasenote.md` 截取对应版本段落，缺少时使用后备说明。
- 版本更新为 3.10.2。

## 32. 3.10.3 补充

- 主题可选 `[themes.<键名>.background]`：`BackgroundWidget` 在中央内容区自绘背景，支持 `cover`、`contain`、`center`、`tile`；`blur_direction` 支持 `uniform`、`horizontal`、`vertical`、`diagonal`、`center-out`、`out-center`。未写 `blur_radius` 时默认 24，整张均匀模糊。相对 `image` 路径以 `ui/` 为基准。
- 默认主题 `randname-dark` 没有 background 表，外观不变；新增 `randname-bg-light` 示例主题使用 `ui/randname-start.png`。
- 背景图只覆盖中央内容区；菜单栏与状态栏保持主题底色，并由背景图层在上下边缘绘制渐变阴影。
- 固定尺寸模式若宽或高大于可用屏幕，`_fixed_size_exceeds_screen()` 会让窗口临时最大化；不改写配置文件，还原时使用不超出屏幕的尺寸。
- “文件 > 初始化”调用 `StateManager.reset_memory()`，四模式数量回到 1、清除结果与滚动池，并清理 Qt pixmap 缓存；不清除日志，初始化动作写入 `initialize` 日志。
- 修复多抽与减量抽滑条：`_prepare_quantity_slider()` 原本传入小写 `"multi"`／`"lift"`，与 `_set_quantity()` 的标准模式常量不符，导致拖动无效。
- Windows 标题栏由 `WindowTheme.apply_titlebar()` 通过 DWM 设置；Win11 使用 caption/text/border color，Win10 回退 immersive dark mode，非 Windows 直接跳过。
- `randname-start.png` 原本就是启动画面资源，背景功能直接重用，不再生成额外图片。测试总数 54。
- 版本更新为 3.10.3。

## 33. 3.11.0 背景资源整理

- 移除 `ui/background-example.png` 与 `script/make_background_example.py`；`randname-bg-light` 直接使用既有的 `ui/randname-start.png`。
- `randname-start.png` 原本已由构建脚本与 CI 打包，移除重复资源后不再需要额外的 data-file 条目。
- Release 流程维持从 `doc/releasenote.md` 截取版本段落，并在 body 末尾保留 `Built from commit: ...`。
- 版本更新为 3.11.0。

## 34. 3.11.1 界面改版

- 「主题」菜单改为深色/浅色两列：`ThemeManager.is_light_theme()` 依 `colors.background` 亮度分类，`_build_theme_menu()` 用 `QWidgetAction` + `QToolButton` 呈现，语言切换时重建。
- 删除「中性深色」「中性浅色」两个主题，主题总数由 15 减为 13。
- 全部浅色主题改为带主题色的柔和底色（页面、面板、按钮、边框与强调色同步调整），不再使用接近纯白的背景。
- 输出框颜色改由 `[themes.<键名>.output]` 的 `background`/`foreground`/`border` 控制；移除 `ui/Widget*.ui` 中写死的结果框底色、白字与蓝色边框。深色主题统一取值 `#141414FF`/`#FFFFFFFF`/`#4A90E2FF`，外观与旧版一致；旧 `colors.display_*` 仍作为后备。
- 检查更新窗口的大字改为跟随主题前景色，正文框改用 `panel` 底色与 `border` 边框，不再写死深色样式；正文改为显示最新 Release 说明（查询成功用 API 的 `body`，离线用 `doc/releasenote.md` 的最新版本段落），不再显示 `history.md`。
- `lib/WindowTheme.apply_titlebar()` 设置 DWM 属性后再调用 `SetWindowPos(..., SWP_FRAMECHANGED)` 与 `DwmFlush()` 强制重画标题栏；`_select_theme()` 先上色再刷新背景，并在事件循环空闲时补一次，消除切换主题时标题栏的延迟。
- `[window]` 新增 `fullscreen`：为 true 时启动直接 `showFullScreen()`，优先于 `size_mode`；运行中重载配置关闭该项会先 `showNormal()` 再按尺寸模式重排。
- `OutputView` 与 `SlotOutputView` 新增 `_OutputExpansion`：仅在最小字号仍放不下时，把输出框所在行的 stretch 设为 1 以占用窗口上下空白；`set_message()`、`clear_round()` 或人数减少时恢复。使用重入旗标避免布局递归。
- 版本更新为 3.11.1。


## 35. 3.11.2 启动与更新改进

- 新增单实例保护：同一版本的 randname 只会存在一个窗口；即使把相同版本复制到其他目录，也会连接到同一个窗口。不同版本可同时运行。
- 检查更新同时向 GitHub 直连与 `[update].mirror_prefixes` 镜像发起请求，首个有效响应即采用；全部失败才显示失败并记录各通道错误。
- 更新窗口改用 Markdown 渲染完整的 `doc/releasenote.md`，保留所有 `## vX.Y.Z` 版本标题；查询成功时用线上最新 Release 正文同步对应版本。
- 更新窗口改用逐像素平滑滚动与触屏手势；“更新”按钮打开浏览器失败时不再静默关闭，会留在窗口显示可选中的网址。
- “文件 > 初始化”不再弹窗询问，仍会重置四模式、清空记忆并在状态栏与日志记录。
- 切换模式时先重置目标模式的显示；Multi、ScrollMulti 清空结果与滚动池，Lift、ScrollLift 保留已抽名单与数量。
- 帮助与许可证文件每次打开都回到顶部；程序日志仍自动跟随最新行。
- 简体与繁体语言包互为备援：缺少语言包或单一词条时自动使用另一方，名单与主题名称同样适用。
- 修复名字过多时输出框被误收合、改用最小字号挤压的问题；主题或样式重绘后会重新排版并保持正常格子。
- 版本更新为 3.11.2。

## 36. 3.11.3 启动画面与打包流程

- 启动顺序改为“读取最小配置 → 创建 `QApplication` → 立即显示启动画面 → 单实例检查 → 图标与文件检查 → 加载 `lib` 与 `MainWindow`”，扫描与加载不再挡在首屏之前。
- 新增 `_splash_settings()`：集中解析 `[splash].enabled`/`mode`/`duration_ms`，非整数或布尔值回退 1000，负数夹紧为 0。
- `build.bat` 先安装依赖再编译 UI，加入 `errorlevel` 检查；`CI` 环境不执行 `pause`，手动执行仍会在结束或失败时暂停。
- GitHub Actions 直接调用 `script/build.sh` 与 `script/build.bat`，移除重复的安装、UI 编译与 Nuitka 命令；产物校验、命名、上传与 Release 仍由工作流负责。
- 版本更新为 3.11.3。

## 37. 3.11.4 显示框布局与日志改进

- 输出框垂直尺寸策略由 `Expanding` 改为 `Ignored`：长姓名换行产生的 `minimumSizeHint` 不再撑大窗口或残留旧行高，名字减少后输出框能回到原始高度。
- `_OutputExpansion` 的收合基准高度改为防抖采样，只在未展开、行 stretch 为 0 时记录；收合时主动 `invalidate()` 与 `activate()`，避免过渡尺寸污染基准。
- 扩张策略改为“基准字号放不下时优先扩张，扩张后仍放不下才缩小字号”；`OutputView` 与 `SlotOutputView` 保持一致。
- `choose_slot_layout()` 评分加入“是否真正放得下”的判断；`_needs_expansion()` 遍历所有列数，避免选中放不下的格子后误扩张。
- 滚动模式调整数量时不再立即清除当前结果布局；下一轮 `begin_round()` 统一重建格子，避免已显示结果被拉伸铺满输出框。
- 四个抽取按钮支持滚轮上滑触发一次抽取，下滑保留原行为；连续滚轮按 120 单位累计一格。
- 正常启动在日志开头追加三行空行；重复启动不写空行，只记录一行 `action=startup result=duplicate_instance`。
- 正常操作日志统一为结构化 `StateManager.log`，移除完整结果字典、模式切换调试输出与 `Multi`/`Lift` 的 `print` 调试信息；抽取日志保留数量与详细名单。
- 数量调整日志改为挂起合并：调整时不立即写入，在抽取、切换模式、打开日志等操作时写一行最终值。
- 结构化日志时间精确到毫秒。
- 版本更新为 3.11.4。

## 38. 3.11.5 动态扩张与滚轮加速

- 非滚动输出框不再一遇到基准字号放不下就占满可用高度；`_OutputExpansion.set_target_height()` 按内容所需高度设置可见框最大高度，内容减少时同步收合。
- 滚动输出框同样按基准字号与格子布局计算最小所需高度：12 人只扩张到约 368 px，20 人才继续增加到上限，而不是所有情况都一次占满。
- 输出框所在行仍使用 stretch=1 留出空间，但 QLabel 最大高度决定实际可见背景框；扩张和收合都会主动失效布局。
- 延迟重排定时器改为绑定到输出 QLabel，避免控件销毁后回调已失效的视图。
- 四个抽取按钮的滚轮上滑不再触发点击或开启新一轮；滚动模式运行中上滑只调用 `accelerate()` 额外推进当前轮次，下滑保持原行为。
- 公共多抽/减量抽没有“当前轮次”可加速，滚轮上滑不执行抽取。
- 版本更新为 3.11.5。

## 39. 3.11.6 滚轮触发当前抽取

- 滚动模式运行中，抽取按钮上的滚轮上滑会触发一次按钮动作，即停止下一个滚动姓名；它不会在空闲状态下启动新一轮。
- 空闲时上滑只被过滤器消费，不调用按钮，也不触发“抽取”。
- 下滑保持原行为，不触发抽取。
- Multi/Lift 是同步完成、没有活跃轮次，滚轮上滑仍不执行抽取。
- 版本更新为 3.11.6。

## 40. 3.12.0 数量控件不随输出框拉伸

- 新增 `_prepare_quantity_layout()`：将四个模式页面的“增加/数量/减少”纵向尺寸策略设为 `Fixed`，并在该纵向布局上下插入弹性空白。
- 输出框按内容扩张时，数量按钮和数字标签保持原有高度并在数量列中居中，不再被纵向拉成长条。
- 纵向数量滑条仍随输出框高度伸展，属于预期行为。
- 版本更新为 3.12.0。

## 41. 3.12.1 Linux AppImage 打包

- `script/build.sh` 在 Nuitka standalone 构建完成后，把 `build/main.dist` 或 `build/randname.dist` 组装成 `build/AppDir`，并生成 `AppRun`、`randname.desktop` 与图标。
- 脚本自动下载 `appimagetool` 与 AppImage type2 runtime，输出 `build/randname-<版本>.linux.x64.AppImage`；可用 `APPIMAGETOOL`、`APPIMAGE_RUNTIME` 指定本机已有文件。
- 设置 `SKIP_APPIMAGE=1` 可只保留 Nuitka standalone 目录，适合不需要 AppImage 的本地调试。
- 打包时使用 `appimagetool --appimage-extract-and-run`，构建过程不要求系统安装 FUSE；最终 AppImage 在用户端仍建议有 FUSE，缺少时可加 `--appimage-extract-and-run`。
- CI 同时上传 `tar.zst` 与 AppImage，GitHub Release 一并发布两种 Linux 包。
- 版本更新为 3.12.1。

## 42. 3.12.2 启动分阶段计时

- `main.py` 模块顶部记录 `_START_ANCHOR`（PySide6 导入之前），`main()` 内在 entry/app/splash/precheck/libs/data/window/reveal 里程碑打点；主窗口显示后写一行 `action=startup_timing` 日志（见 §3 第 19 条）。
- `script/test_config.py` 新增 `_startup_summary()` 纯函数单测 3 项。

## 43. 3.12.3 底部模式切换栏

- 主窗口左下角新增 `←`/当前模式/`→` 按钮行，循环切换四个模式页面，模式按钮弹出与菜单栏同源的“模式”菜单（详见 §5.4）。
- `config/language.toml` 三语 pack 各新增 `mode_nav.prev/current/next` 3 个键。
- 新增 `script/test_mode_nav.py`（7 项，离屏 Qt）。

## 44. 3.12.4 双端独立 splash 启动器（实验原型）

- 目标：在 Python/Qt 初始化之前用原生代码显示启动画面，缩短老设备体感启动时间（本机基线：PySide6 导入约 0.1–0.5s、QApplication 约 1s、首次渲染约 1s）。
- `lib/launcher_linux.c`：X11 override-redirect 窗口 + libpng 直贴；`fork`+`execv` 启动同目录 `randname`；就绪信号用管道（子进程继承写端，环境变量 `RANDNAME_READY_FD` 传递 fd）；无 DISPLAY 时降级为透明转发。
- `lib/launcher_win.cpp`：Win32 置顶弹窗 + GDI+ 绘图；`CreateProcessW` 启动同目录 `randname.exe`，注入 `RANDNAME_READY_EVENT` 命名事件；`MsgWaitForMultipleObjects` 等待「事件/子进程退出/用户关闭/60s 超时」。
- Python 侧 `main.py` 新增 `_notify_launcher_ready()`：`reveal_window` 后写管道字节或 `ctypes OpenEventW/SetEvent`；无启动器环境静默跳过。重复实例等提前退出无需通知——启动器同时等待子进程句柄。
- 关闭时序修正：启动器收到就绪信号后立即销毁 splash 窗口，之后仍阻塞等待子进程退出并透传退出码（AppImage FUSE 挂载须保持存活）。
- 构建集成：`script/build.sh` 把 dist 目录定位前移并追加 gcc 编译（缺 gcc/x11/libpng 时跳过）；`script/build.bat` 检测 `cl` 后编译；CI Linux 依赖新增 `libx11-dev`、`libpng-dev`，Windows 新增 `ilammy/msvc-dev-cmd` 步骤。
- 默认入口不变（AppRun/desktop/发布说明仍指向主程序），启动器仅随包分发；已知差异：启动器显示原始 PNG，无 Python 绘制版本号。
- 测试：`script/test_launcher_signal.py`（6 项）；Linux 原型本机编译并通过 XWayland 实测（映射、就绪关闭、退出码透传、无 DISPLAY 降级、真实主程序端到端）；Windows 原型仅源码契约测试，待 CI 编译与真机验证。

## 45. 3.12.5 Linux 启动器白屏修复

- 根因：`XCreateImage` 以 `bitmap_pad=32` 声明却传入 24 位紧凑 RGB 缓冲，Xlib 每像素读 4 字节导致错位；窗口正常映射但图像内容从未正确写入，用户看到纯白占位背景。
- 修复：解码后把 RGB 展开为 32 位 XRGB（小端字节序 B,G,R,0），`bytes_per_line` 改为 `img_w * 4`，并用 `XDestroyImage` 归还缓冲。实验对照：修复前窗口中心采样 `ffffff`，修复后为 PNG 实际中心色 `dea0c8`。
- 回归防护：`LauncherSourceTests.MARKERS_LINUX` 增加 `img_w * 4`、`xrgb` 标记；重新打包后需复测 splash 像素。

## 46. 3.12.6 消除 QSplashScreen 首显 1 秒阻塞

- splash 块细分打点：entry/app 后新增 pixmap_load、pixmap_scale、version_draw、splash_show 四个里程碑。
- 归因（gdb 栈采样）：图片加载+缩放+版本号绘制合计 <30ms；整 1 秒来自 `QSplashScreen::event()` 首次 Show 路径内的同步 `nanosleep`（PySide6 6.11.1，offscreen 与 xcb 一致，每次首显都发生，非一次性初始化；移除事件过滤器、关闭 translucent/stack 属性、子类空 paintEvent 均不消除）。
- 修复：`FastSplashScreen(QSplashScreen)` 覆写 `event()` 直接走 `QWidget.event`。本机实测 splash 出现耗时 1137ms→152ms，主窗口就绪 1200ms→229ms。
- 代价：失去该类特有的激活时隐藏鼠标指针与 `message()` 提示（本项目未使用）。当时以为显示与 `finish()` 不变，实际 3.12.6 引入黑框回归（见 §49），3.12.9 已修复。
- 配置建议（未改动）：`reveal` 剩余 ~2000ms 为 `[splash] mode=1 + duration_ms=2000` 的刻意停留；欲更快可改 `duration_ms=800` 或 `mode=0`。
- 防回归：`test_config.py` 首显断言现为「耗时 <500ms 且 grab() 中心像素等于填充色」双条件（见 §49）。

## 47. 3.12.7 Linux 启动器 Wayland 原生支持

- 动机：KDE/GNOME 等纯 Wayland 会话下 X11 路径依赖 XWayland，且 override-redirect 窗口在部分合成器上不可见；启动器优先走原生 Wayland。
- 协议来源：vendor freedesktop wayland-protocols 1.44 的 `xdg-shell.xml` 到 `script/wayland/`（1415 行，上游版权头原样保留），构建时由 `wayland-scanner` 生成 client-header/private-code，不依赖系统 wayland-protocols 包。
- 实现（`#ifdef HAVE_WAYLAND`）：registry 绑定 compositor(v3)/shm(v1)/xdg_wm_base(v1)/output(v2)；`memfd_create`+mmap 全屏 ARGB8888 缓冲，黑底、PNG 按 ARGB 小端内存序 **B,G,R,A** 转换（曾因按 R,G,B,A 写入导致 R/B 互换，插桩采样 center=ffdea0c8 验证修正）、图大于输出时 2 的幂整数缩小采样居中；xdg ping→pong、toplevel close→退出；主循环 poll(wl fd+ready pipe)+waitpid+60s 超时。
- 关键坑（均已修）：create/commit 后必须显式 `wl_display_flush`，否则收不到首个 configure；compositor 必须 bind v3（set_buffer_scale 是 v3 请求）；首次 configure 前 attach 缓冲是协议错误，须先空 commit 触发 configure，再 ack+set_fullscreen+set_buffer_scale+attach+commit；configure 等待循环后 `wl_display_get_error` 非 0 则回退 X11。
- 选择顺序：`WAYLAND_DISPLAY` 存在→Wayland（失败回退 X11）→ X11 失败→无显示降级转发；`RANDNAME_FORCE_X11=1` 强制 X11 对照。
- 构建集成：`script/build.sh` 检测 `wayland-scanner`+`pkg-config wayland-client` 才带 `-DHAVE_WAYLAND` 编译，缺则仅 X11；CI Linux apt 新增 `libwayland-dev`。
- 验证：插桩采样 + 全量回归（就绪阻塞、快退透传 rc、无显示降级、X11 强制对照、build.sh 同款命令链）全部通过；`test_launcher_signal.py` 新增 xdg-shell.xml 断言与 Wayland markers（131 项）。Wayland 屏上真实显示由用户复测确认。

## 48. 3.12.8 放弃原生 Wayland 并消除双重 splash

- 真机反馈：经启动器 Wayland 路径启动时主题图落在屏幕右下角、正中一块空白/黑色。截屏诊断确认两层原因：
  1. 启动器的 `xdg_toplevel.configure` 处理器忽略合成器下发的尺寸/状态，首个 configure 时 KWin 给的是级联小窗尺寸，代码却贴按 output 预建的全屏大缓冲 → 空白窗；
  2. Wayland 客户端无法自设位置，启动器窗与主程序进程内 splash 窗被级联摆放 → 观感错乱（X11 时代两者自居中重叠，故未暴露）。
- 决策：完全移除原生 Wayland 段（`launcher_linux.c` 三处 `#ifdef HAVE_WAYLAND` 与 `_GNU_SOURCE`、`script/wayland/xdg-shell.xml`、build.sh scanner 生成、CI `libwayland-dev`），统一走 X11 override-redirect；Wayland 桌面经 XWayland 同样工作（KDE 下 `DISPLAY=:0` 自动可用）。`RANDNAME_FORCE_X11` 随之删除。
- 双重 splash 根治：`main.py` 新增 `_launcher_present()`（检测 `RANDNAME_READY_FD`/`RANDNAME_READY_EVENT`），启动器环境下置 `splash_enabled=False`——主程序不再另开进程内 splash，也不再等 `duration_ms`，窗口就绪即显示；原生启动器的秒出 splash 由就绪信号关闭。独立启动（无启动器）行为完全不变。
- 修复回退路径时序缺陷：无显示降级与主循环尾部均改为「先 waitpid 再关管道读端」，避免主程序就绪写入收到 SIGPIPE 被杀导致退出码无法透传。
- 验证：`gcc -O2 -Wall -Wextra` 零警告且无 wayland 依赖；XWayland 实测窗口居中 (460,290)、中心像素 dea0c8；rc=7 透传（含无显示降级）；启动器拉起时 `startup_timing` 无 splash 打点且 reveal≈window，独立启动仍含完整 splash 打点与 2000ms 停留；全量 132 项测试通过。

## 49. 3.12.9 修复 FastSplashScreen 黑框回归

- 现象：经 `randname`/AppImage 直接启动时 splash 呈黑框（3.12.6 起存在；启动器为原生 C/X11 不受影响）。
- 根因：覆写 `event()` 后，继承的 `QSplashScreen.paintEvent` 不再被触发（实测调用 0 次），窗口只画背景色；pixmap 数据本身完好。当时仅验证计时、且 XWayland 下 winId 抓屏对任何窗口恒黑（连 QLabel 对照也黑），掩盖了问题。
- 修复：`FastSplashScreen` 同时覆写 `paintEvent()`，`QPainter.drawPixmap(self.rect(), self.pixmap())` 手动绘制（pixmap 已含配置缩放与版本号）。实测 xcb 23ms、offscreen 5ms，grab 中心 = PNG 中心色 dea0c8。
- 防回归：`test_fast_splash_show_no_one_second_block` 升级为计时+像素双断言（纯色 pixmap 的 `grab()` 中心必须等于填充色）；反向验证旧实现会失败。
- 平台注意：offscreen 下黑框采样值为 #efefef、xcb 下为背景主题色 #202326，断言用「不等于填充色」不受平台底色影响。
- Windows 端同次审查（本机无法编译，静态复审）发现**严重缺陷**：`build_env_block` 把新增条目写在环境块结束符（空串）之后，子进程解析不到 `RANDNAME_READY_EVENT` → 就绪通知失效，splash 会滞留到主程序退出。改用 `SetEnvironmentVariableW` + `CreateProcessW(NULL 环境)` 继承传递；另移除未用变量、加大路径缓冲、去掉不需要的 ole32.lib。`test_launcher_signal.py` 增加 `SetEnvironmentVariableW` 正向与 `GetEnvironmentStringsW`/`CREATE_UNICODE_ENVIRONMENT` 负向守卫。

## 50. 3.13.0 发布说明

- 本版汇总 3.12.1–3.12.9 全部变更：Linux AppImage 打包、启动分阶段计时日志、主窗口左下角模式切换按钮栏、双端独立 splash 启动器（实验性，默认入口不变）、进程内 splash 首显提速与黑框修复、启动器双重 splash 抑制与 X11/XWayland 回退、Windows 启动器环境块修复。
- 独立启动器方案：Linux 为 X11 override-redirect + libpng（Wayland 桌面经 XWayland），Windows 为 Win32+GDI+；原生 Wayland 尝试因多窗级联/定位限制于 3.12.8 放弃。
- 已知边界：启动器显示原始 PNG（无 Python 绘制版本号）；Windows 启动器需在 CI/真机验证杀软行为；`[splash].duration_ms` 刻意停留仍计入 reveal。

## 51. 3.13.1 Windows 构建脚本修复

- v3.13.0 的 Windows 产物缺少 `randname launcher.exe`：CI 日志显示 build.bat 在 Nuitka 成功后即结束，连尾部 `echo 構建完成` 都未执行。根因判定为批处理文件纯 LF 行尾叠加括号块/标签新写法导致 cmd 提前终止（旧版纯 LF 但尾部仅简单单行语法，故历史构建无恙）。
- 修复：`script/build.bat` 全文转 CRLF；启动器段重写为单行 `if`+`goto` 风格（`:launcher_no_msvc`/`:launcher_fail`/`:launcher_done`），不再使用括号块。Windows 启动器编译结果需下一次 CI 日志确认。

## 52. 3.13.2 Windows CI 启动器编译兜底

- 3.13.1（CRLF + 无括号块）后 CI 仍复现同一现象：build.bat 日志止于 Nuitka `Successfully created`，启动器段无任何输出且产物无 `randname launcher.exe`；步骤间无报错、job 成功。行尾/括号块假说被证伪，原因未定位（Windows 环境无法本机复现）。
- 兜底：workflow 在 `Build with script\build.bat` 后新增独立 pwsh 步骤「Build splash launcher (experimental)」，自行定位 dist 目录、检测 `cl.exe`、直接 `cmd /c cl ...` 编译，失败仅警告并清理残留，不阻断发布。
- 诊断：build.bat 在 Nuitka 返回后加 `echo [build.bat] Nuitka returned errorlevel=%errorlevel%`，用于下次 CI 判断批处理是否继续执行。
- build.bat 内的启动器段保留：本机构建（用户直接跑 bat）仍可产出启动器；CI 两处都编译时后者幂等覆盖。

## 53. 3.13.3 Windows 启动器编译根因修复

- 3.13.2 的 pwsh 独立步骤首次拿到 cl 真实输出：`launcher_win.c` 以 C 模式编译，`gdiplus.h`（含 `Image::FromFile`、`new/delete`、`using namespace Gdiplus`）报大量 C2223/C2061 语法错误 → 启动器仍未产出。**根因：GDI+ 头是 C++ 接口，`.c` 扩展名让 cl 按 C 编译**。
- 修复：文件重命名 `script/launcher_win.c` → `launcher_win.cpp`（cl 依扩展名自动 C++）；workflow 步骤、build.bat、测试与 manifest 引用同步；编译参数补 `/DUNICODE /D_UNICODE` 消除宽字符警告。
- 附带结论：3.13.1/3.13.2 期间「bat 在 Nuitka 后断流」的疑惑仍在（诊断行 `[build.bat] Nuitka returned errorlevel=` 是否出现待下次日志确认），但 CI 启动器已不依赖 bat——pwsh 步骤为准，bat 段仅服务本机手动构建。

## 54. 3.13.4 启动器图标与源码迁入 lib

- 目录整理：启动器源码由 `script/` 迁入 `lib/`（`lib/launcher_linux.c`、`lib/launcher_win.cpp`、新增 `lib/launcher_win.rc`）；`script/` 只保留与程序功能无关的测试与编译脚本，构建脚本/CI/测试/manifest 引用同步更新。
- Windows 图标：`lib/launcher_win.rc` 将 `ui/randname1.ico` 嵌入为资源 ID 1（`IDI_LAUNCHER_ICON`），`rc.exe` 在 `cl` 之前编译（build.bat 与 CI pwsh 步骤）；`launcher_win.cpp` 设定 `WNDCLASSW.hIcon/hIconSm` 并在建窗后 `WM_SETICON`，exe 文件图标与窗口/工作列图标统一为 randname1。
- Linux 图标：`launcher_linux.c` 的 PNG 载入改为 32 位 RGBA（无 alpha 时补不透明），以 `XChangeProperty` 设置 `_NET_WM_ICON`，来源 `ui/randname1.png`（套件已含），缺图静默跳过。
- GitHub Release 整理（非代码）：每个次版本线仅保留最新 Release（13 个），其余 13 个删除但保留 git tag；各次版本线被删版本的 release note 合并入保留版本正文。

## 55. 3.13.5 Windows 启动器窗口类修复

- v3.13.4 的 Windows CI 暴露编译错误：`WNDCLASSW` 结构没有 `hIconSm` 成员（该成员属于 `WNDCLASSEXW`），`launcher_win.cpp` 首次真实 C++ 编译失败、启动器仍走了 warn 分支。
- 修复：改用 `WNDCLASSEXW`（设 `cbSize`）+ `RegisterClassExW`，保留 `hIcon/hIconSm` 与 `WM_SETICON`；`test_launcher_signal.py` 增加 `WNDCLASSEXW`/`RegisterClassExW` 契约守卫。
- 3.13.4 的小版本发布因 Windows 启动器缺失将由 3.13.5 取代（发布正文合并 3.13.4 + 3.13.5 说明）。

## 56. 3.13.6 退出按钮、启动器尺寸读取与发布命名调整

- 主視窗右下角新增「退出」按钮：加入模式切换同一底栏布局（stretch 之后），点击触发 `action_exit`（与菜单栏同源），文字/tooltip 随语言切换；底栏模式切换与退出按钮字号上限由 14 调到 15（大一个字号），随 `_apply_ui_config` 套用。
- Launcher 尺寸统一：`lib/launcher_linux.c` 与 `lib/launcher_win.cpp` 现在读取同目录 `config/config.toml` 的 `[splash]`（`size_mode`/`screen_ratio`/`aspect_ratio`/`width`/`height`；缺档回退 `.config.default.toml`，解析失败保留默认值），与 main.py `_configured_size` 同语义计算显示尺寸并按原图比例适配；任意一边上限 `LAUNCHER_MAX_EDGE` = 500px（并保留屏幕 9/10 限制）。Linux 端新增双线性 `scale_rgba()` 缩放后贴图，Windows 由 GDI+ `DrawImage` 缩放。实测读档+解析耗时约 0.06ms，可忽略。
- Windows 启动器文件名改为 `randname launcher.exe`（空格，去连字符），同步 build.bat、CI pwsh、测试、manifest 与文档；Linux 仍为 `randname-launcher`。
- Release 产物命名：Windows 为 `randname-x.x.x.win.x64.7z`；Linux 为 `randname-x.x.x.linux.x64.tar.zst`（改用 `tar --zstd`）与 `randname-x.x.x.linux.x64.AppImage`；同步 workflow、build.sh AppImage 输出名、README 与 manifest。
- 版本更新为 3.13.6。
