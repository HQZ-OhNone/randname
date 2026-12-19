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
        # Wayland 原型防护：条件编译、xdg 协议、显式 flush 与 ARGB 字节序。
        "HAVE_WAYLAND",
        "xdg_wm_base",
        "wl_display_flush",
        "dst[x * 4 + 0] = p[2]",
    ]

    def test_xdg_protocol_vendored(self):
        # vendor 的 xdg-shell 协议 XML 必须存在且含核心接口名。
        path = ROOT / "script" / "wayland" / "xdg-shell.xml"
        self.assertTrue(path.is_file(), "缺少 script/wayland/xdg-shell.xml")
        text = path.read_text(encoding="utf-8")
        for marker in ("xdg_wm_base", "xdg_surface", "configure"):
            self.assertIn(marker, text)

    def _read(self, name):
        path = ROOT / "script" / name
        self.assertTrue(path.is_file(), f"缺少 {name}")
        return path.read_text(encoding="utf-8")

    def test_gpl_headers(self):
        for name in ("launcher_win.c", "launcher_linux.c"):
            text = self._read(name)
            head = "\n".join(text.splitlines()[:15])
            self.assertIn("GNU General Public License", head)

    def test_windows_markers(self):
        text = self._read("launcher_win.c")
        for marker in self.MARKERS_WIN:
            self.assertIn(marker, text)

    def test_linux_markers(self):
        text = self._read("launcher_linux.c")
        for marker in self.MARKERS_LINUX:
            self.assertIn(marker, text)


if __name__ == "__main__":
    unittest.main()
