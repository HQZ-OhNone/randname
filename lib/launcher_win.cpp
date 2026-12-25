/*
 * Copyright (C) 2026 HQZ-OhNone <ohnone_hqz@outlook.com>
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

/*
 * 独立 splash 启动器（Windows 原型，实验性，默认发布入口仍是 randname.exe）。
 *
 * 目标：在 Python/Qt 初始化之前用原生 Win32+GDI+ 立即显示启动画面，
 * 缩短老设备的体感启动时间。流程：
 *   1. 按自身目录解析同目录 randname.exe 与 ui\randname-start.png；
 *   2. 创建命名事件（名含启动器 PID），通过 RANDNAME_READY_EVENT 传给子进程；
 *   3. WS_POPUP 置顶窗口居中绘制启动图；
 *   4. 事件置位、子进程退出或 60 秒超时后关闭 splash（点击/ Esc 也可提前关闭）；
 *   5. 继续等待子进程退出并透传退出码。
 *
 * 编译（VS 开发者命令提示符，MSVC；文件是 C++，勿改回 .c 否则 gdiplus.h 报错）：
 *   rc /nologo /I . /fo launcher_win.res lib\launcher_win.rc
 *   cl /nologo /O2 /utf-8 /DUNICODE /D_UNICODE /Fe:"randname launcher.exe" lib\launcher_win.cpp
 *      launcher_win.res user32.lib gdi32.lib gdiplus.lib /link /SUBSYSTEM:WINDOWS
 */

#include <windows.h>
#include <gdiplus.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

using namespace Gdiplus;

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "gdiplus.lib")

#define SPLASH_TIMEOUT_MS 60000
#define WM_APP_SHUTDOWN (WM_APP + 1)
#define IDI_LAUNCHER_ICON 1 /* 与 launcher_win.rc 的图标资源 ID 一致。 */
#define LAUNCHER_MAX_EDGE 500 /* 启动图任意一边的最大像素，保证大屏观感统一。 */

/* 从 config/config.toml 的 [splash] 读取的尺寸设置（缺省值与 main.py 一致）。 */
struct SplashConfig {
    int fixed;
    int width;
    int height;
    double ratio;
    double aspect;
};

static void trim_ascii(char *text)
{
    char *start = text;
    while (*start != '\0' && isspace((unsigned char)*start)) {
        start++;
    }
    if (start != text) {
        memmove(text, start, strlen(start) + 1);
    }
    size_t len = strlen(text);
    while (len > 0 && isspace((unsigned char)text[len - 1])) {
        text[--len] = '\0';
    }
}

/* 只扫描 [splash] 节，解析失败或文件不存在时返回 0（调用方保留默认值）。 */
static int parse_splash_config(const WCHAR *path, SplashConfig *cfg)
{
    FILE *fp = _wfopen(path, L"rb");
    if (fp == NULL) {
        return 0;
    }
    char line[2048];
    int in_splash = 0;
    while (fgets(line, sizeof(line), fp) != NULL) {
        char *hash = strchr(line, '#');
        if (hash != NULL) {
            *hash = '\0';
        }
        trim_ascii(line);
        if (line[0] == '\0') {
            continue;
        }
        if (line[0] == '[') {
            char *end = strchr(line, ']');
            if (end != NULL) {
                *end = '\0';
            }
            in_splash = (strcmp(line + 1, "splash") == 0);
            continue;
        }
        if (!in_splash) {
            continue;
        }
        char *eq = strchr(line, '=');
        if (eq == NULL) {
            continue;
        }
        *eq = '\0';
        char *key = line;
        char *val = eq + 1;
        trim_ascii(key);
        trim_ascii(val);
        if (strcmp(key, "size_mode") == 0) {
            if (val[0] == '"') {
                char *quote = strrchr(val + 1, '"');
                if (quote != NULL) {
                    *quote = '\0';
                }
                cfg->fixed = (strcmp(val + 1, "fixed") == 0);
            } else {
                cfg->fixed = (strcmp(val, "fixed") == 0);
            }
        } else if (strcmp(key, "width") == 0) {
            cfg->width = atoi(val);
        } else if (strcmp(key, "height") == 0) {
            cfg->height = atoi(val);
        } else if (strcmp(key, "screen_ratio") == 0) {
            cfg->ratio = atof(val);
        } else if (strcmp(key, "aspect_ratio") == 0) {
            cfg->aspect = atof(val);
        }
    }
    fclose(fp);
    return 1;
}

static void load_splash_config(const WCHAR *dir, SplashConfig *cfg)
{
    WCHAR path[2 * MAX_PATH];
    swprintf_s(path, 2 * MAX_PATH, L"%s\\config\\config.toml", dir);
    if (!parse_splash_config(path, cfg)) {
        swprintf_s(path, 2 * MAX_PATH, L"%s\\.config.default.toml", dir);
        parse_splash_config(path, cfg);
    }
}

/* 按配置计算显示尺寸：与 main.py _configured_size 同语义，并按比例适配原图，
 * 同时把任意一边限制在 LAUNCHER_MAX_EDGE 内，避免大屏上过大。 */
static void compute_launcher_size(const SplashConfig *cfg, int sw, int sh,
                                  int img_w, int img_h, int *out_w, int *out_h)
{
    double box_w;
    double box_h;
    if (cfg->fixed && cfg->width > 0 && cfg->height > 0) {
        box_w = cfg->width;
        box_h = cfg->height;
    } else {
        double ratio = cfg->ratio;
        if (!(ratio >= 0.05)) {
            ratio = 0.05;
        }
        if (ratio > 1.0) {
            ratio = 1.0;
        }
        double aspect = cfg->aspect;
        if (!(aspect >= 0.1)) {
            aspect = 0.1;
        }
        box_w = sw * ratio;
        box_h = box_w / aspect;
        if (box_h > sh * ratio) {
            box_h = sh * ratio;
            box_w = box_h * aspect;
        }
    }
    double limit_w = sw * 0.9;
    double limit_h = sh * 0.9;
    if (limit_w > LAUNCHER_MAX_EDGE) {
        limit_w = LAUNCHER_MAX_EDGE;
    }
    if (limit_h > LAUNCHER_MAX_EDGE) {
        limit_h = LAUNCHER_MAX_EDGE;
    }
    if (box_w > limit_w) {
        box_w = limit_w;
    }
    if (box_h > limit_h) {
        box_h = limit_h;
    }
    if (box_w < 1.0) {
        box_w = 1.0;
    }
    if (box_h < 1.0) {
        box_h = 1.0;
    }
    int w = (int)box_w;
    int h = (int)box_h;
    if (img_w > 0 && img_h > 0) {
        double scale = box_w / img_w;
        if (box_h / img_h < scale) {
            scale = box_h / img_h;
        }
        w = (int)(img_w * scale + 0.5);
        h = (int)(img_h * scale + 0.5);
        if (w < 1) {
            w = 1;
        }
        if (h < 1) {
            h = 1;
        }
        if (w > (int)box_w) {
            w = (int)box_w;
        }
        if (h > (int)box_h) {
            h = (int)box_h;
        }
        if (w > LAUNCHER_MAX_EDGE) {
            w = LAUNCHER_MAX_EDGE;
        }
        if (h > LAUNCHER_MAX_EDGE) {
            h = LAUNCHER_MAX_EDGE;
        }
    }
    *out_w = w;
    *out_h = h;
}

static Image *g_image = NULL; /* 启动图，加载失败为 NULL。 */
static int g_img_w = 0;
static int g_img_h = 0;
static int g_ready = 0;        /* 主窗口已就绪（或用户关闭/超时）。 */
static DWORD g_child_code = 0;

/* 客户区全部绘制启动图（缩放到窗口尺寸）。 */
static void on_paint(HWND hwnd)
{
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);
    if (g_image != NULL) {
        Graphics graphics(hdc);
        graphics.SetInterpolationMode(InterpolationModeHighQualityBicubic);
        RECT rc;
        GetClientRect(hwnd, &rc);
        graphics.DrawImage(g_image, 0, 0, rc.right, rc.bottom);
    }
    EndPaint(hwnd, &ps);
}

static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_PAINT:
        on_paint(hwnd);
        return 0;
    case WM_LBUTTONDOWN:
    case WM_CLOSE:
        /* 点击或关闭窗口只结束 splash，不影响子进程。 */
        PostMessageW(hwnd, WM_APP_SHUTDOWN, 0, 0);
        return 0;
    case WM_KEYDOWN:
        if (wp == VK_ESCAPE) {
            PostMessageW(hwnd, WM_APP_SHUTDOWN, 0, 0);
            return 0;
        }
        break;
    case WM_APP_SHUTDOWN:
        return 0; /* 由主循环检测 g_ready 后统一收尾。 */
    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

/* 当前进程环境写入/删除变量；NULL 值表示删除。 */
static void set_launcher_env(const WCHAR *key, const WCHAR *value)
{
    if (value != NULL) {
        SetEnvironmentVariableW(key, value);
    } else {
        SetEnvironmentVariableW(key, NULL);
    }
}

int WINAPI wWinMain(HINSTANCE hinst, HINSTANCE prev, LPWSTR cmdline, int show)
{
    (void)prev;
    (void)cmdline;
    (void)show;

    /* 解析同目录的 randname.exe 与启动图。 */
    WCHAR dir[MAX_PATH];
    DWORD len = GetModuleFileNameW(NULL, dir, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) {
        return 1;
    }
    for (WCHAR *p = dir + len; p > dir; --p) {
        if (*p == L'\\') {
            *p = L'\0';
            break;
        }
    }
    WCHAR app[2 * MAX_PATH];
    WCHAR splash[2 * MAX_PATH];
    swprintf_s(app, 2 * MAX_PATH, L"%s\\randname.exe", dir);
    swprintf_s(splash, 2 * MAX_PATH, L"%s\\ui\\randname-start.png", dir);
    if (GetFileAttributesW(app) == INVALID_FILE_ATTRIBUTES) {
        MessageBoxW(NULL, L"启动器旁未找到 randname.exe。", L"randname", MB_OK | MB_ICONERROR);
        return 1;
    }

    /* 命名事件：主程序 reveal_window 后用 ctypes SetEvent 通知。 */
    WCHAR event_name[64];
    swprintf_s(event_name, 64, L"Local\\randname-shown-%lu", GetCurrentProcessId());
    HANDLE event = CreateEventW(NULL, TRUE, FALSE, event_name);

    /* 通过进程环境继承传给子进程（CreateProcessW 传 NULL 环境即继承）。
     * 注意：不能用手工拼接的环境块——曾把条目写在块结束符之后导致变量丢失。 */
    if (event != NULL) {
        set_launcher_env(L"RANDNAME_READY_EVENT", event_name);
    }
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    ZeroMemory(&pi, sizeof(pi));
    BOOL ok = CreateProcessW(app, NULL, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi);
    if (event != NULL) {
        set_launcher_env(L"RANDNAME_READY_EVENT", NULL); /* 不污染本进程环境。 */
    }
    if (!ok) {
        MessageBoxW(NULL, L"无法启动 randname.exe。", L"randname", MB_OK | MB_ICONERROR);
        if (event != NULL) {
            CloseHandle(event);
        }
        return 1;
    }

    /* GDI+ 加载启动图（失败则不建窗口，仅静默等待）。 */
    ULONG_PTR token = 0;
    GdiplusStartupInput startup_input;
    HWND hwnd = NULL;
    if (GdiplusStartup(&token, &startup_input, NULL) == Ok) {
        Image *image = Image::FromFile(splash);
        if (image != NULL && image->GetLastStatus() == Ok && image->GetWidth() > 1
            && image->GetHeight() > 1) {
            g_image = image;
            g_img_w = (int)image->GetWidth();
            g_img_h = (int)image->GetHeight();
        } else if (image != NULL) {
            delete image;
        }
    }
    if (g_image != NULL) {
        /* 必须用 WNDCLASSEXW 才有 hIconSm（WNDCLASSW 无此成员）。 */
        WNDCLASSEXW wc;
        ZeroMemory(&wc, sizeof(wc));
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = wnd_proc;
        wc.hInstance = hinst;
        wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
        wc.hIcon = LoadIconW(hinst, MAKEINTRESOURCEW(IDI_LAUNCHER_ICON));
        wc.hIconSm = (HICON)LoadImageW(hinst, MAKEINTRESOURCEW(IDI_LAUNCHER_ICON),
                                       IMAGE_ICON, GetSystemMetrics(SM_CXSMICON),
                                       GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR);
        wc.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
        wc.lpszClassName = L"RandnameSplashLauncher";
        RegisterClassExW(&wc);
        int sw = GetSystemMetrics(SM_CXSCREEN);
        int sh = GetSystemMetrics(SM_CYSCREEN);
        SplashConfig cfg = { 0, 0, 0, 0.25, 2.0 };
        load_splash_config(dir, &cfg);
        int w = 480;
        int h = 240;
        compute_launcher_size(&cfg, sw, sh, g_img_w, g_img_h, &w, &h);
        hwnd = CreateWindowExW(WS_EX_TOPMOST, wc.lpszClassName, L"randname", WS_POPUP,
                               (sw - w) / 2, (sh - h) / 2, w, h, NULL, NULL, hinst, NULL);
        if (hwnd != NULL) {
            /* 显式设置大小图标，确保工作列/Alt-Tab 显示 randname1 图标。 */
            if (wc.hIcon != NULL) {
                SendMessageW(hwnd, WM_SETICON, ICON_BIG, (LPARAM)wc.hIcon);
            }
            if (wc.hIconSm != NULL) {
                SendMessageW(hwnd, WM_SETICON, ICON_SMALL, (LPARAM)wc.hIconSm);
            }
            ShowWindow(hwnd, SW_SHOWNORMAL);
            UpdateWindow(hwnd);
        }
    }

    /* 等待「事件 / 子进程退出 / 用户关闭 / 超时」，期间维持窗口消息泵。 */
    ULONGLONG start = GetTickCount64();
    HANDLE objs[2];
    int obj_count = 0;
    if (event != NULL) {
        objs[obj_count++] = event;
    }
    objs[obj_count++] = pi.hProcess;
    while (!g_ready) {
        ULONGLONG used = GetTickCount64() - start;
        DWORD slice = used >= SPLASH_TIMEOUT_MS ? 0 : (DWORD)(SPLASH_TIMEOUT_MS - used);
        DWORD r = MsgWaitForMultipleObjects((DWORD)obj_count, objs, FALSE, slice, QS_ALLINPUT);
        if (r == WAIT_TIMEOUT || r == WAIT_FAILED) {
            /* WAIT_FAILED 时若不管会空转占满 CPU；按超时处理直接关 splash。 */
            break;
        }
        if (r >= WAIT_OBJECT_0 && r < WAIT_OBJECT_0 + (DWORD)obj_count) {
            break; /* 事件置位或子进程退出（含重复实例快速退出）。 */
        }
        MSG msg;
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                g_ready = 1;
                break;
            }
            if (msg.message == WM_APP_SHUTDOWN) {
                g_ready = 1; /* 只关 splash，继续等待子进程。 */
                continue;
            }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    if (hwnd != NULL) {
        DestroyWindow(hwnd);
    }
    if (g_image != NULL) {
        delete g_image;
        GdiplusShutdown(token);
    }

    /* splash 关闭后仍等待子进程退出，透传其退出码。 */
    WaitForSingleObject(pi.hProcess, INFINITE);
    GetExitCodeProcess(pi.hProcess, &g_child_code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    if (event != NULL) {
        CloseHandle(event);
    }
    UnregisterClassW(L"RandnameSplashLauncher", hinst);
    return (int)g_child_code;
}
