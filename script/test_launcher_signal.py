"""
Copyright (C) 2026 HQZ-OhNone <ohnone_hqz@outlook.com>

This program is free software: you can redistribute it and/or modify it
under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program. If not, see <https://www.gnu.org/licenses/>.
"""

"""独立启动器就绪信号与原型源码的回归测试。"""

import os
import pathlib
import unittest

import main

ROOT = pathlib.Path(__file__).resolve().parent.parent


class LauncherNotifyTests(unittest.TestCase):
    def test_empty_env_noop(self):
        # 无启动器环境时静默跳过。
        self.assertEqual(main._notify_launcher_ready({}), "")

    def test_pipe_success(self):
        read_fd, write_fd = os.pipe()
        try:
            env = {"RANDNAME_READY_FD": str(write_fd)}
            self.assertEqual(main._notify_launcher_ready(env), "pipe")
            self.assertEqual(os.read(read_fd, 1), b"1")
            # 写端已关闭，重复调用返回空串且不抛异常。
            self.assertEqual(main._notify_launcher_ready(env), "")
        finally:
            os.close(read_fd)
            try:
                os.close(write_fd)
            except OSError:
                pass

    def test_pipe_invalid_fd(self):
        env = {"RANDNAME_READY_FD": "abc"}
        self.assertEqual(main._notify_launcher_ready(env), "")
        env = {"RANDNAME_READY_FD": "999999"}
        self.assertEqual(main._notify_launcher_ready(env), "")


class LauncherSourceTests(unittest.TestCase):
    """C 原型无法在本机全部编译时，至少静态校验关键契约。"""

    MARKERS_WIN = [
        "randname.exe",
        "ui\\\\randname-start.png",
        "RANDNAME_READY_EVENT",
        "CreateEventW",
        "MsgWaitForMultipleObjects",
        # 环境传递回归防护：必须走进程环境继承，不得手工拼环境块
        # （曾把条目写在块结束符之后，子进程读不到事件名）。
        "SetEnvironmentVariableW",
        # 启动器图标：资源 ID 与 WM_SETICON 窗口图标。
        "IDI_LAUNCHER_ICON",
        "WM_SETICON",
        # WNDCLASSW 没有 hIconSm，必须用 WNDCLASSEXW/RegisterClassExW。
        "WNDCLASSEXW",
        "RegisterClassExW",
        # 3.13.6：读取 [splash] 尺寸并限制最大边 500px；Windows 打包名含空格。
        "LAUNCHER_MAX_EDGE",
        "config\\\\config.toml",
        "compute_launcher_size",
        "randname launcher.exe",
    ]
    MARKERS_LINUX = [
        "randname",
        "ui/randname-start.png",
        "RANDNAME_READY_FD",
        "execv",
        "override_redirect",
        "XSync",
        "waitpid",
        # 白屏回归防护：XCreateImage 必须用 32 位展开缓冲（bpl=w*4）。
        "xrgb_w * 4",
        "xrgb",
        # 启动器图标：读取 randname1.png 并设置 _NET_WM_ICON。
        "ui/randname1.png",
        "_NET_WM_ICON",
        # 3.13.6：读取 [splash] 尺寸并限制最大边 500px。
        "LAUNCHER_MAX_EDGE",
        "config/config.toml",
        "compute_launcher_size",
        "scale_rgba",
    ]

    def test_launcher_present_detection(self):
        self.assertFalse(main._launcher_present({}))
        self.assertFalse(main._launcher_present({"RANDNAME_READY_FD": "  "}))
        self.assertTrue(main._launcher_present({"RANDNAME_READY_FD": "4"}))
        self.assertTrue(main._launcher_present({"RANDNAME_READY_EVENT": "Local\\x"}))

    def test_linux_no_wayland_left(self):
        # 3.12.8 起放弃原生 Wayland：源码不得再引用 wayland/xdg 接口。
        text = self._read("launcher_linux.c")
        for marker in ("HAVE_WAYLAND", "wayland-client", "xdg_", "memfd"):
            self.assertNotIn(marker, text, f"launcher_linux.c 残留 {marker}")

    def _read(self, name):
        # 3.13.4 起启动器源码位于 lib/，script/ 仅保留测试与编译脚本。
        path = ROOT / "lib" / name
        self.assertTrue(path.is_file(), f"缺少 lib/{name}")
        return path.read_text(encoding="utf-8")

    def test_gpl_headers(self):
        for name in ("launcher_win.cpp", "launcher_win.rc", "launcher_linux.c"):
            text = self._read(name)
            head = "\n".join(text.splitlines()[:15])
            self.assertIn("GNU General Public License", head)

    def test_windows_icon_resource(self):
        text = self._read("launcher_win.rc")
        self.assertIn("ICON", text)
        self.assertIn("ui/randname1.ico", text)

    def test_windows_markers(self):
        text = self._read("launcher_win.cpp")
        for marker in self.MARKERS_WIN:
            self.assertIn(marker, text)
        # 负向守卫：不再手工拼 CreateProcessW 环境块（历史缺陷来源）。
        for banned in ("GetEnvironmentStringsW", "CREATE_UNICODE_ENVIRONMENT"):
            self.assertNotIn(banned, text, f"launcher_win.cpp 残留 {banned}")

    def test_linux_markers(self):
        text = self._read("launcher_linux.c")
        for marker in self.MARKERS_LINUX:
            self.assertIn(marker, text)


if __name__ == "__main__":
    unittest.main()
