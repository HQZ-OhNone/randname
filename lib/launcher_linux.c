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
 * 独立 splash 启动器（Linux 原型，实验性，默认发布入口仍是 randname）。
 *
 * 目标：在 Python/Qt 初始化之前用原生代码立即显示启动画面，缩短体感启动时间。
 * 流程：
 *   1. 按自身目录解析同目录的 randname、ui/randname-start.png 与 ui/randname1.png；
 *   2. 建立管道并通过 RANDNAME_READY_FD 传给子进程，fork+execv 启动主程序；
 *   3. X11 override-redirect 窗口居中显示（Wayland 桌面经 XWayland 同样工作，
 *      如 KDE 的 DISPLAY=:0）；无 DISPLAY 时降级为透明转发；
 *   4. 收到就绪字节、子进程退出或 60 秒超时后关闭 splash；
 *   5. 继续等待子进程退出并透传退出码（AppImage 下必须保持挂载存活）。
 *
 * 说明：曾实现原生 Wayland（xdg-shell 全屏 toplevel）路径，但合成器对启动期
 *   configure 尺寸的处理不可控（空白窗/级联位置），3.12.8 起放弃，统一走 X11。
 *
 * 编译：gcc -O2 -o randname-launcher lib/launcher_linux.c -lX11 -lpng
 */


#include <poll.h>
#include <png.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>


#define SPLASH_TIMEOUT_MS 60000
#define LAUNCHER_MAX_EDGE 500 /* 启动图任意一边的最大像素，保证大屏观感统一。 */

/* 从 config/config.toml 的 [splash] 读取的尺寸设置（缺省值与 main.py 一致）。 */
typedef struct {
    int fixed;
    int width;
    int height;
    double ratio;
    double aspect;
} SplashConfig;

/* 当前毫秒时刻（单调时钟）。 */
static long now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

/* 读取 PNG 并转换为 32 位 RGBA 平铺缓冲；失败返回 NULL。 */
static unsigned char *load_png_rgba(const char *path, int *width, int *height)
{
    FILE *fp = fopen(path, "rb");
    if (fp == NULL) {
        return NULL;
    }
    unsigned char sig[8];
    if (fread(sig, 1, 8, fp) != 8 || png_sig_cmp(sig, 0, 8) != 0) {
        fclose(fp);
        return NULL;
    }
    png_structp png = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    png_infop info = png_create_info_struct(png);
    if (setjmp(png_jmpbuf(png))) {
        fclose(fp);
        png_destroy_read_struct(&png, &info, NULL);
        return NULL;
    }
    png_init_io(png, fp);
    png_set_sig_bytes(png, 8);
    png_read_info(png, info);
    int w = (int)png_get_image_width(png, info);
    int h = (int)png_get_image_height(png, info);
    png_byte color_type = png_get_color_type(png, info);
    png_byte bit_depth = png_get_bit_depth(png, info);
    if (bit_depth == 16) {
        png_set_strip_16(png);
    }
    if (color_type == PNG_COLOR_TYPE_PALETTE) {
        png_set_palette_to_rgb(png);
    }
    if (color_type == PNG_COLOR_TYPE_GRAY && bit_depth < 8) {
        png_set_expand_gray_1_2_4_to_8(png);
    }
    if (color_type == PNG_COLOR_TYPE_GRAY || color_type == PNG_COLOR_TYPE_GRAY_ALPHA) {
        png_set_gray_to_rgb(png);
    }
    if (png_get_valid(png, info, PNG_INFO_tRNS)) {
        png_set_tRNS_to_alpha(png);
    }
    if (!(color_type & PNG_COLOR_MASK_ALPHA)
        && !png_get_valid(png, info, PNG_INFO_tRNS)) {
        /* 没有 alpha 的图补齐不透明通道，统一按 RGBA 读取。 */
        png_set_filler(png, 0xFF, PNG_FILLER_AFTER);
    }
    png_read_update_info(png, info);
    int row_bytes = (int)png_get_rowbytes(png, info);
    unsigned char *pixels = malloc((size_t)row_bytes * (size_t)h);
    png_bytep *rows = malloc(sizeof(png_bytep) * (size_t)h);
    for (int y = 0; y < h; y++) {
        rows[y] = pixels + (size_t)y * (size_t)row_bytes;
    }
    png_read_image(png, rows);
    png_destroy_read_struct(&png, &info, NULL);
    free(rows);
    fclose(fp);
    if (row_bytes != w * 4) {
        /* 极个别非 RGBA 布局不满足直贴前提，交给调用方降级。 */
        free(pixels);
        return NULL;
    }
    *width = w;
    *height = h;
    return pixels;
}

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
static int parse_splash_config(const char *path, SplashConfig *cfg)
{
    FILE *fp = fopen(path, "rb");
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

static void load_splash_config(const char *dir, SplashConfig *cfg)
{
    char path[4200];
    snprintf(path, sizeof(path), "%s/config/config.toml", dir);
    if (!parse_splash_config(path, cfg)) {
        snprintf(path, sizeof(path), "%s/.config.default.toml", dir);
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

/* 双线性缩放到目标尺寸（RGBA）；失败返回 NULL。 */
static unsigned char *scale_rgba(const unsigned char *src, int sw, int sh, int dw, int dh)
{
    unsigned char *dst = malloc((size_t)dw * (size_t)dh * 4);
    if (dst == NULL) {
        return NULL;
    }
    for (int y = 0; y < dh; y++) {
        double sy = ((double)y + 0.5) * (double)sh / (double)dh - 0.5;
        int y0 = (int)sy;
        if (y0 < 0) {
            y0 = 0;
        }
        int y1 = y0 + 1;
        if (y1 >= sh) {
            y1 = sh - 1;
        }
        double wy = sy - (double)y0;
        if (wy < 0.0) {
            wy = 0.0;
        }
        if (wy > 1.0) {
            wy = 1.0;
        }
        for (int x = 0; x < dw; x++) {
            double sx = ((double)x + 0.5) * (double)sw / (double)dw - 0.5;
            int x0 = (int)sx;
            if (x0 < 0) {
                x0 = 0;
            }
            int x1 = x0 + 1;
            if (x1 >= sw) {
                x1 = sw - 1;
            }
            double wx = sx - (double)x0;
            if (wx < 0.0) {
                wx = 0.0;
            }
            if (wx > 1.0) {
                wx = 1.0;
            }
            const unsigned char *p00 = src + ((size_t)y0 * (size_t)sw + (size_t)x0) * 4;
            const unsigned char *p10 = src + ((size_t)y0 * (size_t)sw + (size_t)x1) * 4;
            const unsigned char *p01 = src + ((size_t)y1 * (size_t)sw + (size_t)x0) * 4;
            const unsigned char *p11 = src + ((size_t)y1 * (size_t)sw + (size_t)x1) * 4;
            unsigned char *out = dst + ((size_t)y * (size_t)dw + (size_t)x) * 4;
            for (int c = 0; c < 4; c++) {
                double top = p00[c] * (1.0 - wx) + p10[c] * wx;
                double bottom = p01[c] * (1.0 - wx) + p11[c] * wx;
                out[c] = (unsigned char)(top * (1.0 - wy) + bottom * wy + 0.5);
            }
        }
    }
    return dst;
}

/* 设置窗口 _NET_WM_ICON（来源 randname1.png，缺失时静默跳过）。 */
static void set_window_icon(Display *dpy, Window win, const char *path)
{
    int w = 0;
    int h = 0;
    unsigned char *pixels = load_png_rgba(path, &w, &h);
    if (pixels == NULL || w <= 0 || h <= 0) {
        free(pixels);
        return;
    }
    size_t count = 2 + (size_t)w * (size_t)h;
    unsigned long *data = malloc(count * sizeof(unsigned long));
    if (data != NULL) {
        data[0] = (unsigned long)w;
        data[1] = (unsigned long)h;
        for (size_t i = 0; i < (size_t)w * (size_t)h; i++) {
            unsigned long r = pixels[i * 4 + 0];
            unsigned long g = pixels[i * 4 + 1];
            unsigned long b = pixels[i * 4 + 2];
            unsigned long a = pixels[i * 4 + 3];
            /* _NET_WM_ICON 规定 ARGB 32 位；Xlib 的 format=32 用 long 传递。 */
            data[2 + i] = (a << 24) | (r << 16) | (g << 8) | b;
        }
        Atom net_wm_icon = XInternAtom(dpy, "_NET_WM_ICON", False);
        Atom cardinal = XInternAtom(dpy, "CARDINAL", False);
        XChangeProperty(dpy, win, net_wm_icon, cardinal, 32, PropModeReplace,
                        (unsigned char *)data, (int)count);
        free(data);
    }
    free(pixels);
}


int main(int argc, char **argv)
{
    char self[4096];
    ssize_t n = readlink("/proc/self/exe", self, sizeof(self) - 1);
    if (n <= 0) {
        fprintf(stderr, "launcher: 无法解析自身路径\n");
        return 1;
    }
    self[n] = '\0';
    char *slash = strrchr(self, '/');
    if (slash != NULL) {
        *slash = '\0';
    }
    char app[4200];
    char splash[4200];
    char icon[4200];
    snprintf(app, sizeof(app), "%s/randname", self);
    snprintf(splash, sizeof(splash), "%s/ui/randname-start.png", self);
    snprintf(icon, sizeof(icon), "%s/ui/randname1.png", self);

    /* 就绪管道：读端加 CLOEXEC 供本进程等待；写端由子进程继承。 */
    int fds[2] = { -1, -1 };
    int pipe_ready = (pipe(fds) == 0);
    if (pipe_ready) {
        fcntl(fds[0], F_SETFD, FD_CLOEXEC);
    }

    /* 组装子进程 argv（透传启动器收到的参数）。 */
    char **child_argv = calloc((size_t)argc + 1, sizeof(char *));
    child_argv[0] = app;
    for (int i = 1; i < argc; i++) {
        child_argv[i] = argv[i];
    }

    pid_t child = fork();
    if (child < 0) {
        fprintf(stderr, "launcher: fork 失败\n");
        return 1;
    }
    if (child == 0) {
        if (pipe_ready) {
            char fd_text[16];
            snprintf(fd_text, sizeof(fd_text), "%d", fds[1]);
            setenv("RANDNAME_READY_FD", fd_text, 1);
            close(fds[0]);
        }
        execv(app, child_argv);
        _exit(127);
    }
    free(child_argv);
    if (pipe_ready) {
        close(fds[1]);
    }

    int child_done = 0;
    int child_status = 0;


    /* 打不开 X 显示（无 DISPLAY 或纯 Wayland 无 XWayland）时降级：仅转发等待。 */
    Display *dpy = XOpenDisplay(NULL);
    if (dpy == NULL) {
        if (!child_done) {
            waitpid(child, &child_status, 0);
        }
        /* 必须在子进程退出后再关读端：提前关闭会让子进程的就绪写入收到
         * SIGPIPE 而被杀，导致无法透传其退出码。 */
        if (pipe_ready) {
            close(fds[0]);
        }
        return WIFEXITED(child_status) ? WEXITSTATUS(child_status) : 1;
    }

    int screen = DefaultScreen(dpy);
    Window root = RootWindow(dpy, screen);
    int depth = DefaultDepth(dpy, screen);
    Visual *visual = DefaultVisual(dpy, screen);

    int img_w = 0;
    int img_h = 0;
    unsigned char *pixels = load_png_rgba(splash, &img_w, &img_h);
    int screen_w = DisplayWidth(dpy, screen);
    int screen_h = DisplayHeight(dpy, screen);
    SplashConfig cfg = { 0, 0, 0, 0.25, 2.0 };
    load_splash_config(self, &cfg);
    int win_w = 480;
    int win_h = 240;
    compute_launcher_size(&cfg, screen_w, screen_h,
                          img_w > 0 ? img_w : 1000, img_h > 0 ? img_h : 1000,
                          &win_w, &win_h);
    /* 等比缩放到目标尺寸后贴图（配置/上限与原图尺寸不同时）。 */
    if (pixels != NULL && img_w > 0 && img_h > 0
        && (win_w != img_w || win_h != img_h)) {
        unsigned char *scaled = scale_rgba(pixels, img_w, img_h, win_w, win_h);
        if (scaled != NULL) {
            free(pixels);
            pixels = scaled;
            img_w = win_w;
            img_h = win_h;
        }
    }

    XSetWindowAttributes attrs;
    memset(&attrs, 0, sizeof(attrs));
    attrs.override_redirect = True;
    attrs.background_pixel = WhitePixel(dpy, screen);
    attrs.event_mask = ExposureMask;
    Window win = XCreateWindow(
        dpy, root, (screen_w - win_w) / 2, (screen_h - win_h) / 2,
        win_w, win_h, 0, depth, InputOutput, visual,
        CWOverrideRedirect | CWBackPixel | CWEventMask, &attrs);
    XStoreName(dpy, win, "randname");
    set_window_icon(dpy, win, icon);

    /* 深度不是 24 或图像解码失败时不贴图，仅显示纯色窗口占位。 */
    XImage *image = NULL;
    if (pixels != NULL && depth == 24) {
        /*
         * XCreateImage 按 bitmap_pad 逐像素读取；32 位 pad 必须喂 32 位
         * XRGB 缓冲（小端 B,G,R,0），直接给 24 位紧凑 RGB 会整幅错位。
         */
        int xrgb_w = img_w;
        int xrgb_h = img_h;
        unsigned int *xrgb = malloc((size_t)xrgb_w * (size_t)xrgb_h * sizeof(unsigned int));
        if (xrgb != NULL) {
            for (int i = 0; i < xrgb_w * xrgb_h; i++) {
                unsigned char r = pixels[i * 4 + 0];
                unsigned char g = pixels[i * 4 + 1];
                unsigned char b = pixels[i * 4 + 2];
                xrgb[i] = 0xFF000000u | ((unsigned int)r << 16)
                          | ((unsigned int)g << 8) | (unsigned int)b;
            }
            /* 图像大于窗口时由窗口裁剪，比例已由 win_w/h 约束。 */
            image = XCreateImage(dpy, visual, (unsigned int)depth, ZPixmap, 0,
                                 (char *)xrgb, (unsigned int)xrgb_w, (unsigned int)xrgb_h,
                                 32, xrgb_w * 4);
        }
        free(pixels);
        pixels = NULL;
    }

    XMapRaised(dpy, win);
    /* XWayland 下需要一次同步确保映射对其他客户端立即可见（实测差异）。 */
    XSync(dpy, False);
    if (image != NULL) {
        GC gc = DefaultGC(dpy, screen);
        XPutImage(dpy, win, gc, image, 0, 0, 0, 0,
                  (unsigned int)img_w, (unsigned int)img_h);
        XFlush(dpy);
    }

    int display_fd = ConnectionNumber(dpy);
    long deadline = now_ms() + SPLASH_TIMEOUT_MS;
    while (!child_done) {
        long left = deadline - now_ms();
        if (left <= 0) {
            break;
        }
        struct pollfd pfds[2];
        int count = 1;
        pfds[0].fd = display_fd;
        pfds[0].events = POLLIN;
        if (pipe_ready) {
            pfds[1].fd = fds[0];
            pfds[1].events = POLLIN;
            count = 2;
        }
        if (poll(pfds, (nfds_t)count, (int)left) > 0 && count == 2 && pfds[1].revents != 0) {
            break; /* 主程序已发来就绪字节（或管道已断开）。 */
        }
        /* 消费并绘制待处理的 X 事件。 */
        while (XPending(dpy) > 0) {
            XEvent event;
            XNextEvent(dpy, &event);
            if (event.type == Expose && image != NULL) {
                GC gc = DefaultGC(dpy, screen);
                XPutImage(dpy, win, gc, image, 0, 0, 0, 0,
                          (unsigned int)img_w, (unsigned int)img_h);
                XFlush(dpy);
            }
        }
        pid_t reaped = waitpid(child, &child_status, WNOHANG);
        if (reaped == child) {
            child_done = 1;
        }
    }
    /* 先关闭 splash：收到就绪信号后立即销毁窗口，不让启动图拖到子进程退出。 */
    if (image != NULL) {
        XDestroyImage(image); /* 同时释放 xrgb 缓冲。 */
    }
    XDestroyWindow(dpy, win);
    XCloseDisplay(dpy);
    if (pixels != NULL) {
        free(pixels);
    }
    /* 兜底：等待子进程退出以回收并读取退出码（AppImage 需保持挂载存活）。 */
    if (!child_done) {
        waitpid(child, &child_status, 0);
    }
    /* 读端在子进程退出后再关，理由同降级分支（防 SIGPIPE 杀死子进程）。 */
    if (pipe_ready) {
        close(fds[0]);
    }
    return WIFEXITED(child_status) ? WEXITSTATUS(child_status) : 1;
}
