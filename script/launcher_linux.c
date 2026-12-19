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
 *   1. 按自身目录解析同目录的 randname 与 ui/randname-start.png；
 *   2. 建立管道并通过 RANDNAME_READY_FD 传给子进程，fork+execv 启动主程序；
 *   3. 优先 Wayland 原生（HAVE_WAYLAND 且存在 WAYLAND_DISPLAY，全屏无装饰
 *      xdg_toplevel）；失败回退 X11 override-redirect 窗口；再失败降级为透明转发；
 *   4. 收到就绪字节、子进程退出、用户关闭或 60 秒超时后关闭 splash；
 *   5. 继续等待子进程退出并透传退出码（AppImage 下必须保持挂载存活）。
 *
 * 编译（仅 X11）：gcc -O2 launcher_linux.c -lX11 -lpng
 * 编译（含 Wayland）：见 script/build.sh，需先由 wayland-scanner 从
 *   script/wayland/xdg-shell.xml 生成 xdg-shell.h/.c，再加 -DHAVE_WAYLAND。
 */

#ifndef _GNU_SOURCE
#define _GNU_SOURCE /* memfd_create */
#endif

#include <poll.h>
#include <png.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>

#ifdef HAVE_WAYLAND
#include <sys/mman.h>
#include <wayland-client.h>
#include "xdg-shell.h"
#endif

#define SPLASH_TIMEOUT_MS 60000

/* 当前毫秒时刻（单调时钟）。 */
static long now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

/* 读取 PNG 并转换为 24 位 RGB 平铺缓冲；失败返回 NULL。 */
static unsigned char *load_png_rgb(const char *path, int *width, int *height)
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
    if (color_type & PNG_COLOR_MASK_ALPHA) {
        png_set_strip_alpha(png);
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
    if (row_bytes != w * 3) {
        /* 极个别非 RGB 布局不满足直贴前提，交给调用方降级。 */
        free(pixels);
        return NULL;
    }
    *width = w;
    *height = h;
    return pixels;
}

#ifdef HAVE_WAYLAND
/* ---- Wayland 原生 splash：全屏无装饰 toplevel + shm 缓冲居中贴图 ---- */

struct wl_ctx {
    struct wl_display *display;
    struct wl_registry *registry;
    struct wl_compositor *compositor;
    struct wl_shm *shm;
    struct xdg_wm_base *wm_base;
    struct wl_output *output;
    struct wl_surface *surface;
    struct xdg_surface *xdg_surface;
    struct xdg_toplevel *toplevel;
    struct wl_shm_pool *pool;
    struct wl_buffer *buffer;
    void *map_data;
    size_t map_size;
    int mode_w;         /* wl_output mode 事件的物理像素。 */
    int mode_h;
    int transform;
    int out_w;          /* 逻辑像素尺寸（几何 / scale 换算后）。 */
    int out_h;
    int scale;
    int configured;
    int closed;
};

static void handle_ping(void *data, struct xdg_wm_base *wm, uint32_t serial)
{
    (void)data;
    xdg_wm_base_pong(wm, serial);
}

static const struct xdg_wm_base_listener wm_base_listener = { handle_ping };

static void handle_output_geometry(void *data, struct wl_output *output,
                                   int x, int y, int32_t wmm, int32_t hmm,
                                   int subpix, const char *make,
                                   const char *model, int transform)
{
    (void)output; (void)x; (void)y; (void)wmm; (void)hmm;
    (void)subpix; (void)make; (void)model;
    /* geometry 携带的是毫米物理尺寸，像素分辨率在 mode 事件里。 */
    struct wl_ctx *c = data;
    c->transform = transform;
}

static void handle_output_mode(void *data, struct wl_output *output,
                               uint32_t flags, int32_t w, int32_t h, int32_t refresh)
{
    (void)output; (void)refresh;
    struct wl_ctx *c = data;
    if (flags & WL_OUTPUT_MODE_CURRENT) {
        c->mode_w = w;
        c->mode_h = h;
    }
}

static void handle_output_scale(void *data, struct wl_output *output, int factor)
{
    (void)output;
    struct wl_ctx *c = data;
    c->scale = factor > 0 ? factor : 1;
}

static void handle_output_done(void *data, struct wl_output *output)
{
    (void)output;
    struct wl_ctx *c = data;
    /* done 事件表示 geometry/scale 已生效，此时换算逻辑尺寸。 */
    int w = c->mode_w;
    int h = c->mode_h;
    if (c->transform == WL_OUTPUT_TRANSFORM_90 || c->transform == WL_OUTPUT_TRANSFORM_270) {
        int t = w;
        w = h;
        h = t;
    }
    c->out_w = w / c->scale;
    c->out_h = h / c->scale;
}

static const struct wl_output_listener output_listener = {
    .geometry = handle_output_geometry,
    .mode = handle_output_mode,
    .done = handle_output_done,
    .scale = handle_output_scale,
};

static void handle_xdg_configure(void *data, struct xdg_surface *surface, uint32_t serial)
{
    (void)surface;
    struct wl_ctx *c = data;
    xdg_surface_ack_configure(surface, serial);
    c->configured = 1;
}

static const struct xdg_surface_listener xdg_surface_listener = { handle_xdg_configure };

static void handle_toplevel_configure(void *data, struct xdg_toplevel *toplevel,
                                      int32_t w, int32_t h, struct wl_array *states)
{
    (void)data; (void)toplevel; (void)w; (void)h; (void)states;
}

static void handle_toplevel_close(void *data, struct xdg_toplevel *toplevel)
{
    (void)toplevel;
    struct wl_ctx *c = data;
    c->closed = 1;
}

static const struct xdg_toplevel_listener toplevel_listener = {
    .configure = handle_toplevel_configure,
    .close = handle_toplevel_close,
};

static void registry_global(void *data, struct wl_registry *registry,
                            uint32_t name, const char *iface, uint32_t version)
{
    struct wl_ctx *c = data;
    (void)version;
    if (strcmp(iface, wl_compositor_interface.name) == 0) {
        c->compositor = wl_registry_bind(registry, name, &wl_compositor_interface, 3);
    } else if (strcmp(iface, wl_shm_interface.name) == 0) {
        c->shm = wl_registry_bind(registry, name, &wl_shm_interface, 1);
    } else if (strcmp(iface, xdg_wm_base_interface.name) == 0) {
        c->wm_base = wl_registry_bind(registry, name, &xdg_wm_base_interface, 1);
    } else if (strcmp(iface, wl_output_interface.name) == 0 && c->output == NULL) {
        c->output = wl_registry_bind(registry, name, &wl_output_interface, 2);
    }
}

static void registry_global_remove(void *data, struct wl_registry *registry, uint32_t name)
{
    (void)data; (void)registry; (void)name;
}

static const struct wl_registry_listener registry_listener = {
    registry_global, registry_global_remove,
};

/* 创建全屏 ARGB 缓冲：黑底 + 居中贴 24 位 RGB 图（转 ARGB，内存序 B,G,R,A）。 */
static int build_fullscreen_buffer(struct wl_ctx *c,
                                   const unsigned char *rgb, int img_w, int img_h)
{
    int scale = c->scale > 0 ? c->scale : 1;
    int w = c->out_w * scale;
    int h = c->out_h * scale;
    if (w <= 0 || h <= 0) {
        return -1;
    }
    size_t stride = (size_t)w * 4;
    size_t bytes = stride * (size_t)h;
    int fd = memfd_create("randname-splash", MFD_CLOEXEC);
    if (fd < 0) {
        return -1;
    }
    if (ftruncate(fd, (off_t)bytes) != 0) {
        close(fd);
        return -1;
    }
    unsigned char *mem = mmap(NULL, bytes, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (mem == MAP_FAILED) {
        close(fd);
        return -1;
    }
    /* 黑底不透明。 */
    for (size_t i = 0; i < bytes; i += 4) {
        mem[i] = 0; mem[i + 1] = 0; mem[i + 2] = 0; mem[i + 3] = 0xFF;
    }
    /* 图大于缓冲时按整数缩小采样。 */
    int step = 1;
    while (img_w / step > w || img_h / step > h) {
        step *= 2;
    }
    int dw = img_w / step;
    int dh = img_h / step;
    int ox = (w - dw) / 2;
    int oy = (h - dh) / 2;
    for (int y = 0; y < dh; y++) {
        const unsigned char *src = rgb + (size_t)(y * step) * (size_t)img_w * 3;
        unsigned char *dst = mem + ((size_t)(oy + y) * stride) + (size_t)ox * 4;
        for (int x = 0; x < dw; x++) {
            const unsigned char *p = src + (size_t)(x * step) * 3;
            /* ARGB8888 小端内存序为 B,G,R,A，源像素是 24 位 RGB，须交换 R/B。 */
            dst[x * 4 + 0] = p[2];
            dst[x * 4 + 1] = p[1];
            dst[x * 4 + 2] = p[0];
            dst[x * 4 + 3] = 0xFF;
        }
    }
    c->pool = wl_shm_create_pool(c->shm, fd, (int32_t)bytes);
    c->buffer = wl_shm_pool_create_buffer(c->pool, 0, w, h, (int32_t)stride,
                                          WL_SHM_FORMAT_ARGB8888);
    c->map_data = mem;
    c->map_size = bytes;
    close(fd);
    return 0;
}

static void wl_ctx_destroy(struct wl_ctx *c)
{
    if (c->buffer) wl_buffer_destroy(c->buffer);
    if (c->pool) wl_shm_pool_destroy(c->pool);
    if (c->map_data && c->map_data != MAP_FAILED) munmap(c->map_data, c->map_size);
    if (c->toplevel) xdg_toplevel_destroy(c->toplevel);
    if (c->xdg_surface) xdg_surface_destroy(c->xdg_surface);
    if (c->surface) wl_surface_destroy(c->surface);
    if (c->output) wl_output_destroy(c->output);
    if (c->wm_base) xdg_wm_base_destroy(c->wm_base);
    if (c->shm) wl_shm_destroy(c->shm);
    if (c->compositor) wl_compositor_destroy(c->compositor);
    if (c->registry) wl_registry_destroy(c->registry);
    if (c->display) wl_display_disconnect(c->display);
}

/* 返回 0 表示 Wayland splash 正常完成；-1 表示初始化失败需回退 X11。 */
static int run_wayland_splash(const char *png_path, int ready_fd, pid_t child,
                              int *child_done, int *child_status)
{
    struct wl_ctx c;
    memset(&c, 0, sizeof(c));
    c.scale = 1;
    int img_w = 0, img_h = 0;
    unsigned char *rgb = load_png_rgb(png_path, &img_w, &img_h);

    c.display = wl_display_connect(NULL);
    if (c.display == NULL) {
        free(rgb);
        return -1;
    }
    c.registry = wl_display_get_registry(c.display);
    wl_registry_add_listener(c.registry, &registry_listener, &c);
    wl_display_roundtrip(c.display);
    if (c.compositor == NULL || c.shm == NULL || c.wm_base == NULL || rgb == NULL) {
        wl_ctx_destroy(&c);
        free(rgb);
        return -1;
    }
    xdg_wm_base_add_listener(c.wm_base, &wm_base_listener, &c);
    if (c.output != NULL) {
        wl_output_add_listener(c.output, &output_listener, &c);
        wl_display_roundtrip(c.display); /* 收取几何与 scale。 */
    }
    if (c.out_w <= 0 || c.out_h <= 0) {
        /* 拿不到几何时按图片尺寸兜底。 */
        c.out_w = img_w;
        c.out_h = img_h;
    }
    if (build_fullscreen_buffer(&c, rgb, img_w, img_h) != 0) {
        wl_ctx_destroy(&c);
        free(rgb);
        return -1;
    }
    free(rgb);

    c.surface = wl_compositor_create_surface(c.compositor);
    c.xdg_surface = xdg_wm_base_get_xdg_surface(c.wm_base, c.surface);
    xdg_surface_add_listener(c.xdg_surface, &xdg_surface_listener, &c);
    c.toplevel = xdg_surface_get_toplevel(c.xdg_surface);
    xdg_toplevel_add_listener(c.toplevel, &toplevel_listener, &c);
    xdg_toplevel_set_app_id(c.toplevel, "com.randname.launcher");
    xdg_toplevel_set_title(c.toplevel, "randname");
    /* xdg 规定首次 configure 前不得 attach 缓冲：先空 commit 触发 configure。 */
    wl_surface_commit(c.surface);
    wl_display_flush(c.display);
    /* 第一次 configure 送达后才能请求全屏（KWin 全屏时无装饰）。 */
    long deadline = now_ms() + SPLASH_TIMEOUT_MS;
    long first_deadline = now_ms() + 3000;
    int got_first_configure = 0;
    while (!got_first_configure && !c.closed && now_ms() < first_deadline) {
        struct pollfd pfd = { .fd = wl_display_get_fd(c.display), .events = POLLIN };
        if (poll(&pfd, 1, 100) > 0) {
            /* 必须先把 socket 数据读入缓冲，再分发已排队事件。 */
            if (wl_display_prepare_read(c.display) == 0) {
                wl_display_read_events(c.display);
            }
            while (wl_display_dispatch_pending(c.display) > 0) {
            }
        }
        if (c.configured) {
            got_first_configure = 1;
            xdg_toplevel_set_fullscreen(c.toplevel, c.output);
            /* 首个 configure 之后才允许 attach 缓冲。 */
            wl_surface_set_buffer_scale(c.surface, (int32_t)(c.scale > 0 ? c.scale : 1));
            wl_surface_attach(c.surface, c.buffer, 0, 0);
            wl_surface_commit(c.surface);
            wl_display_flush(c.display);
        }
    }

    /* 协议错误说明 Wayland 路径失败，回退 X11。 */
    if (wl_display_get_error(c.display) != 0) {
        wl_ctx_destroy(&c);
        return -1;
    }

    /* 主循环：等待就绪字节 / 子进程退出 / 关闭 / 超时。 */
    struct pollfd pfds[2];
    int count = 1;
    pfds[0].fd = wl_display_get_fd(c.display);
    pfds[0].events = POLLIN;
    if (ready_fd >= 0) {
        pfds[1].fd = ready_fd;
        pfds[1].events = POLLIN;
        count = 2;
    }
    while (!c.closed) {
        long left = deadline - now_ms();
        if (left <= 0) {
            break;
        }
        if (poll(pfds, (nfds_t)count, (int)left) > 0 && count == 2
            && pfds[1].revents != 0) {
            break; /* 主程序就绪（或管道断开）。 */
        }
        if (wl_display_prepare_read(c.display) == 0) {
            wl_display_read_events(c.display);
        }
        while (wl_display_dispatch_pending(c.display) > 0) {
            /* 逐个分发已排队事件。 */
        }
        pid_t reaped = waitpid(child, child_status, WNOHANG);
        if (reaped == child) {
            *child_done = 1;
            break;
        }
    }
    wl_ctx_destroy(&c);
    return 0;
}
#endif /* HAVE_WAYLAND */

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
    snprintf(app, sizeof(app), "%s/randname", self);
    snprintf(splash, sizeof(splash), "%s/ui/randname-start.png", self);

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

#ifdef HAVE_WAYLAND
    /* 优先 Wayland 原生；RANDNAME_FORCE_X11=1 可强制 X11 路径对照。 */
    if (getenv("WAYLAND_DISPLAY") != NULL && getenv("RANDNAME_FORCE_X11") == NULL) {
        if (run_wayland_splash(splash, pipe_ready ? fds[0] : -1, child,
                               &child_done, &child_status) == 0) {
            if (pipe_ready) {
                close(fds[0]);
            }
            if (!child_done) {
                waitpid(child, &child_status, 0);
            }
            return WIFEXITED(child_status) ? WEXITSTATUS(child_status) : 1;
        }
    }
#endif

    /* 无 DISPLAY（纯 Wayland 且 Wayland 路径不可用等）时降级：仅转发等待。 */
    Display *dpy = XOpenDisplay(NULL);
    if (dpy == NULL) {
        if (pipe_ready) {
            close(fds[0]);
        }
        if (!child_done) {
            waitpid(child, &child_status, 0);
        }
        return WIFEXITED(child_status) ? WEXITSTATUS(child_status) : 1;
    }

    int screen = DefaultScreen(dpy);
    Window root = RootWindow(dpy, screen);
    int depth = DefaultDepth(dpy, screen);
    Visual *visual = DefaultVisual(dpy, screen);

    int img_w = 0;
    int img_h = 0;
    unsigned char *pixels = load_png_rgb(splash, &img_w, &img_h);
    int win_w = img_w > 0 ? img_w : 600;
    int win_h = img_h > 0 ? img_h : 300;
    int screen_w = DisplayWidth(dpy, screen);
    int screen_h = DisplayHeight(dpy, screen);
    if (win_w * 10 > screen_w * 9) {
        win_w = screen_w * 9 / 10;
    }
    if (win_h * 10 > screen_h * 9) {
        win_h = screen_h * 9 / 10;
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
                unsigned char r = pixels[i * 3 + 0];
                unsigned char g = pixels[i * 3 + 1];
                unsigned char b = pixels[i * 3 + 2];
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
    if (pipe_ready) {
        close(fds[0]);
    }
    /* 兜底：等待子进程退出以回收并读取退出码（AppImage 需保持挂载存活）。 */
    if (!child_done) {
        waitpid(child, &child_status, 0);
    }
    return WIFEXITED(child_status) ? WEXITSTATUS(child_status) : 1;
}
