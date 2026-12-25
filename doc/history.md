# 变更历史 / Change History

Copyright (C) 2026 HQZ-OhNone <ohnone_hqz@outlook.com>

This program is free software: you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later
version. This program is distributed in the hope that it will be useful, but
WITHOUT ANY WARRANTY; see the GNU General Public License for more details.

本文件按会话追加记录：已完成任务、发现但未解决的问题、验证结果。
This file is appended per session: completed work, unresolved findings, and
verification results.

## 2026-12-26 / 3.13.6

### 已完成 / Completed

- 主視窗右下角新增退出按鈕：與模式切換同一底欄佈局（stretch 後），點擊觸發 `action_exit`，文字/tooltip 隨語言；底欄模式切換與退出按鈕字號上限 14→15。
- Launcher 讀取 `config/config.toml` 的 `[splash]`（缺失回退 `.config.default.toml`，解析失敗用預設），與 main.py `_configured_size` 同語義，等比適配原圖並將任一邊上限設為 `LAUNCHER_MAX_EDGE` = 500px（螢幕 9/10 保護保留）；Linux 新增雙線性 `scale_rgba()` 縮放，Windows 由 GDI+ 縮放。
- Windows 啟動器檔名改為 `randname launcher.exe`（空格，去連字號），同步 build.bat、CI、測試、manifest、README。
- Release 產物命名調整：Windows `randname-x.x.x.win.x64.7z`；Linux `randname-x.x.x.linux.x64.tar.zst`（`tar --zstd`）與 `randname-x.x.x.linux.x64.AppImage`；workflow / build.sh / README / manifest 同步。
- 版本 3.13.6，三份 logic 追加 §56 並更新 §20；history 記錄。

### 發現但未解決 / Found but unresolved

- 本次未 push 亦未發版（依用戶指示）；Windows 端新解析邏輯與含空格檔名待下次 CI 驗證；Linux 縮放效果待真機目測。
- 歷史 §55 中原誤標 3.13.5 的內容已修正回 3.13.5。

### 驗證 / Verification

- 全量單測（含新增退出按鈕測試與 launcher 契約標記）待執行結果。
- `gcc -O2 -Wall -Wextra lib/launcher_linux.c -lX11 -lpng` 編譯通過。

### English summary

- Added the bottom-right Exit button (same bottom bar as mode nav, triggers action_exit, localized) and raised the bottom-bar font cap from 14 to 15. Launchers now read [splash] sizing from config/config.toml (fallback defaults) and cap either edge at 500px, with Linux bilinear scaling. Windows launcher renamed to "randname launcher.exe". Release assets renamed to win.x64.7z, linux.x64.tar.zst (tar --zstd), and linux.x64.AppImage. Version 3.13.6, not pushed.

## 2026-12-25 / 3.13.5

### 已完成 / Completed

- v3.13.4 发布后核验发现 Windows CI 编译失败：`WNDCLASSW` 无 `hIconSm` 成员（属于 `WNDCLASSEXW`），`lib/launcher_win.cpp` 报 C2039/C2660，启动器未进入 7z（又走 warn 分支）。
- 修复：改用 `WNDCLASSEXW`（设 `cbSize`）+ `RegisterClassExW`，保留 `hIcon/hIconSm` 与 `WM_SETICON`；测试增加 `WNDCLASSEXW`/`RegisterClassExW` 契约守卫。
- 版本 3.13.5，manifest/README/三份 logic §20+§55/releasenote 双语段/history 同步；3.13.5 发布正文合并 3.13.4 + 3.13.5 范围。
- `~/.gitconfig` 的 `format = gpg` 已修为 `format = openpgp`，备份验证后删除。

### 发现但未解决 / Found but unresolved

- Windows 端改用 `WNDCLASSEXW` 后能否编译成功与图标是否生效待本次 CI/真机确认。
- v3.13.4 的 Release 待 3.13.5 成功后清理（保持 3.13.x 仅留最新）。

### 验证 / Verification

- 133 项单测通过；manifest JSON 解析通过。

### English summary

- v3.13.4's Windows CI failed because WNDCLASSW has no hIconSm (use WNDCLASSEXW); fixed launcher_win.cpp to WNDCLASSEXW+RegisterClassExW, added contract guards, bumped to 3.13.5 and combined 3.13.4+3.13.5 release notes. Fixed ~/.gitconfig gpg.format to openpgp and removed the backup after verifying.

## 2026-12-21 / 3.13.4

### 已完成 / Completed

- 启动器源码迁入 `lib/`：`git mv script/launcher_win.cpp lib/launcher_win.cpp`、`git mv script/launcher_linux.c lib/launcher_linux.c`，新增 `lib/launcher_win.rc`；`script/` 只留构建/测试脚本。同步 build.sh、build.bat、CI pwsh 步骤、`test_launcher_signal.py`（改读 `lib/`）、manifest 与三份 logic。
- Windows 启动器图标（randname1）：`.rc` 嵌入 `ui/randname1.ico` 为资源 ID 1，build.bat 与 CI 步骤先跑 `rc /nologo /I . /fo ... lib\\launcher_win.rc` 再把 `.res` 交给 `cl`；`launcher_win.cpp` 设 `WNDCLASSW.hIcon/hIconSm` 与 `WM_SETICON`。
- Linux 启动器图标（randname1）：`launcher_linux.c` PNG 加载改 RGBA，新增 `set_window_icon()` 以 `XChangeProperty` 设 `_NET_WM_ICON`（来源 `ui/randname1.png`，缺失静默跳过）。
- GitHub Release 整理：每个次版本线保留最新版（共 13 个 Release），删除 13 个多余 Release（保留 git tag）；被删版本的 release note 按版本顺序合并入保留版正文（3.13.3/3.11.2/3.9.1/3.6.2/3.4.4/3.3.1/3.1.7）。清理前正文已备份至 `/tmp/opencode/releases_backup/`。
- 版本升至 3.13.4，README/manifest/三份 logic §20+§54 同步。

### 发现但未解决 / Found but unresolved

- Windows `.rc` 嵌入与 `WM_SETICON` 尚未在 CI / 真机验证（本机无 MSVC/rc），需下次 Windows 构建确认 `randname-launcher.exe` 图标正常。
- Linux 启动器本机仅验证 `gcc -Wall -Wextra` 编译通过，无 Xvfb 未跑运行时 `_NET_WM_ICON` 目测。
- 按新规则本次提交改用专属 ssh key 签名，未 push。

### 验证 / Verification

- 全量单测 133 项通过（`test_launcher_signal.py` 新增 rc 契约与图标标记守卫）。
- `gcc -O2 -Wall -Wextra lib/launcher_linux.c -lX11 -lpng` 编译通过；build.bat 保持纯 CRLF（86 行）；manifest JSON 解析通过。
- Release 列表确认 13 个、均保留 tag，v3.13.3 正文含 4 个次版本段落。

### English summary

- Moved the launcher sources into `lib/` (win cpp + new rc, linux c), leaving script/ for build/test scripts; updated build scripts, CI, tests, manifest and logic docs. Added the randname1 icon to both launchers: Windows embeds ui/randname1.ico via rc.exe + WNDCLASS/SETICON; Linux sets `_NET_WM_ICON` from ui/randname1.png (RGBA loader). Consolidated GitHub Releases: one latest per minor line (13 kept), 13 deleted with tags preserved, sub-version notes merged into the kept bodies after backup. Version 3.13.4; 133 tests pass; committed with the dedicated SSH key and not pushed.

## 2026-12-20 / 3.13.3

### 已完成 / Completed

- 定位并修复 Windows 启动器在 CI 始终编译失败的真实根因：`launcher_win.c` 使用 GDI+ 的 C++ 接口（`Image::FromFile`、`new/delete`、`using namespace Gdiplus`），但 `.c` 扩展名使 MSVC `cl` 按 C 语言编译，`gdiplus.h` 直接报大量 C2223/C2061/C2059 语法错误 → 启动器步骤走「失败仅警告」分支，产物无 `randname-launcher.exe`。（v3.13.0–3.13.2 三次排查的 bat 行尾/括号块假说均非本因，pwsh 独立步骤的 cl 输出才暴露真相。）
- 修复：`git mv script/launcher_win.c script/launcher_win.cpp`（cl 依 `.cpp` 自动按 C++ 编译）；同步更新 build.bat、workflow 独立步骤、`test_launcher_signal.py`、project-manifest、三份 logic 中的文件名与编译命令引用；编译参数补 `/DUNICODE /D_UNICODE` 消除宽字符告警。
- 头注释加「文件是 C++，勿改回 .c」警示；三份 logic 追加 §53；releasenote 置顶 v3.13.3 段；README/版本/manifest → 3.13.3。

### 发现但未解决 / Found but unresolved

- build.bat 在 CI runner 上于 Nuitka 成功后静默停止执行的确切原因仍未定位（本机无 Windows 复现）；但 CI 启动器已不依赖 bat——pwsh 独立步骤为准，bat 启动器段仅服务本机手动构建。诊断行 `[build.bat] Nuitka returned errorlevel=` 留待观察。
- 本次为 `.cpp` 改名的首次 CI 编译，`randname-launcher.exe` 是否成功进入 7z 待运行结果确认；Windows 启动器运行时行为（事件通知、GDI+ 绘制、杀软）仍待真机验证。

### 验证 / Verification

- 全量单测 132 项通过（含更新后的 launcher 源码契约测试）。
- manifest JSON 解析通过；build.bat 保持纯 CRLF。
- 源码为改名 + 参数增补，Linux 产物不受影响。

### English summary

- Root-caused why the Windows launcher never shipped: `launcher_win.c` uses GDI+'s C++ API, but the `.c` extension forced MSVC to compile it as C, producing cascading gdiplus.h syntax errors that the warn-only step swallowed. Renamed to `launcher_win.cpp` (cl compiles it as C++), updated all references, and added `/DUNICODE /D_UNICODE`. The earlier batch-file line-ending hypotheses were not the cause. Version 3.13.3; awaiting CI to confirm the launcher lands in the 7z.

## 2026-12-20 / 3.13.2

### 已完成 / Completed

- 3.13.1 发布后核验：v3.13.1 的 windows.7z 仍无 `randname-launcher.exe`；CI 日志确认 build.bat 依旧止于 Nuitka `Successfully created`（无报错、job 成功、CRLF 已生效）。**3.13.1 的行尾/括号块根因假说被证伪**，真实原因在 Linux 侧无法复现定位。
- 兜底修复：workflow build-windows 新增独立 pwsh 步骤「Build splash launcher (experimental)」，绕开批处理直接 `cmd /c cl` 编译启动器；cl 缺失或编译失败仅警告并清理残留，不阻断发布。
- 诊断增强：build.bat 在 Nuitka 返回后输出 `[build.bat] Nuitka returned errorlevel=...`，供下次 CI 日志判断批处理是否继续。
- build.bat 启动器段保留（本机直接运行仍有效）。版本 3.13.2，manifest build-windows 条目、三份 logic §20/§52、releasenote 同步。

### 发现但未解决 / Found but unresolved

- **build.bat 在 CI runner 上于 Nuitka 后静默终止的确切原因未明**（候选：Nuitka 子进程句柄继承干扰 Actions cmd 包装、`--show-progress` 输出尾部截断步骤流等，均无法本机验证）；新 pwsh 步骤若仍无产出需再降级排查 `cl.exe` 检测逻辑。

### 验证 / Verification

- 全量单测 132 项通过；`file script/build.bat` 确认纯 CRLF（84 行）；manifest JSON 解析通过。
- Windows 启动器编译结果待本次 CI 运行确认。

### English summary

- v3.13.1 shipped without the Windows launcher again: the CI batch log still stops dead at Nuitka's success line with no error, falsifying the LF/parenthesis hypothesis (unreproducible locally). Added a dedicated pwsh workflow step that compiles the launcher directly with cl (warn-only on failure), plus a diagnostic echo in build.bat after Nuitka returns. Version 3.13.2; awaiting the next CI run to confirm the launcher lands in the 7z.

## 2026-12-20 / 3.13.1

### 已完成 / Completed

- 发布 v3.13.0 后核验产物发现：Windows 7z 中缺少 `randname-launcher.exe`，且 CI 日志显示 build.bat 在 Nuitka 成功后无任何输出（连原有尾部 `echo` 都未执行）。
- 判定根因：build.bat 历史上是纯 LF 行尾（旧版尾部仅简单单行语句所以无事），3.12.4 引入的括号块+`:label` 写法在纯 LF 下导致 cmd 提前终止脚本。
- 修复：`script/build.bat` 全文转 CRLF；启动器段重写为无括号块的单行 `if`/`goto` 结构；文件类型确认 `DOS batch file ... with CRLF line terminators`。
- 版本 3.13.1，README/三份 logic §20 与 §51、manifest 同步。

### 发现但未解决 / Found but unresolved

- 修复后的启动器编译效果需本次 CI 实际验证（日志应出现 `启动器已编译：...randname-launcher.exe`，且 7z 内含该文件）。
- `script/last-history-reader.sh` 等其余脚本不受影响；build.sh 为 bash 无行尾问题。

### 验证 / Verification

- 全量单测 132 项通过（无代码行为变化）。
- build.bat 结构复核：括号块已清零，标签唯一。

### English summary

- Post-release audit found the v3.13.0 Windows package missing `randname-launcher.exe`; CI logs showed build.bat silently ending after Nuitka. Root cause: the batch file had pure LF endings, and the new parenthesized-block/label syntax made cmd abort early. Fixed by converting build.bat to CRLF and rewriting the launcher section with single-line if/goto. Version 3.13.1; to be confirmed by the next CI run.

## 2026-12-20 / 3.13.0（发布）

### 已完成 / Completed

- 汇总发布 3.12.1–3.12.9：AppImage 打包、启动计时、模式切换按钮栏、双端独立 splash 启动器（实验性）、splash 提速/黑框/双重 splash/环境块修复、Wayland 原生放弃。
- 三个未签名提交（3.12.7/3.12.8/3.12.9）经 `git rebase --exec amend -S` 全部补签（adda038/ee46b5f/21ea3b4，均 G）。
- 发布文档：`doc/releasenote.md` 置顶 v3.13.0 双语段（脚本调 `merge_release_section`，保留文件头注释）；三份 logic 追加 §50 并把 §20 当前版本统一为 3.13.0（en_US 原滞后 3.11.3，一并修正）；README 更新版本号并新增实验性启动器（`randname-launcher`/`.exe`）使用说明。
- 版本 3.13.0，manifest app_version 同步；发布提交带 `[upgrade]` 触发 CI。

### 发现但未解决 / Found but unresolved

- Windows 启动器将由 CI 首次真实编译 launcher_win.c，结果待观察；希沃白板实测与杀软行为待用户。
- 本次发布同时带出此前未发布的 3.12.1 AppImage 功能（main 分支停在 3.12.0）。

### 验证 / Verification

- `.venv/bin/python -m unittest discover -s script -p 'test_*.py'`：132 项通过。
- 3.12.9 产物已由用户测试确认正常；releasenote/logic/README 结构抽查通过。

### English summary

- Release 3.13.0 bundling 3.12.1–3.12.9 (AppImage packaging, startup timing logs, bottom-left mode bar, experimental standalone splash launchers, splash speedup/black-box/double-splash/env-block fixes, native Wayland dropped). Re-signed the three unsigned commits, prepended the bilingual v3.13.0 release note section, updated all docs and version to 3.13.0. 132 tests pass. Windows launcher gets its first real CI compile in this release.

## 2026-12-20 / 3.12.9

### 已完成 / Completed

- 修复 3.12.6 引入的 splash 黑框回归：`FastSplashScreen` 覆写 `event()` 后继承的 `QSplashScreen.paintEvent` 不再被调度（实测 0 次调用），窗口只画背景。现同时覆写 `paintEvent()` 手动 `drawPixmap(self.rect(), self.pixmap())`。
- 归因补记：当时仅验证计时未验证像素；XWayland 下 winId 抓屏对所有窗口恒黑（QLabel 对照亦黑），导致漏检。offscreen 未画时采样 #efefef、xcb 为背景主题色 #202326。
- `test_fast_splash_show_no_one_second_block` 升级为计时+像素双断言（纯色 pixmap `grab()` 中心==填充色），反向验证旧实现会失败。
- 三份 logic：§46 中被推翻的「显示不变」「仅计时断言」表述修正并指向 §49；新增 §49 完整记录。
- Windows 启动器静态复审发现并修复严重缺陷：手工环境块把 `RANDNAME_READY_EVENT` 写在结束符之后导致子进程读不到、就绪通知失效（splash 滞留至主程序退出）；改为 `SetEnvironmentVariableW` + `CreateProcessW` 继承环境；另移除未用变量、加大路径缓冲、去掉 ole32.lib；测试加正/负向守卫。
- 版本 3.12.9、manifest app_version 同步。

### 发现但未解决 / Found but unresolved

- PySide6 6.11.1「覆写 event() 导致 paintEvent 不被调度」的底层机制未深究（疑似 Shiboken 虚函数分发与 Qt 事件路径交互），以显式 paintEvent 规避并加防回归断言。
- 建议升级 PySide6 后重跑本测试，确认上游是否修复 QSplashScreen 睡眠（若修复可移除 FastSplashScreen）。

### 验证 / Verification

- `script/test_config.py` 21 项通过（含强化后的双断言）；全量套件通过（见下）。
- xcb 实测：show=23ms、`grab()` 中心 = PNG 中心色 dea0c8；offscreen 实测：show=5ms、同色。
- 反向验证：仅覆写 event() 的旧实现 `grab()` 中心为 #efefef，断言可捕获。

### English summary

- Fixed the splash black-box regression introduced in 3.12.6: with only `event()` overridden, `QSplashScreen.paintEvent` was never dispatched, so the window painted just its background. `FastSplashScreen` now also overrides `paintEvent()` and draws the pixmap explicitly.
- The timing test was upgraded to also assert rendered pixels (solid-color grab), verified to fail on the old implementation. Logic docs §46 corrected and §49 added. Version bumped to 3.12.9.

## 2026-12-20 / 3.12.8

### 已完成 / Completed

- 依用户真机反馈（Wayland 路径下主题图落右下角、正中黑块）完全移除启动器原生 Wayland 实现：`script/launcher_linux.c` 三处 `#ifdef HAVE_WAYLAND` 块与 `_GNU_SOURCE`、vendor 的 `script/wayland/xdg-shell.xml`（git rm）、build.sh 的 scanner 生成步骤、CI `libwayland-dev`；统一走 X11 override-redirect（Wayland 桌面经 XWayland），`RANDNAME_FORCE_X11` 删除。
- 消除双重 splash：`main.py` 新增 `_launcher_present()`，检测 `RANDNAME_READY_FD`/`RANDNAME_READY_EVENT` 时置 `splash_enabled=False`——启动器拉起时主程序不再另开进程内 splash、不等 `duration_ms`，就绪即显示主窗口并由启动器关 splash；独立启动行为不变。
- 顺带修复 3.12.7 遗留时序缺陷：无显示降级与主路径尾部改为先 `waitpid` 再关管道读端，消除子进程就绪写入 SIGPIPE 被杀（曾致 nodisp 场景 rc=1 而非 7）。
- `test_launcher_signal.py`：移除 Wayland markers 与 xdg-shell.xml 断言，新增 `_launcher_present` 检测、无 Wayland 残留守卫（132 项）。
- 同步 version 3.12.8、manifest（launcher_linux.c 条目、wayland 条目删除、build.sh reads/writes、tests 132）、三份 logic §48。

### 发现但未解决 / Found but unresolved

- Wayland 启动期 configure 尺寸不可控问题未修，只选择放弃原生路径；若未来重启 Wayland，必须按 configure 下发的 w/h 重建缓冲并等待 fullscreen state 生效后再贴图。
- 3.12.7（fc37541）与本提交签名状态：fc37541 未签名待重签。

### 验证 / Verification

- `gcc -O2 -Wall -Wextra script/launcher_linux.c -lX11 -lpng` 零警告；`ldd` 无 wayland 库。
- XWayland 实测：窗口 1000×500 居中 (460,290)、中心像素 dea0c8；x11 与无显示降级均 rc=7 透传。
- 集成实测：启动器拉起真实主程序时 `startup_timing` 无 splash 打点、reveal=243ms≈window=237ms；独立启动保留完整 splash 打点、reveal=2224ms（含 2000ms 停留）。
- `.venv/bin/python -m unittest discover -s script -p 'test_*.py'`：132 项通过。

### English summary

- Per user field feedback (Wayland path misplaced the splash), removed the launcher's native Wayland implementation entirely (C blocks, vendored xdg-shell.xml, build.sh scanner step, CI libwayland-dev); everything uses the X11 override-redirect path (via XWayland on Wayland desktops).
- Added `_launcher_present()` in main.py: under a launcher the in-process splash is suppressed and the duration wait skipped, eliminating the cascaded double-splash windows; standalone startup is unchanged.
- Fixed a 3.12.7 ordering defect where the pipe read end closed before waitpid, risking SIGPIPE-killed children and lost exit codes (nodisp now correctly returns 7).
- Tests: Wayland markers replaced by no-wayland guards plus `_launcher_present` cases (132 pass). Verified X11 centering/pixels, rc propagation, and both startup modes via startup_timing. Version bumped to 3.12.8.

## 2026-12-20 / 3.12.7

### 已完成 / Completed

- `script/launcher_linux.c` 增加原生 Wayland 支持（`#ifdef HAVE_WAYLAND`）：xdg-shell 全屏 toplevel + memfd ARGB8888 缓冲贴图；三层路径 Wayland→X11→无显示转发；`RANDNAME_FORCE_X11=1` 强制 X11 对照。
- vendor freedesktop wayland-protocols 1.44 `xdg-shell.xml` 至 `script/wayland/`（上游版权头原样保留），构建时 `wayland-scanner` 生成绑定，无系统 wayland-protocols 依赖。
- 调试闭环（三个叠加根因）：create/commit 后缺 `wl_display_flush` 收不到 configure；compositor 需 bind v3；首次 configure 前 attach 为协议错误（改空 commit 先触发 configure）。另修复 Wayland 贴图 R/B 通道互换（ARGB8888 小端内存序应为 B,G,R,A）。
- `script/build.sh` 检测 wayland-scanner+wayland-client 才启用 HAVE_WAYLAND 编译，否则仅 X11；CI Linux apt 新增 `libwayland-dev`。
- `script/test_launcher_signal.py` 新增 xdg-shell.xml 断言与 Wayland markers（`HAVE_WAYLAND`/`xdg_wm_base`/`wl_display_flush`/`dst[x * 4 + 0] = p[2]`），`img_w * 4` marker 更新为 `xrgb_w * 4`。
- 同步 version 3.12.7、manifest、三份 logic §47、history；131 测试全过。

### 发现但未解决 / Found but unresolved

- Wayland 屏上真实显示待用户复测（本机无 grim/slurp，已用插桩采样验证缓冲像素 center=ffdea0c8 corner=黑底）。
- Wayland 模式当前为全屏黑底+居中图（与 X11 模式按配置尺寸弹窗不同），如用户反馈突兀可改为按 config 尺寸。

### 验证 / Verification

- 全量回归：Wayland 原生（就绪后阻塞等待子进程）、子进程快退 rc=11 透传、无 DISPLAY/WAYLAND 降级、RANDNAME_FORCE_X11 窗口可见、build.sh 同款命令链 rc=7，全部通过。
- `gcc -O2 -Wall -Wextra -DHAVE_WAYLAND` 零警告；`bash -n script/build.sh` 通过；manifest JSON 解析通过。
- `.venv/bin/python -m unittest discover -s script -p 'test_*.py'`：131 项通过。

### English summary

- Added native Wayland support to the Linux splash launcher (xdg-shell fullscreen toplevel with a memfd ARGB8888 buffer; Wayland→X11→headless fallback chain; `RANDNAME_FORCE_X11=1` escape hatch), vendoring `xdg-shell.xml` (protocol 1.44) under `script/wayland/` with scanner-based generation in `script/build.sh` (gated on tool availability; CI gains `libwayland-dev`).
- Fixed three stacked protocol bugs found by instrumentation (missing `wl_display_flush` after commits, compositor bound at v1 instead of v3, buffer attached before the first configure) plus an ARGB B,G,R byte-order swap.
- 2 new/updated launcher test areas; full suite 131 pass; version bumped to 3.12.7. On-screen Wayland rendering awaits user field testing (pixel sampling verified in-buffer output locally).

## 2026-12-20 / 3.12.6

### 已完成 / Completed

- splash 块细分打点：pixmap_load/pixmap_scale/version_draw/splash_show 四个新里程碑（`main.py`，mark 逻辑保留）。
- 根因定位（gdb 栈采样）：Qt 6.11 `QSplashScreen::event()` 首次 Show 路径内含同步 `nanosleep` 整 1 秒；平台无关（offscreen/xcb 一致）、每次新建实例都会触发；此前已排除事件过滤器、WA_TranslucentBackground、WA_AlwaysStackOnTop、空 paintEvent、字体/主题/DBUS/输入法等因素。
- 修复：新增 `FastSplashScreen(QSplashScreen)` 子类，覆写 `event()` 直接走 `QWidget.event`；`main()` 改用它。本机实测：splash 出现 1137ms→152ms，window 1200ms→229ms；reveal 剩余 ~2000ms 为 `[splash].duration_ms=2000` 刻意停留（配置可调，未改动）。
- `script/test_config.py`：新增首显耗时 <500ms 防回归测试（文件顶部统一 offscreen）。
- 同步三份 logic（§3 第 19 条里程碑列表、§46）、manifest、版本 3.12.6。

### 发现但未解决 / Found but unresolved

- 该 nanosleep 在 Qt 侧的确切语义未能读源码确认（网络不可达 code.qt.io/GitHub raw），仅以子类绕开；若升级 PySide6 后行为变化，防回归测试会报警。
- 配置项 `duration_ms`/`mode` 是否默认调小待用户决定。

### 验证 / Verification

- offscreen 实测 `startup_timing`：`entry=117ms;…;splash_show=152ms;splash=152ms;…;window=229ms;reveal=2156ms`。
- 隔离实验：xcb 平台原类 1005ms vs 覆写后 11ms。
- `.venv/bin/python -m unittest discover -s script -p 'test_*.py'`：130 项通过。

### English summary

- Instrumented the splash block (pixmap_load/pixmap_scale/version_draw/splash_show) and traced the ~1s stall to a synchronous `nanosleep` inside `QSplashScreen::event()`'s first Show path in Qt 6.11 (platform-independent, reproduced on offscreen and xcb; gdb stack sampling).
- Added `FastSplashScreen`, a subclass dispatching `event()` straight to `QWidget.event`: splash now appears in ~150ms (was ~1.1s) and the window is ready in ~230ms; the remaining ~2s until reveal is the configured `[splash] duration_ms=2000` hold.
- New regression test asserts first-show under 500ms; full suite (130) passes. Docs updated; version bumped to 3.12.6.

## 2026-12-20 / 3.12.5

### 已完成 / Completed

- 修复用户实测发现的 Linux 启动器白屏缺陷：`XCreateImage` 以 `bitmap_pad=32` 传入 24 位紧凑 RGB 导致 Xlib 错位读取，图像从未写入窗口。改为展开 32 位 XRGB（B,G,R,0）+ `bytes_per_line=img_w*4`，补 `XDestroyImage` 释放。
- 归因实验：红/绿块对照试验证明 24 位紧凑路径段错误、32 位路径正常；修复后 probe 采样窗口中心 = PNG 中心色 `dea0c8`（修复前 `ffffff`）。
- `test_launcher_signal.py` 增加白屏防回归标记（`img_w * 4`、`xrgb`）。
- 同步三份 logic 文档 §45、版本 3.12.5。

### 发现但未解决 / Found but unresolved

- 初版验证只查窗口存在、未采样像素，教训：图形类改动必须做像素级验证。
- 待办：splash 块细分打点（3.12.6）与原生 Wayland 后端（3.12.7）。

### 验证 / Verification

- `gcc -O2 -Wall -Wextra` 零警告；XWayland 实测像素正确、就绪关闭时序不变（t=1.0s 可见 / t=2.2s 已关）、退出码透传 rc=7、无 DISPLAY 降级正常。
- 全量单测通过（129 项）。

### English summary

- Fixed the blank-splash bug found by user testing: the Linux launcher passed a 24-bit packed RGB buffer to `XCreateImage` with `bitmap_pad=32`, so Xlib misread pixels and nothing was drawn. Now expands to 32-bit XRGB (`bytes_per_line = img_w * 4`) and releases via `XDestroyImage`; window center now samples the PNG's real color. Added regression markers to the launcher tests. Version 3.12.5.

## 2026-12-19 / 3.12.4

### 已完成 / Completed

- 新增双端实验性独立 splash 启动器：`script/launcher_linux.c`（X11 override-redirect + libpng + pipe 就绪信号 + 无 DISPLAY 降级）、`script/launcher_win.c`（Win32 置顶弹窗 + GDI+ + 命名事件 + 60s 超时）。
- `main.py` 新增 `_notify_launcher_ready()` 并在 `reveal_window` 内调用；`import os`、`QPoint`、`QPushButton` 等前置改动一并生效（QPoint/QPushButton 实为 3.12.3 引入）。
- 构建集成：`script/build.sh` dist 定位前移并加 gcc 编译（工具缺失时跳过并提示）；`script/build.bat` 检测 `cl` 后编译；CI 增加 `libx11-dev`/`libpng-dev` 与 `ilammy/msvc-dev-cmd`。
- 修复实测发现的时序缺陷：启动器原先等子进程退出才销毁 splash，改为就绪后立即关闭、继续阻塞等待以透传退出码（保住 AppImage FUSE 挂载）。
- XWayland 实测中 `XMapRaised` 后不加 `XSync` 时窗口对同服务器其他客户端短暂不可见，已补 `XSync`。
- 新增 `script/test_launcher_signal.py`（6 项）；默认入口不变；同步三份 logic 文档 §44、manifest（新增 3 条脚本登记、build 条目 reads/writes/purpose、tests 计数 129）；版本 3.12.4。

### 发现或未解决 / Found but unresolved

- Windows 原型本机无 MSVC，仅通过源码契约测试，需在 CI（含 msvc-dev-cmd）编译并在希沃白板实测（关注杀软误报）。
- 启动器显示的 splash 无 Python 绘制的版本号，若未来转正需评估构建期预烘焙版本号图片。
- AppImage 内使用启动器的完整链路（FUSE 挂载下 fork+exec 与等待语义）仅有代码级保证，需在真实 AppImage 内复测。

### 验证 / Verification

- `gcc -O2 -Wall -Wextra` 编译零警告；XWayland 实测：0.5s 窗口可见、就绪信号后 <0.3s 关闭、退出码 7 透传、无 DISPLAY 降级 rc=7、真实主程序端到端 reveal 后 splash 关闭。
- `bash -n script/build.sh` 通过；manifest JSON 解析通过。
- `.venv/bin/python -m unittest discover -s script -p 'test_*.py'`：129 项通过。

### English summary

- Added experimental standalone splash launchers for both platforms (Linux: X11+libpng with a ready pipe; Windows: Win32+GDI+ with a named event), a `_notify_launcher_ready()` hook in `main.py`, and optional build/CI integration; default entry points unchanged.
- Fixed a real timing bug found on XWayland (splash was only destroyed after child exit; now closes on ready signal then waits to propagate the exit code) and added the required `XSync` after mapping.
- 6 new unit tests; full suite 129 pass. Linux prototype verified locally end-to-end; Windows prototype awaits CI and field testing. Version bumped to 3.12.4.

## 2026-12-19 / 3.12.3

### 已完成 / Completed

- 主窗口左下角新增模式切换按钮栏：`←`、当前模式、`→` 三个 `QPushButton`，位于堆叠页下方（`gridLayout` 第 1 行），裸 `QHBoxLayout` 避免容器被主题 QSS 刷底色。
- 箭头按 `MODE_NAV_ORDER`（Multi→Lift→ScrollMulti→ScrollLift）循环切换并回绕，复用 `_switch_mode()`；模式按钮点击弹出菜单栏同款 `menu_mode`（`menu_mode.exec()`，共用实例）。
- 模式按钮文本随 `_update_status_info()` 同步（模式/语言/主题变更均刷新）；`_retranslate()` 同步三语 tooltip（`language.toml` 各 pack 新增 `mode_nav.prev/current/next`）。
- `_apply_ui_config()` 对三个按钮应用 `font_family`，字号取 `min(button_font_size, 14)`。
- 新增 `script/test_mode_nav.py`（7 项离屏测试）；同步三份 `logic` 文档（§2、§5.4、§42-43）、manifest 与版本 3.12.3。

### 发现但未解决 / Found but unresolved

- 启动器原型（3.12.4）待做；模式栏按钮文本与状态栏 `status.mode` 使用同一批 `mode.*` 键，如后续增加第 5 个页面模式需同步扩展 `MODE_NAV_ORDER`。

### 验证 / Verification

- `.venv/bin/python -m unittest discover -s script -p 'test_*.py'`：123 项通过（116 + 7 新）。
- offscreen 探针：按钮行位于堆叠页（y 493）下方（y=501，高 36），左对齐、可见，父级为 centralwidget。

### English summary

- Added a bottom-left mode navigation row to the main window: `←`, current-mode and `→` push buttons below the stacked pages. Arrows cycle the four page modes with wrap-around via `_switch_mode()`; the mode button pops the same `menu_mode` instance as the menu bar. Labels and tooltips stay in sync across languages. 7 new offscreen tests; full suite (123) passes. Version bumped to 3.12.3.

## 2026-12-19 / 3.12.2

### 已完成 / Completed

- `main.py` 新增启动分阶段计时：模块顶部记录 `_START_ANCHOR`，`main()` 内在 entry/app/splash/precheck/libs/data/window/reveal 里程碑打点，主窗口显示后输出一行 `action=startup_timing` 结构化日志（常开，便于在无环境变量条件的设备上直接读 `doc/log.log`）。
- `script/test_config.py` 新增 `StartupTimingTests`（3 项）：`_startup_summary()` 的顺序、负值钳制与空输入。
- 同步更新三份 `logic` 文档与 `doc/project-manifest.json`；版本更新为 3.12.2。

### 发现但未解决 / Found but unresolved

- splash 前的 Python/Qt 导入耗时（本机 ~130ms，老设备预计数倍）无法在同进程内消除，需依赖本次会话后续的原生启动器原型（3.12.4）。
- 4 个模式页面启动即全量创建的懒加载方案暂缓，等积累实测数据后再评估。

### 验证 / Verification

- offscreen 冒烟运行成功，`doc/log.log` 出现 `startup_timing` 行（entry=129ms…reveal=3170ms，差值主要为配置的启动画面停留时长）。
- `.venv/bin/python -m unittest discover -s script -p 'test_*.py'`：116 项通过。

### English summary

- Added startup phase timing to `main.py`: an anchor timestamp at module import plus milestones (entry/app/splash/precheck/libs/data/window/reveal), logged as a single `action=startup_timing` line after the window is revealed. Always enabled for field diagnostics.
- Added 3 unit tests for `_startup_summary()` ordering, negative clamping and empty input; all 116 tests pass. Docs and manifest updated; version bumped to 3.12.2.

## 2026-12-12 / 3.12.1

### 已完成 / Completed

- 提交之前遗留的 7 个 `lib/ui_*.py` 行尾空行修改。
- `script/build.sh` 增加 Linux AppImage 打包：组装 `build/AppDir`，生成 `AppRun`、桌面文件与图标，再输出 `build/randname-<版本>.linux.x86_64.AppImage`。
- 支持 `SKIP_APPIMAGE=1` 跳过 AppImage，`APPIMAGETOOL` / `APPIMAGE_RUNTIME` 指定本机工具与 runtime。
- GitHub Actions Linux 任务增加 AppImage 校验、上传与 Release 发布，同时保留 `tar.xz`。
- README 增加 AppImage 下载、运行、FUSE 备用方式与本地构建说明。
- 更新 `doc/logic_zh_CN.md`、`doc/logic_zh_TW.md`、`doc/logic_en_US.md` 与 `doc/project-manifest.json`。
- 版本更新为 3.12.1。

### 发现但未解决 / Found but unresolved

- 本机访问 GitHub Releases 超时，完整构建测试用本机已下载的 `appimagetool` 与 runtime 完成；CI 下载流程仍需下次 `[upgrade]` 发布时验证。
- AppImage 最终仍依赖用户端 FUSE；无 FUSE 时需 `--appimage-extract-and-run`。
- AppImage 未做代码签名，部分发行版可能显示安全提示。

### 验证 / Verification

- `bash -n script/build.sh` 通过。
- 使用占位 Nuitka 输出与本地 `appimagetool` / type2 runtime 完整执行 `script/build.sh`，成功生成并运行 AppImage。
- `.venv/bin/python -m unittest discover -s script -p 'test_*.py'`：113 项通过。

### English summary

- Committed the seven leftover `lib/ui_*.py` trailing-newline changes.
- Added Linux AppImage packaging to `script/build.sh`: assemble `build/AppDir`, generate `AppRun`, desktop file and icon, then write `build/randname-<version>.linux.x86_64.AppImage`.
- `SKIP_APPIMAGE=1` skips AppImage; `APPIMAGETOOL` and `APPIMAGE_RUNTIME` point at local tools.
- GitHub Actions now verifies, uploads, and releases the AppImage while keeping the `tar.xz`.
- README documents AppImage download, execution, the FUSE fallback, and local building.
- Updated all three `logic` documents and `doc/project-manifest.json`.
- Version bumped to 3.12.1.
- Verification: `bash -n script/build.sh`; a full packaging run with a placeholder Nuitka output and local AppImage tools produced a runnable AppImage; 113 unit tests pass.

## 2026-11-22 / 3.12.0

### 已完成 / Completed

- 修复多抽等模式输出框扩张时，右侧“增加/数量/减少”控件被纵向拉成长条的问题。
- 新增 `_prepare_quantity_layout()`：四个模式页面的数量按钮与数字标签改为固定高度，并在纵向布局上下加入弹性空白，使整组控件保持紧凑、居中。
- 纵向数量滑条保持随输出框高度伸展，不做固定。
- 版本更新为 3.12.0，按 `[upgrade]` 要求合并到 `main` 并推送远端。

### 发现但未解决 / Found but unresolved

- 数量控件采用固定高度，若系统字体或主题大幅改变，可能需要重新确认按钮高度是否仍合适。
- 滑条仍会随输出框变长；若后续希望滑条固定长度，需要单独调整。
- 7 个 `lib/ui_*.py` 的既有行尾空行修改仍与本次无关，未纳入提交。

### 验证 / Verification

- `.venv/bin/python -m unittest discover -s script -p 'test_*.py'`：113 项通过。
- 离屏 MainWindow 探针：输出框由 188 px 扩张到 562 px 时，增加按钮保持 46 px、数量标签 32 px、减少按钮 46 px，三者的宽度与纵向位置不变。
- 四个模式页面共用同一数量控件处理逻辑。

### English summary

- Fixed the quantity increase/value/decrease group stretching into tall bars when the output box expands.
- Added `_prepare_quantity_layout()`: all four mode pages give the quantity buttons and number label a fixed height and elastic space above/below, keeping the group compact and centred.
- The vertical quantity slider still follows the output height and is intentionally not fixed.
- Version bumped to 3.12.0 and released with `[upgrade]` by merging into `main` and pushing to the remote.
- Verification: 113 unit tests pass; an offscreen MainWindow probe confirms the quantity controls keep their size while the output grows from 188 px to 562 px.

## 2026-11-22 / 3.11.6

### 已完成 / Completed

- 修正滚轮上滑完全不触发抽取的问题：滚动模式运行中，上滑触发一次抽取按钮动作，停止下一个滚动姓名。
- 空闲状态下上滑仍不启动新抽取；下滑保持原行为。
- Multi/Lift 没有活跃轮次，上滑仍不执行抽取。
- 移除不再使用的 `ScrollMultiController.accelerate()`。
- 版本更新为 3.11.6。

### 发现但未解决 / Found but unresolved

- 滚动模式上滑会逐个停止转盘，语义等同于连续点击按钮；尚未在真实触控板/Windows 滚轮装置上验证节奏。
- 本次仅本地提交，未 push、未合并 main。

### 验证 / Verification

- `.venv/bin/python -m unittest discover -s script -p 'test_*.py'`：112 项通过。
- 滚轮测试：运行中上滑触发按钮、下滑不触发、空闲上滑不触发；Multi 上滑不抽取。

### English summary

- Fixed wheel-up doing nothing: during a rolling round it now triggers one draw-button action, stopping the next rolling name.
- Idle wheel-up still cannot start a new round; wheel-down keeps its previous behaviour.
- Multi/Lift have no active round, so wheel-up still performs no draw.
- Removed the unused `ScrollMultiController.accelerate()`.
- Version bumped to 3.11.6.
- Verification: 112 unit tests pass; wheel tests cover running, idle, wheel-down, and Multi behaviour.

## 2026-11-22 / 3.11.5

### 已完成 / Completed

- 非滚动模式（Multi/Lift）的输出框改为按内容所需高度扩张：`_OutputExpansion.set_target_height()` 通过 QLabel 最大高度限制实际可见框，不再一次占满可用高度。
- 滚动模式（ScrollMulti/ScrollLift）按基准字号与格子布局计算最小所需高度，内容增加时逐步扩张、减少时收合；例如 12 人扩张到约 368 px，20 人继续增至上限。
- 输出框收合与扩张均主动失效布局；延迟重排定时器改为 QLabel 子对象，修复跨测试销毁后回调导致的崩溃。
- 四个抽取按钮的滚轮上滑不再点击按钮或开启新一轮；滚动模式运行中只调用 `ScrollMultiController.accelerate()` 加速当前轮次，下滑保持原行为。
- Multi/Lift 没有可加速的当前轮次，滚轮上滑不执行抽取。
- 版本更新为 3.11.5。

### 发现但未解决 / Found but unresolved

- 滚轮加速目前是每个滚轮格额外推进 3 次滚动，未提供可配置倍率；实际触控板体验仍需实机确认。
- 动态扩张在内容高度接近可用上限时仍会占满空间，这是内容真实需要的最大高度。
- 本次仍只在 `dev` 本地提交，未 push、未合并 main。

### 验证 / Verification

- `.venv/bin/python -m unittest discover -s script -p 'test_*.py'`：113 项通过。
- 动态高度测试：Multi 30/60 人与 ScrollMulti 30/45 人高度递增，内容减少后回到相同高度。
- 滚轮测试：上滑不抽取；滚动执行中调用 `accelerate()`；下滑不调用。
- 跨测试回归：修正 QLabel 销毁后延迟重排定时器造成的 Qt 崩溃。

### English summary

- Non-rolling output boxes now expand by required content height through `_OutputExpansion.set_target_height()`, which caps the visible QLabel instead of filling all available height.
- Rolling modes compute the minimum height needed at the base font for their grid, growing with content and collapsing when content shrinks. For example, 12 names expand to about 368 px and 20 names continue toward the limit.
- Expansion and collapse invalidate the layout explicitly. Deferred relayout timers are now children of the output QLabel, fixing a crash when a widget was destroyed before a queued callback.
- Wheel-up on the four draw buttons no longer clicks or starts a round. During a rolling round it only calls `ScrollMultiController.accelerate()`; wheel-down keeps its previous behaviour.
- Multi/Lift have no current round to accelerate, so wheel-up performs no draw there.
- Version bumped to 3.11.5.
- Verification: 113 unit tests pass, dynamic-height probes, wheel behaviour tests, and a cross-test Qt lifetime regression.

## 2026-11-22 / 3.11.4

### 已完成 / Completed

- 輸出框垂直尺寸策略由 `Expanding` 改為 `Ignored`，保留 160 水平 stretch；長姓名換行不再撐大視窗或留下舊行高，名字減少後可回到原始高度。
- `_OutputExpansion` 的收合基準高度改為防抖取樣，只在未展開且列 stretch 為 0 時記錄；收合時主動 `invalidate()`／`activate()`，避免過渡尺寸污染基準。
- 擴張策略改為「基準字號放不下時優先擴張，擴張後仍放不下才縮小字號」，`OutputView` 與 `SlotOutputView` 同步。
- `choose_slot_layout()` 評分加入是否真正放得下；`_needs_expansion()` 走訪所有欄數，修正滾動模式誤選放不下的格子並誤擴張的問題。
- 滾動模式調整數量時不再立即清除目前結果佈局，改由下一輪 `begin_round()` 重建，修正結果被拉伸鋪滿輸出框的問題。
- 四個抽取按鈕支援滾輪上滑觸發一次抽取，下滑保留原行為；滾輪以 120 單位累計一格。
- 正常啟動在日誌開頭追加三行空行；重複啟動只寫一行 `action=startup result=duplicate_instance`。
- 正常操作日誌統一為結構化 `StateManager.log`；移除完整結果字典、模式切換除錯輸出與 `Multi`／`Lift` 的 `print`；抽取日誌保留數量與完整抽出名單。
- 數量調整日誌改為掛起合併，在抽取、切換模式、開啟日誌等操作時寫入一行最終值。
- 結構化日誌時間精確到毫秒。
- 版本更新為 3.11.4，同步 README、manifest 與三語邏輯文件。

### 發現但未解決 / Found but unresolved

- 新的「基準字號優先擴張」策略會讓更多一般結果使用上下空白；若實際課堂觀感不佳，可能需要改回「僅最小字號放不下才擴張」。
- 滾輪上滑在滾動模式中會逐個停止轉盤，與點擊語義相同；尚未在真實高解析度觸控板或 Windows 滾輪裝置上實測。
- 三行空行與重複啟動日誌僅以單元測試與離屏啟動驗證，尚未在打包版本確認日誌檢視器顯示效果。
- 本次僅在 `dev` 分支本地提交，未 push、未合併 main、未觸發 CI Release。

### 驗證 / Verification

- `.venv/bin/python -m unittest discover -s script -p 'test_*.py'`：110 項通過。
- `python -m py_compile main.py lib/*.py script/*.py` 通過。
- 離屏 Qt 探針：輸出框長→短高度可回到 158 px；基準字號優先擴張生效；滾輪上滑抽取、下滑不抽取；數量調整日誌合併為一行。

### English summary

- Changed the output label's vertical size policy from `Expanding` to `Ignored` while keeping the 160 horizontal stretch. Wrapped long names no longer grow the window or leave stale row heights, and the box returns to its original height when names decrease.
- `_OutputExpansion` now debounces its collapsed baseline and only records it while collapsed with zero row stretch. Collapsing invalidates and re-activates the layout so transitional sizes cannot poison the baseline.
- The expansion rule is now "expand at the base font first; shrink only if the expanded box still does not fit" for both `OutputView` and `SlotOutputView`.
- `choose_slot_layout()` now scores whether a grid truly fits, and `_needs_expansion()` checks every column count, fixing false expansion in scroll modes.
- Quantity changes in scroll modes no longer clear the current result layout; the next `begin_round()` rebuilds it, so displayed results are not stretched across the output box.
- All four draw buttons accept wheel-up to trigger one draw; wheel-down keeps its previous behaviour. Wheel deltas accumulate to one 120-unit notch.
- A normal start appends three blank lines to the log; a duplicate start writes only one `action=startup result=duplicate_instance` line.
- Normal operation logs now use structured `StateManager.log` only. Full result dictionaries, mode-switch debug output, and `Multi`/`Lift` debug `print` calls were removed; draw logs keep the count and complete drawn names.
- Quantity adjustments are buffered and written as one final-value line on the next draw, mode switch, log viewer, or other operation.
- Structured log timestamps now include milliseconds.
- Version bumped to 3.11.4 and README, manifest, and trilingual logic documents were synced.

## 2026-11-14 / 3.11.3

### 已完成 / Completed

- 啟動流程改為先讀取最小設定、建立 `QApplication` 後立即顯示啟動框；單實例檢查、圖示載入、檔案檢查與 `lib` 模組匯入全部移到啟動框之後，縮短首屏時間。
- 新增 `_splash_settings()` 集中解析 `[splash].enabled`/`mode`/`duration_ms`，非整數或布林值回退 1000、負數夾緊為 0；`script/test_config.py` 補對應單元測試。
- `script/build.bat` 改為先安裝相依再編譯 UI，加入 `errorlevel` 檢查；`CI` 環境不執行 `pause`，手動執行仍會在結束或失敗時暫停。
- `.github/workflows/BuildAndRelease.yml` 直接呼叫 `script/build.sh` 與 `script/build.bat`，刪除重複的安裝、UI 編譯與 Nuitka 命令，保留系統依賴、快取、產物校驗、打包命名、上傳與 Release。
- 版本更新為 3.11.3，同步 README、manifest 與三語邏輯文件。

### 發現但未解決 / Found but unresolved

- 單實例檢查移到啟動框之後；重複啟動時可能短暫閃現啟動框（已由使用者確認接受）。
- GitHub Actions 的 Windows `script\build.bat` 與 Ubuntu `script/build.sh` 實際流程尚未在 CI 實跑，只做語法、本地路徑與離屏啟動檢查。
- `doc/releasenote.md` 未更新（本次非 `[upgrade]` 發版）。

### 驗證 / Verification

- `.venv/bin/python -m unittest discover -s script -p 'test_*.py'`：103 項通過。
- `python -m py_compile main.py lib/*.py script/*.py`、`python -m json.tool doc/project-manifest.json`、`bash -n script/build.sh`、`git diff --check` 通過。
- 離屏啟動冒煙：`QT_QPA_PLATFORM=offscreen timeout 6s .venv/bin/python main.py` 持續執行至逾時，日誌無 traceback。

### English summary

- Startup now shows the splash right after reading minimal config and creating `QApplication`; single-instance checks, icon loading, file checks, and `lib` imports all run after the splash, shortening the first frame.
- Added `_splash_settings()` for `[splash]` parsing with clamping plus a unit test.
- `script/build.bat` installs dependencies before compiling the UI, checks `errorlevel`, and only pauses outside CI.
- The workflow calls `script/build.sh` and `script/build.bat` directly instead of duplicating the commands; verification, packaging, upload, and Release stay in the workflow.
- Version bumped to 3.11.3 and README, manifest, and trilingual logic docs synced.

## 2026-11-07 / 3.11.2

### 已完成 / Completed

- 新增 `lib/SingleInstance.py`：以 `QLocalServer`/`QLocalSocket` 實作單實例，服務名包含版本與使用者雜湊；同一版本即使複製到不同目錄也只保留一個視窗，不同版本可並存。第二次啟動會喚起既有視窗，Windows 追加 `SetForegroundWindow` 回退。
- 檢查更新改為併發查詢直連與 `[update].mirror_prefixes` 鏡像，首個有效回應取勝；`parallel = false` 時依序回退。新增 `lib/UrlOpener.py`，瀏覽器開啟失敗時改用 `os.startfile`／`cmd start`／`xdg-open`，仍失敗則保留視窗並顯示可選取網址。
- `ui/Update.ui` 的說明框改為 `QTextBrowser`，`UpdateDialog` 以 Markdown 渲染**完整** `doc/releasenote.md`（保留所有 `## vX.Y.Z` 標題），查詢成功時把線上最新 Release 正文合併到對應版本或置頂。新增 `release_notes_document()`、`merge_release_section()`、`parse_release_payload()`、`request_urls()`。
- 新增 `lib/Scrolling.py`：統一逐像素滾動、觸屏 `TouchGesture`／滑鼠拖曳、`QScrollerProperties` 與 22px 滾動條；更新視窗與文字檢視器共用。
- 「檔案 > 初始化」移除確認彈窗；`dialog.init_confirm` 三語字串移除，狀態列與日誌保留。
- 新增 `_switch_mode()`／`_reset_mode_state()`：切換模式先重置目標模式；Multi、ScrollMulti 清結果與滾動池，Lift 保留 `lift_current_dict`、ScrollLift 以 `reset_keep_pool()` 保留 `lift_pool`；數量不變。
- `TextViewerDialog` 新增 `start_at_top`，說明與授權每次顯示回頂端；程式日誌傳 `start_at_top=False` 維持跟隨底部。
- `LanguageManager` 新增 `SIBLING_LANGUAGES`、`language_chain()`：語言包缺失時以對方合成，單一詞條缺失時先找簡繁對方再回英文；名單、主題名稱、`_open_help()` 路徑同步互備。
- 修正 `lib/OutputView.py` 輸出框誤收合：`_layout_fits()` 移除最小字號短路、新增尺寸快取 `_layout_size`、展開判定改用收合基準高度，展開狀態變更後延遲重排；`MainWindow._select_theme()`、重載設定與切換模式後呼叫 `_refresh_output_layouts()`。
- 版本更新為 3.11.2，同步 README、manifest、三語說明／邏輯文件與 `doc/releasenote.md`。

### 發現但未解決 / Found but unresolved

- Windows 10 希沃白板的瀏覽器開啟回退僅以單元測試與程式路徑驗證，未在實機確認。
- Windows 11/10 的 DWM 標題欄仍待實機確認。
- 觸屏手勢在真實觸控裝置上的手感尚未實測。

### 驗證 / Verification

- `.venv/bin/python -m unittest discover -s script -p 'test_*.py'`：94 項通過。
- `python -m py_compile`、`python -m json.tool doc/project-manifest.json`、`git diff --check` 通過。
- 離屏 Qt 實測：單實例喚醒、更新視窗 Markdown 完整版本列表、45 人輸出框切換主題後仍維持 5×9、初始化免彈窗、切換模式保留 Lift/ScrollLift 池與數量。

### English summary

- Added `lib/SingleInstance.py` (QLocalServer/QLocalSocket with a version+user hashed name): one window per version, different versions can coexist, second launch activates the existing window with a Windows foreground fallback.
- Update checks now race direct GitHub and `[update].mirror_prefixes`; the first valid response wins, with sequential fallback when `parallel = false`. Added `lib/UrlOpener.py` with shell/command-line fallbacks and a selectable URL on failure.
- `ui/Update.ui` now uses `QTextBrowser`; the dialog renders the full `doc/releasenote.md` as Markdown with every version heading and merges the latest online release body into its version.
- Added `lib/Scrolling.py` for per-pixel, touch-friendly scrolling shared by the update dialog and text viewer.
- Removed the Initialize confirmation while keeping the status-bar message and log entry.
- Added `_switch_mode()`/`_reset_mode_state()`: target modes reset before switching; Lift and ScrollLift keep their drawn pools; quantities are preserved.
- Documents open at the top; the program log keeps following the newest line.
- Simplified and Traditional Chinese packs and keys fall back to each other; roster names, theme names, and help files follow the same chain.
- Fixed the output box collapsing bug by measuring against the collapsed height, removing the minimum-font shortcut, caching the layout size, and deferring relayout after expansion changes.
- Version bumped to 3.11.2.

## 2026-10-27 / 3.11.1

### 已完成 / Completed

- 主題選單改為深色／淺色兩欄（`QWidgetAction` + `QToolButton`），並支援語言切換重建；新增 `menu.theme.dark`、`menu.theme.light` 三語字串。
- 刪除「中性深色」「中性淺色」主題；主題總數由 15 減為 13。
- 七個淺色主題改用帶主題色的柔和底色（頁面、面板、按鈕、邊框、強調色同步調整），降低純白刺眼感。
- 輸出框顏色改由每個主題的 `[themes.<鍵名>.output]`（`background`／`foreground`／`border`）控制，移除 `ui/Widget*.ui` 中寫死的底色、白字與藍框；深色主題維持 `#141414FF`／`#FFFFFFFF`／`#4A90E2FF` 的原有外觀，舊 `colors.display_*` 保留為後備。
- 檢查更新視窗的大字改為跟隨主題前景色，正文框改為主題 `panel` 底色與 `border` 邊框。
- `WindowTheme.apply_titlebar()` 以 `SetWindowPos(SWP_FRAMECHANGED)` 與 `DwmFlush()` 強制重畫標題欄；`_select_theme()` 先上色、背景刷新後再補一次。
- `[window]` 新增 `fullscreen`，啟動可直接全屏，優先於 `size_mode`。
- 輸出框在最小字號仍放不下時，才臨時佔用上下空白（`_OutputExpansion`），人少時恢復原尺寸。
- 「檢查更新」視窗正文改為顯示最新 Release 說明（查詢成功用 GitHub API 的 `body`，離線用 `doc/releasenote.md` 的最新版本段落），不再顯示 `history.md`；UI 元件由 `historyEdit` 更名為 `notesEdit`。
- 版本更新為 3.11.1；同步三語說明、三語邏輯文件、README、manifest。

### 發現但未解決 / Found but unresolved

- Windows 11/10 的標題欄即時重繪僅以程式碼與非 Windows 回退測試驗證，尚未在實機 Windows 確認延遲是否完全消失。
- 主題選單的兩欄按鈕在部分 Linux 桌面環境（Wayland + 非預設主題）可能仍保留原生選單邊距，尚未逐一實測。
- `randname-bg-light` 的輸出框使用半透明底色，背景圖較亮時文字對比度仍需實機確認。

### 驗證 / Verification

- `.venv/bin/python -m unittest discover -s script -p 'test_*.py'`：69 項通過。
- `python -m py_compile main.py lib/*.py script/*.py` 通過。
- `python -m json.tool doc/project-manifest.json` 通過。
- 離屏 Qt 實測：主題選單兩欄、淺色主題切換、輸出框 expand/collapse（Multi 與 ScrollMulti）、更新視窗文字與正文框跟隨主題、深色輸出框仍為 `#141414`。
- `test_update.py` 新增 `latest_release_section()`、`clean_release_body()` 與離線載入版本說明的測試。

### English summary

- Split the Theme menu into dark and light columns using `QWidgetAction` + `QToolButton`, rebuilding on language changes; added `menu.theme.dark`/`menu.theme.light` in all three languages.
- Removed the Neutral Dark and Neutral Light themes, reducing the catalog from 15 to 13.
- Retuned all seven light themes with softer, tinted backgrounds (page, panel, buttons, borders, and accent together) to avoid glaring white.
- Output-box colours now come from each theme's `[themes.<key>.output]` table (`background`/`foreground`/`border`); the hard-coded colours were removed from `ui/Widget*.ui`. Dark themes keep `#141414FF`/`#FFFFFFFF`/`#4A90E2FF`, and the legacy `colors.display_*` keys remain as fallbacks.
- The update dialog's headline follows the theme foreground, and its history box uses the theme `panel` background and `border`.
- `WindowTheme.apply_titlebar()` forces a title-bar repaint with `SetWindowPos(SWP_FRAMECHANGED)` and `DwmFlush()`; `_select_theme()` applies the colour before the background refresh and re-applies it afterwards.
- `[window]` gained `fullscreen`, which starts the app in full screen and takes precedence over `size_mode`.
- The output box only borrows the blank space above and below when even the minimum font size does not fit (`_OutputExpansion`), restoring its normal size for fewer names.
- The update window now shows the latest release notes (GitHub API `body` when available, otherwise the newest `doc/releasenote.md` section) instead of `history.md`; the UI widget `historyEdit` was renamed to `notesEdit`.
- Version bumped to 3.11.1; all three help/logic documents, the README, and the manifest were updated.

## 2026-10-27 / 3.11.0

### 已完成 / Completed

- 移除重複的背景示例資產 `ui/background-example.png` 與 `script/make_background_example.py`；`randname-bg-light` 直接使用既有的 `ui/randname-start.png`。
- 移除建置腳本、GitHub Actions 與 manifest 中對 `background-example.png` 的引用。
- 版本更新為 3.11.0，同步 README、manifest、三語邏輯文件與 `doc/releasenote.md`。
- 以本機 `gh` 將 17 個由 `github-actions[bot]` 建立的舊 Release body 更新為 `doc/releasenote.md` 對應版本內容。
- 更新 Release body 時保留原有的 `Built from commit: ...` 頁尾；`3.0.4`（作者 `HQZ-OhNone`）保持不變。
- `doc/releasenote.md` 新增 v3.11.0 中英雙語摘要，涵蓋背景主題、模糊方向、初始化、滑桿修正、固定尺寸最大化與 Windows 標題欄。

### 發現但未解決 / Found but unresolved

- 舊 Release notes 以本機 `gh` 更新完成，尚未在 GitHub Actions 發布流程中重複驗證。
- Windows DWM 標題欄與 Nuitka 打包仍需在 3.11.0 CI／Windows 實機確認。

### 驗證 / Verification

- `.venv/bin/python -m unittest discover -s script -p 'test_*.py'`：54 項通過。
- `gh api` 檢查 17 個 bot Release 均含 `### 中文` 與 `Built from commit:`，`3.0.4` body 未變。
- `python -m py_compile main.py lib/*.py script/*.py` 通過。
- `python -m json.tool doc/project-manifest.json` 通過。
- `git diff --check` 通過。

### English summary

- Removed the duplicate `ui/background-example.png` asset and `script/make_background_example.py`; `randname-bg-light` now uses the existing `ui/randname-start.png`.
- Removed all build-script, GitHub Actions, and manifest references to `background-example.png`.
- Bumped the version to 3.11.0 and synchronized README, manifest, all three logic documents, and `doc/releasenote.md`.
- Used the local `gh` CLI to replace the bodies of the 17 bot-created releases with the matching sections from `doc/releasenote.md`.
- Preserved each release's original `Built from commit: ...` footer; the user-written `3.0.4` release was left unchanged.
- Added the bilingual v3.11.0 section to `doc/releasenote.md`, covering the background theme, blur directions, initialization, slider fix, oversized fixed-window maximize, and Windows title bar.

## 2026-10-27 / 3.10.3

### 已完成 / Completed

- 修正多抽與減量抽數量滑桿：`_prepare_quantity_slider()` 改傳 `MODE_MULTI`／`MODE_LIFT`，拖動後數量、標籤與控制器同步更新。
- 新增主題背景圖層 `lib/BackgroundWidget.py`：中央內容區自動 cover 裁切，支援 contain/center/tile、pixmap 快取、六種模糊方向（uniform/horizontal/vertical/diagonal/center-out/out-center）與透明度/暗化。
- 背景設定只從 `config/theme.toml` 的 `[themes.<鍵名>.background]` 讀取；預設 `randname-dark` 不含背景，外觀不變。
- 新增範例主題 `randname-bg-light` 與 `ui/background-example.png`；`script/make_background_example.py` 可從 `ui/randname-start.png` 重新產生。
- 背景圖只覆蓋中央內容區；選單列與狀態列維持主題底色，並由背景圖層繪製上下漸層陰影。
- 新增「檔案 > 初始化」：清空 `doc/memory.json`、四模式數量回到 1、清除結果與滾動池、清理 Qt pixmap 快取；不清日誌，初始化動作寫入 `initialize` 日誌。
- `size_mode = "fixed"` 且尺寸大於可用螢幕時，啟動/重載會暫時最大化，不改寫配置；還原時使用不超出螢幕的尺寸。
- 新增 `lib/WindowTheme.py`：Windows 11 以 DWM caption/text/border color 跟隨主題，Windows 10 回退深淺色，非 Windows 無作用。
- 建置腳本、CI、manifest、三語說明與邏輯文件同步；版本更新為 3.10.3。

### 發現但未解決 / Found but unresolved

- Windows 11/10 的 DWM 標題欄行為僅以程式碼與非 Windows 回退測試驗證，尚未在實機 Windows 上確認。
- 背景圖漸層模糊只以離屏 Qt 測試渲染成功，尚未量測大尺寸圖片在低階設備上的即時效能。
- `script/make_background_example.py` 產生的示例圖目前為固定 1920×1080；未加入自動跟隨 DPI 或螢幕尺寸的變體。
- 本次未執行 Nuitka 打包與 GitHub Actions 實機發布驗證。

### 驗證 / Verification

- `.venv/bin/python -m unittest discover -s script -p 'test_*.py'`：54 項通過。
- `python -m py_compile` 檢查 `main.py`、`lib/BackgroundWidget.py`、`lib/WindowTheme.py`、`lib/ThemeManager.py`、`lib/StateManager.py` 與新測試腳本通過。
- `python -m json.tool doc/project-manifest.json` 通過。
- 離屏 Qt 實測：背景主題切換、六種模糊方向渲染、`randname-dark` 無背景、多抽/減量抽滑桿、初始化重置皆正常。
- `ui/Main.ui` 已用 `pyside6-uic` 重新產生 `lib/ui_main.py`。

### English summary

- Fixed the Multi and Lift quantity sliders by passing the canonical `MODE_MULTI`/`MODE_LIFT` keys to `_prepare_quantity_slider()`.
- Added `lib/BackgroundWidget.py` with cover/contain/center/tile fitting, cached rendering, six blur directions, opacity, dimming, and menu/status shadows.
- Background images are configured only through `[themes.<key>.background]` in `config/theme.toml`; `randname-dark` is unchanged by default.
- Added the `randname-bg-light` example theme, `ui/background-example.png`, and `script/make_background_example.py`.
- Added **File > Initialize**, which resets memory and all mode states to quantity 1, clears results and rolling pools, and preserves logs while logging the reset itself.
- Fixed-size windows larger than the available screen now start temporarily maximised without rewriting the configuration.
- Added `lib/WindowTheme.py` for DWM title-bar colours on Windows 11, with a Windows 10 light/dark fallback and a no-op on other platforms.
- Updated build scripts, CI, the manifest, help/logic documents, and the version to 3.10.3.

## 2026-10-27 / 3.10.2

### 已完成 / Completed

- 脚本整併：`build_linux.sh`、`build_windows.bat` 移至 `script/build.sh`、`script/build.bat`，两支脚本都会先切回仓库根目录，并补上 GPL 标头。
- 测试整併：6 支 unittest 迁入 `script/`，删除无引用的 `tests/config_49/` 夹具；`.gitignore` 移除 `test*` 与 `/tests/`，测试脚本可由 Git 追踪。
- 新增 `doc/project-manifest.json`，以机器可读 JSON 记录脚本、模块、文档、配置、工作流的功能、输入、输出、引用与读取策略。
- 新增 `script/last-history-reader.sh`，按条数截取最新历史到 `/tmp`，终端只输出路径、行数与标题。
- 新增 `doc/releasenote.md`：中英双语、最新版本置顶；依 `history.md` 与 git tag/commit 回填 3.0.4–3.10.1，并新增 3.10.2。
- GitHub Release job 增加 checkout 与 release note 截取步骤，改用 `body_path` 读取对应版本段落；缺少段落时使用后备下载说明。
- `AGENTS.md` 加入项目清单优先、测试脚本统一放 `script/`、必须以 `last-history-reader.sh` 读历史、release note 仅供 CI 读取等规则。
- 版本号更新为 `3.10.2`，README 同步。

### 发现但未解决 / Found but unresolved

- `script/build.bat` 仅做人工复核，未在 Windows 上实际运行。
- Release note 截取逻辑只在本机以 `awk` 验证，尚未在 GitHub Actions 中实际发布验证。
- 3.0.4–3.7.0 的 release note 只能从 tag 日期与 commit 说明还原，细节可能不完整。
- `script/config49.toml`、`script/name49.toml` 按要求保留，但仍被 `.gitignore` 忽略，未纳入版本库。
- 本次未进行 Nuitka 打包验证。

### 验证 / Verification

- `.venv/bin/python -m unittest discover -s script -p 'test_*.py'`：38 项通过。
- `bash -n script/build.sh`、`bash -n script/last-history-reader.sh` 通过。
- `python3 -m json.tool doc/project-manifest.json` 通过。
- `script/last-history-reader.sh` 默认与 `-n 1` 两种参数均正确生成 `/tmp` 输出。
- 以 3.10.2、3.9.1 等版本测试 release note `awk` 截取，段落边界正确。

### English summary

- Moved the build scripts to `script/build.sh` and `script/build.bat`; both now return to the repository root, and GPL headers were added.
- Moved all six unittest files into `script/` and removed the unused `tests/config_49/` fixtures; `.gitignore` no longer ignores test scripts.
- Added the machine-readable `doc/project-manifest.json` covering scripts, modules, documents, configuration, and workflows.
- Added `script/last-history-reader.sh`, which writes the newest history entries to `/tmp` and prints only the path, line count, and headings.
- Added bilingual `doc/releasenote.md` with the newest version first, reconstructed 3.0.4–3.10.1, and added 3.10.2.
- The GitHub Release job now checks out the repo, extracts the matching version section, and uses `body_path`, with a fallback body when no section exists.
- Updated `AGENTS.md` with manifest-first navigation, the `script/` test policy, the required history reader, and the CI-only release-notes rule.
- Bumped the version to `3.10.2` and synchronized README.
- Unresolved: the Windows batch script was only reviewed manually; the release-note extraction has not run in GitHub Actions; older release notes rely on commit messages; the 49-person fixtures remain ignored; no Nuitka packaging was run.

## 2026-10-25 / 3.10.1

### 已完成 / Completed

- 调查 3.10.0 打包 run 的全部 annotations：仅有 Node.js 20 弃用 warning 与 `ubuntu-latest` 迁移 notice，无其他步骤警告。
- 按官方 `action.yml` 升级所有 action 到 node24 版本：checkout v7.0.1、setup-python v7.1.0、cache v6.1.0、upload-artifact v7.0.2、download-artifact v8.0.2、action-gh-release v3.0.3。
- Ubuntu 任务固定为 `ubuntu-24.04`，避开 2026-10 至 2026-11 的 Ubuntu 26.04 迁移期。
- 提交信息改由 `COMMIT_MSG` 环境变量传入 shell，消除 actionlint 报告的脚本注入风险。
- `actionlint v1.7.12` 校验通过；版本更新到 3.10.1。

### 发现但未解决 / Found but unresolved

- 新 action 版本与 `ubuntu-24.04` 固定策略需在下一次带 `[upgrade]` 的正式打包中实机验证。
- `windows-latest` 仍使用 GitHub 托管标签，本次没有对应 notice，未固定具体版本。

### English summary

- Audited every annotation from the 3.10.0 build. Only Node.js 20 deprecation warnings and the `ubuntu-latest` migration notice appeared.
- Upgraded all actions to node24 releases based on their official `action.yml` files: checkout v7.0.1, setup-python v7.1.0, cache v6.1.0, upload-artifact v7.0.2, download-artifact v8.0.2, and action-gh-release v3.0.3.
- Pinned Ubuntu jobs to `ubuntu-24.04` during the Ubuntu 26.04 migration window.
- Passed the commit message through `COMMIT_MSG` to remove actionlint's script-injection warning.
- `actionlint v1.7.12` passes; version bumped to 3.10.1.

## 2026-10-25 / 3.10.0

### 已完成 / Completed

- 首次将 3.9.2–3.9.4 的累积改动合并发布到 `main`：数量滑条与启动最大化、检查更新窗口、姓名紧凑排版、固定资源路径、全量会话日志高亮与模式名称标准化。
- 检查更新窗口仅在发现新版本时启用「更新」，「手动查询」始终打开 GitHub Releases；修复 Pylance 类型警告并精简网络解析依赖。
- 发布版本号 `3.10.0`；README、三语逻辑文档与历史记录同步。

### 发现但未解决 / Found but unresolved

- 日志窗口仅显示当前运行会话，不回溯历史日志文件。
- 紧凑排版、触控滑条与高 DPI 仍需真实课堂投影环境验证。
- 本次由 GitHub Actions 构建发布，本地未验证打包成品。

### English summary

- Released the accumulated 3.9.2–3.9.4 changes on `main`: quantity sliders and maximum startup, update checker, compact name layout, fixed asset/document paths, full-session highlighted logs, and canonical mode names.
- The update dialog enables “Update” only when a newer release exists; “Manual check” always opens GitHub Releases. Pylance type warnings were removed and network parsing dependencies reduced.
- Version bumped to `3.10.0`; README, trilingual logic documents, and history are synchronized.

## 2026-10-25 / 3.9.4

### 已完成 / Completed

- 修复检查更新窗口的 Pylance `memoryview.decode` 类型警告：改用 `QJsonDocument.fromJson()` 直接解析网络响应。
- 精简 `UpdateDialog` 依赖：移除 `json`、`re`、`QFont` 与未使用的 `Qt`；手写版本号扫描、复用现有字体对象，并缓存 `QUrl`。
- 全项目未使用 import 扫描后仅清理 `UpdateDialog` 的 `Qt`；其余模块无需改动。
- 三语帮助、逻辑文档、README 与版本号同步到 `3.9.4`。

### 发现但未解决 / Found but unresolved

- 本环境未直接运行 Pylance/Pyright，仅以等价运行测试、`compileall` 与 AST 扫描验证。
- 未进行打包后的 Windows/Linux 成品验证。

### English summary

- Fixed the Pylance `memoryview.decode` warning by parsing the network response with `QJsonDocument.fromJson()`.
- Removed unused `json`, `re`, `QFont`, and `Qt` dependencies from the update dialog; added a manual version scanner, reused the existing font object, and cached `QUrl` values.
- An AST scan found no other unused imports; version references and documentation are synchronized to 3.9.4.

## 2026-10-25 / 3.9.3

### 已完成 / Completed

- 检查更新窗口仅在检测到新版本时启用“更新”按钮，并在“更新”与“确定”之间新增“手动查询”。
- “手动查询”始终可打开 GitHub Releases；修复更新窗口获取屏幕与解析网络的类型问题。
- 更新查询超时改为 `[update].timeout_ms` 配置，默认 15000 毫秒。
- 非滚动模式的姓名间距缩小；滚动模式的格子宽度按内容收拢并在大屏中居中，保持同一轮位置锁定。
- 移除 `[assets]`、`[paths]` 配置，图标、启动图、帮助、日志、记忆与许可证路径固定于代码。
- 日志等级只控制写入文件的详细度；程序日志窗口显示本次运行全部等级并在行首高亮。
- 模式名称统一为 `Multi`、`ScrollMulti`、`ScrollSingle`、`Single`、`Lift`、`ScrollLift`，同步代码标识符、语言键与文档。
- 修正 `config.toml` 的 `eont_size` 拼写；三语帮助、逻辑文档、README 与版本号同步到 `3.9.3`。

### 发现但未解决 / Found but unresolved

- 紧凑排版在不同字体与超长姓名下的视觉平衡仍需真实课堂投影环境确认。
- 日志窗口只保留当前进程记录；程序重启后无法在窗口内回溯历史日志文件。
- 本轮未运行打包后的成品验证，触控与高 DPI 仍需实机测试。

### English summary

- The update dialog now enables “Update” only when a newer release exists and adds a “Manual check” button between “Update” and “OK”; screen and network type issues are fixed.
- Added configurable update timeout (`[update].timeout_ms`, default 15 s), compact name layout, fixed asset/document paths, full-session log viewer with level highlighting, and canonical mode names throughout.
- Version bumped to 3.9.3; local tests pass, packaged binaries were not verified in this session.

## 2026-10-25 / 3.9.2

### 已完成 / Completed

- `[window].size_mode` 新增 `maximum`，启动时以最大化显示主窗口；刷新配置时同步应用。
- Multi、Lift、ScrollMulti、ScrollLift 四个模式新增数量纵向滑动条，范围为 1 到当前名单人数。
- 滑动条、增加/减少按钮、数量标签与滚动控制器统一同步；切换名单或刷新配置时自动夹紧数值。
- 滑动条支持触控位置换算，加大触控命中区，并保留鼠标点击与拖动。
- 关于菜单新增“检查更新”，弹出窗口用大字号显示检测状态。
- 检查更新通过 GitHub Releases API 异步查询，并展示 `history.md` 正文。
- 检查更新窗口提供“更新”（打开 Releases）与“确定”（关闭）按钮。
- 新增 `lib/UpdateDialog.py`、`ui/Update.ui`、`ui/TextViewer.ui`；文本查看器改用 `.ui` 构建。
- 构建脚本与 CI 改为遍历 `ui/*.ui` 自动生成 `lib/ui_*.py`，并允许打包 QtNetwork。
- 三语语言包、帮助、逻辑文档、README 与版本号同步到 `3.9.2`。
- 新增窗口最大化、数量同步与版本比较测试。

### 发现但未解决 / Found but unresolved

- GitHub API 的匿名请求存在速率限制，触发限制时只能提示用户手动查询。
- 触控滑动条与 `QScroller` 的真实设备手感仍需在触屏硬件上验证。
- 本轮仅做本地测试，未运行打包后的 Windows/Linux 成品验证。

### English summary

- Added `maximum` window size mode, four quantity sliders with touch support, an update checker dialog backed by the GitHub Releases API, and complete `.ui`-based window construction.
- Build scripts now compile every `ui/*.ui` automatically and keep QtNetwork enabled.
- Version bumped to 3.9.2; local tests pass, packaged binaries not verified in this session.

## 2026-10-18 / 3.9.1

### 已完成 / Completed

- 将 4 个输出框 `.ui` 字号由 30 调整为 33，并用 `pyside6-uic` 重新生成对应的 `lib/ui_*.py`。
- 同步将 `config/config.toml`、`.config.default.toml`、`BUILTIN_CONFIG` 与 `OutputView` fallback 的 `display_font_size` 改为 33，确保运行期实际生效。
- 将 `tests/` 加入 `.gitignore`，并用 `git rm --cached -r tests` 从新提交取消追踪；本机测试文件保留，历史提交不变。
- 更新 README、三语言业务逻辑文档与本历史文件。
- 版本号更新为 `3.9.1`。

### 验证 / Verification

- 本机 28 项测试通过。
- `pyside6-uic` 生成结果只包含预期字号变化。
- Python 编译检查通过。

### English summary

- Raised all four output-label `.ui` font sizes from 30 to 33 and regenerated
  the corresponding `lib/ui_*.py` files with `pyside6-uic`.
- Synchronized `[ui].display_font_size` to 33 in `config/config.toml`,
  `.config.default.toml`, `BUILTIN_CONFIG`, and the `OutputView` fallback so
  the runtime actually uses it.
- Added `tests/` to `.gitignore` and untracked it in the new commit with
  `git rm --cached -r tests`; local test files remain and history is unchanged.
- Updated README, all three logic documents, and this history file.
- Version is now `3.9.1`.

## 2026-10-18 / 3.8.4

### 已完成 / Completed

- 删除记忆配置功能：启动时不再从 `doc/memory.json` 恢复主题、名单、日志等级、模式、语言、数量或窗口尺寸。
- 启动界面统一按配置档读取：主题取 `theme.toml` 的 `default`，语言取 `language.toml` 的 `preferred`，名单、模式、日志等级和窗口尺寸取 `config.toml`，数量从 1 开始。
- 移除 `[app].remember_preferences`、`[window].remember_size`，以及窗口尺寸防抖保存、关闭保存和启动恢复。
- 记忆文件只保存 `last_results`；旧档中的 `preferences`、`loaded_config` 在读取和导入时被忽略，导出也不再包含。
- 保留“文件 > 导入记忆...”与“导出记忆...”的结果导入/导出能力。
- 新增 `SlotOutputView`、`_SlotGrid`、`choose_slot_layout()`：滚动多抽与滚动减量抽使用固定格子。
- 第一次抽取按人数与输出框比例确定格子位置；6 人宽框通常为 2 列 × 3 栏，文字居中。
- 锁定后滚动 tick 只更新文字，已固定名字不移动；名字过长时自动重排列数/行数/字号并重新锁定。
- 下一轮抽取、更改数量、重置或导入结果时清除布局锁定。
- 更新记忆、配置、输出框测试；全部 28 项测试通过。
- 更新三语言帮助、三语言业务逻辑文档和 README。
- 版本号更新为 `3.8.4`。

### 发现但未解决 / Found but unresolved

- 固定格子的“过长”判断按当前滚动帧进行：临时滚过的长名字也可能触发一次全盘重排，之后保持锁定。
- 极长姓名在最小字号下仍可能在格子内换行，格子高度不足时可能被裁切，需要在真实字体与窗口尺寸下继续验证。
- 未在真实触摸屏上验证固定格子刷新时的视觉稳定性。

### English summary

- Removed memory-based configuration. Startup now reads theme from `theme.toml`,
  language from `language.toml`, and roster/mode/log level/window size from
  `config.toml`; quantities always start at 1.
- Removed `[app].remember_preferences`, `[window].remember_size`, window-size
  debounce/close saving, and startup restore.
- The memory file now stores only `last_results`. Legacy `preferences` and
  `loaded_config` are ignored on load/import and omitted from exports. Result
  import/export is retained.
- Added fixed-slot `SlotOutputView` for Rolling Multi and Rolling Elimination.
  The first draw decides positions, ticks only change text, and an overlong
  name triggers a re-layout that is then locked.
- The next draw, quantity change, reset, or result import clears the layout
  lock.
- Updated tests, all three help files, all three logic documents, README, and
  bumped the version to `3.8.4`.
- Unresolved: transient long rolling names can trigger one global re-layout;
  extreme names may still wrap or clip inside a slot; real-device touch
  stability was not tested.

## 2026-10-18 / 3.8.3

### 已完成 / Completed

- 启动画面版本号改为按图片宽度自动缩放：以 100px 探针字体测量 `v3.8.3` 宽度，再按图片宽度的三分之一反推像素字号。
- 新增 `_splash_version_pixel_size()`；无固定最小字号跳变，非法输入回退为 1px。
- 版本号文字固定为纯白色 `#FFFFFF`，保留黑色半透明阴影以增强对比度。
- 改为按基线定位，版本号紧贴右下角；边距和阴影偏移按图片尺寸等比缩放。
- 移除 `[splash].version_font_size` 和 `[splash].version_color`；旧配置中的这两个键会被忽略。
- `tests/test_config.py` 增加字号换算与非法值测试。
- 版本号更新为 `3.8.3`，同步 README 与三语言业务逻辑文档。
- 新增 `AGENTS.md`；删除已不再使用的开发检查脚本 `checks/verify_fixes.py`。

### English summary

- The splash version now scales from the image width: a 100px probe font
  measures `v3.8.3`, then the pixel size is derived from one third of the image
  width.
- Added `_splash_version_pixel_size()`; there is no fixed minimum-size jump,
  and invalid input falls back to 1px.
- The version text is always pure white `#FFFFFF`; the translucent black shadow
  remains for contrast.
- Baseline positioning keeps the version tight to the bottom-right corner;
  margins and shadow offset scale with the image.
- Removed `[splash].version_font_size` and `[splash].version_color`; older
  configuration keys are ignored.
- Added font-size conversion tests to `tests/test_config.py`.
- Bumped the version to `3.8.3` and updated README plus all three logic docs.
- Added `AGENTS.md`; removed the unused development check script
  `checks/verify_fixes.py`.

### 发现但未解决 / Found but unresolved

- 字号按字体度量换算，不同平台字体渲染可能存在 1-2px 的可见宽度差异；仍需在 Windows 与真实高分屏确认。
- 旧 `doc/memory.json` 仍保留 `version_font_size`、`version_color` 键，按运行期文件处理，不主动清除。
- 移除固定字号/颜色配置后，用户无法再通过配置微调版本号外观；这是本次需求的有意取舍。
- `checks/verify_fixes.py` 删除后，旧的开发回归脚本不可用；常规回归统一使用 `tests/`。

### 验证 / Verification

- `python -m compileall main.py lib tests` 通过。
- `QT_QPA_PLATFORM=offscreen python -m unittest discover -s tests`：24 项通过。
- 离屏渲染 1000×500、480×240、250×125 启动图：文字宽度比例分别为
  0.338、0.338、0.340；右边距 9/4/1px，底边距 9/4/2px。
- 1000×500 预览图中版本号为纯白，位于右下角且未裁切。
- 仍需在真实 Windows/Linux 高分屏确认字体渲染与视觉比例。

## 2026-10-18 / 3.8.2

### 已完成 / Completed

- 修复启动画面在 Wayland 下一闪而过：`mode = 1` 时不再提前显示主窗口，等 `duration_ms` 剩余时间到后才 `window.show()` 并关闭启动画面。
- 新增 `_splash_wait_ms()`；`mode = 0` 仍是主窗口就绪即关闭。
- 记忆偏好只保留主题、名单、日志等级和窗口尺寸；模式、语言和数量每次启动回到配置默认值。
- 新增 `_startup_preferences()` 过滤旧记忆；`_current_preferences()` 不再写入语言、模式和数量。
- `remember_preferences` 仍作为总开关，`false` 时忽略主题/名单/日志等级，窗口尺寸仍由 `remember_size` 控制。
- 版本号更新为 `3.8.2`。

### English summary

- Fixed the splash flashing by on Wayland: with `mode = 1` the main window is
  no longer shown early; it waits for the remaining `duration_ms`, then calls
  `window.show()` and closes the splash.
- Added `_splash_wait_ms()`; `mode = 0` still closes as soon as the window is
  ready.
- Memory preferences now keep only theme, roster, log level, and window size;
  mode, language, and quantities return to configuration defaults every startup.
- Added `_startup_preferences()` to filter old memory, and
  `_current_preferences()` no longer writes language, mode, or quantities.
- `remember_preferences` remains the master switch; `false` ignores theme,
  roster, and log level while `remember_size` still works independently.
- Bumped the version to `3.8.2`.

### 发现但未解决 / Found but unresolved

- 旧 `doc/memory.json` 仍保留 `language`、`mode`、`quantities` 键，按要求不主动清除；这些键启动时被忽略。
- Wayland 下启动画面位置由合成器决定，`move()` 不保证居中。
- 启动画面点击不能跳过等待；如有需要可后续增加点击提前显示主窗口。
- 启动画面被其它置顶窗口遮挡时仍需实机确认。

### 验证 / Verification

- `QT_QPA_PLATFORM=offscreen python -m unittest discover -s tests` 通过。
- 离屏计时探针：`QSplashScreen.show` 后约 4 秒才出现 `QMainWindow.show`，随后 `splash.finish`。
- 启动偏好过滤测试覆盖保留项、忽略项和 `remember_preferences = false`。
- 仍需在真实 Wayland 桌面确认启动画面完整停留 `duration_ms`。

## 2026-10-18 / 3.8.1

### 已完成 / Completed

- 修复输出框过小：`OutputView` 改用 `Expanding` 并保留 160 水平 stretch，恢复占满窗口的显示区域。
- 输出框始终保持 `wordWrap=True`，长姓名不会重新撑大窗口。
- 状态栏改为左对齐容器，临时消息与模式/名单/数量/主题/语言/日志/版本统一左对齐。
- 移除对 `QStatusBar.showMessage()` 的依赖，避免临时消息隐藏状态栏信息。
- “关于 > 反馈”改为二级菜单：
  - GitHub Issues；
  - Email（调用系统邮件客户端）。
- 邮件客户端无法唤起时弹窗显示 `ohnone_hqz@outlook.com`。
- 版本号更新为 `3.8.1`。

### English summary

- Fixed the tiny output box by restoring `Expanding` size policy and the 160
  horizontal stretch; long names still cannot resize the window.
- Left-aligned the status bar with a full-width container and a custom temporary
  message label instead of `QStatusBar.showMessage()`.
- Added a Feedback submenu with GitHub Issues and Email; email falls back to an
  information dialog showing the address when no mail client can be opened.
- Bumped the version to `3.8.1`.

### 发现但未解决 / Found but unresolved

- 邮件客户端能否成功唤起取决于系统 `mailto:` 关联，需要在 Windows/Linux 实机验证。
- 状态栏信息较多时，窄窗口仍可能显得拥挤；可继续用 `[statusbar]` 隐藏部分字段。
- 触屏滚动与超长姓名裁切仍需实机验证。

### 验证 / Verification

- `python -m compileall main.py lib tests` 通过。
- `QT_QPA_PLATFORM=offscreen python -m unittest discover -s tests`：19 项通过。
- 离屏窗口 1000px 宽时，输出框宽度恢复为约 718px，不再是 80px。
- 状态栏容器占满宽度，临时消息和信息标签从左侧开始排列。
- 三语言反馈菜单均显示 GitHub Issues / Email（或对应译名）。
- 模拟邮件客户端失败时，弹窗显示 `ohnone_hqz@outlook.com`。
- 仍需实机验证系统 `mailto:` 关联和真实窗口主题效果。

## 2026-10-18 / 3.8.0

### 已完成 / Completed

- 修复滚动多抽窗口闪动：输出框改为固定窗口内自适应，内容不再撑大窗口。
- 修复导入 memory 后窗口异常拉宽：导入只回填显示，不再 resize。
- 修复 memory 字典内容被打印到输出框：统一从 `outdict` 提取姓名。
- 所有模式共用 `lib/OutputView.py`：单行 -> 多行 -> 本次抽取缩小字号。
- 滚动模式在每轮开始时锁定字号，避免 tick 过程中字号抖动。
- 主窗口允许用户拉伸；尺寸 450ms 防抖写入 memory，关闭/最大化状态变化时也保存。
- 下次启动恢复 memory 中的窗口尺寸，并夹紧到当前屏幕可用区域。
- 状态栏右侧增加模式、名单、数量、主题、语言、日志等级、版本。
- memory 增加 `preferences`：主题、语言、名单、模式、日志等级、数量、窗口尺寸。
- 启动时优先使用 memory 中的有效偏好；`[app].remember_preferences` 可关闭。
- 关于菜单增加“反馈”，打开 GitHub Issues；仓库/反馈地址硬编码在 `main.py`。
- 新增 `Single` 菜单别名：切到多抽并设数量 1，不新增页面。
- 删除 `ScrollSingle` 页面/控制器/编译产物；菜单“滚动单抽”改为滚动多抽数量 1。
- 新增 `ScrollLift`（滚动减量抽）：跨轮剩余池、重置、结果含 `Liftdict`。
- 新增只读、实时刷新、非模态、触屏友好的内部文本查看器。
- 帮助、许可证、程序日志统一走 `TextViewerDialog`。
- 启动画面改用 `ui/randname-start.png`，删除 v3.6/v3.7 旧图，右下角动态绘制 `v3.8.0`。
- 版本号集中到 `lib/version.py`，当前 `3.8.0`。
- `config/config.toml`、`.config.default.toml` 重构并补充面向新手的注释。
- 删除配置中的 `repository_url`、`feedback_url`、`app.theme`、`app.language`、`[scroll_single]`；
  代码保留旧键兼容。
- 英文模式名去掉 draw 并首字母大写：Multi、Single、Elimination、Rolling Single、
  Rolling Multi、Rolling Elimination。
- 删除 README 的 TODO/未来开发内容，更新帮助、README、构建脚本和 CI。
- 业务逻辑文档更名并多语言化：
  - `doc/logic_zh_CN.md`
  - `doc/logic_zh_TW.md`
  - `doc/logic_en_US.md`
- 新增本 `doc/history.md`。
- 新增 `tests/` 下的输出、记忆、配置、滚动减量抽测试。

### 发现但未解决 / Found but unresolved

- 触屏拖动滚动依赖 `QScroller`，需要在真实触屏设备上验证手感与手势冲突。
- 极长单个姓名在最小字号下仍可能超过输出框宽度；当前回退为 Qt 字符间换行，
  仍可能被裁切。
- 滚动模式在每轮开始时按当时的输出框尺寸锁定字号；若用户在滚动过程中拉伸窗口，
  锁定字号要到下一轮才重新计算。
- 模式菜单的 QAction 仍未加入 `QActionGroup`，可能出现多个勾选态；程序以
  `current_mode` 和当前页面为准。
- `_startup_file_check()` 的 `required` 仍恒为空，致命启动检查分支不可达。
- 导入 memory 中的偏好按设计在下次启动生效，不在当前会话立即切换主题/语言；
  若用户期望立即切换，需要增加确认对话框。
- 旧版 memory 中的 `ScrollSingle` 结果会被忽略，不迁移到 `ScrollMulti`。
- 窗口位置（x/y）未持久化，只持久化宽高和最大化状态。
- 状态栏字段较多，窄窗口可能拥挤；可通过 `[statusbar]` 隐藏部分字段。
- 翻译文件已同步键位，但仍建议由母语使用者校对文案。
- 本地未执行 Nuitka 完整打包；只验证了源码运行、`pyside6-uic` 编译和离屏启动。
- `doc/log.log`、`doc/memory.json` 为运行时文件，已加入 `.gitignore`；测试期间的
  写入不应提交。

### English summary / 英文摘要

- Completed: fixed rolling-window flicker and memory-import widening/raw dict output;
  added shared auto-fit output; resizable persisted window; expanded status bar;
  memory preferences; Single/Rolling Single aliases; new Rolling Elimination mode;
  live read-only viewer; new splash image with dynamic version; simplified and
  documented configuration; multilingual logic docs; tests.
- Unresolved: real-device touch testing; extreme single-name clipping; locked font
  is not recalculated when the window is resized mid-round; mode actions are not
  in a QActionGroup; `required` startup check is still always empty; imported
  preferences apply on the next startup by design; legacy ScrollSingle results are
  not migrated; window position is not persisted; status bar may crowd narrow
  windows; native translation review; full Nuitka packaging not run locally.
- Verified: compileall; 17 offscreen unit tests; offscreen startup; 900×650 window
  stayed fixed with long names; alias switching; Rolling Elimination pool reduced
  from 9 to 7 after drawing two names; status bar fields; generated UI modules.

### 验证 / Verification

- `python -m compileall main.py lib` 通过。
- `QT_QPA_PLATFORM=offscreen python -m unittest discover -s tests`：17 项测试通过。
- `QT_QPA_PLATFORM=offscreen` 离屏启动主窗口通过。
- 长姓名测试：窗口尺寸保持 900×650，输出字号自动降到下限并换行。
- 单抽/滚动单抽别名切换通过。
- ScrollLift 首轮抽取 2 人后，剩余池从 9 变为 7。
- 状态栏显示模式、名单、数量、主题、语言、日志等级、版本。
- `pyside6-uic` 重新生成 `lib/ui_*.py`，删除 `ui_widgetscrollsingle.py`。
- 仍需手动验证：真实桌面主题/字体、触屏滚动、启动画面版本号位置、日志实时刷新、
  导入/导出对话框、Nuitka 打包。
