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

"""基础配置辅助函数测试。"""

import os
import unittest

os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")

import main


class ConfigHelperTests(unittest.TestCase):
    def test_fixed_size(self):
        width, height = main._configured_size({"size_mode": "fixed", "width": 800, "height": 600}, 1920, 1080)
        self.assertEqual((width, height), (800, 600))

    def test_ratio_size_respects_aspect(self):
        width, height = main._configured_size(
            {"size_mode": "screen_ratio", "screen_ratio": 0.5, "aspect_ratio": 2.0},
            1600,
            900,
        )
        self.assertEqual(width, 800)
        self.assertEqual(height, 400)

    def test_update_defaults_and_mirrors(self):
        from lib import StateManager
        from lib.UpdateDialog import request_urls, update_parallel

        update = StateManager.BUILTIN_CONFIG["update"]
        self.assertTrue(update["parallel"])
        self.assertTrue(update["mirror_prefixes"])
        self.assertTrue(update_parallel({}))
        urls = request_urls("https://api.github.com/x", {})
        self.assertEqual(urls[0], "https://api.github.com/x")
        self.assertGreater(len(urls), 1)

    def test_config_file_declares_update_mirrors(self):
        import tomllib
        from pathlib import Path

        path = Path(main.ROOT_DIR) / "config" / "config.toml"
        with path.open("rb") as handle:
            config = tomllib.load(handle)
        self.assertIn("timeout_ms", config["update"])
        self.assertIn("mirror_prefixes", config["update"])

    def test_rate_uses_scroll_section(self):
        self.assertEqual(main._rate_from_config({"scroll": {"rate": 45}}), 45)

    def test_rate_accepts_legacy_section(self):
        self.assertEqual(main._rate_from_config({"scroll_multi": {"rate": 12}}), 12)

    def test_mode_aliases(self):
        self.assertEqual(main.MainWindow._normalize_mode("Single"), ("Multi", 1))
        self.assertEqual(main.MainWindow._normalize_mode("ScrollSingle"), ("ScrollMulti", 1))
        self.assertEqual(main.MainWindow._normalize_mode("ScrollLift"), ("ScrollLift", None))
        self.assertEqual(main.MainWindow._normalize_mode("unknown"), ("Multi", None))

    def test_feedback_targets_are_hardcoded(self):
        self.assertEqual(main.EMAIL_ADDRESS, "ohnone_hqz@outlook.com")
        self.assertTrue(main.FEEDBACK_URL.endswith("/issues"))

    def test_splash_wait_respects_mode_and_duration(self):
        self.assertEqual(main._splash_wait_ms(0, 4000, 500), 0)
        self.assertEqual(main._splash_wait_ms(1, 4000, 500), 3500)
        self.assertEqual(main._splash_wait_ms(1, 4000, 4500), 0)
        self.assertEqual(main._splash_wait_ms("fixed", 1000, 1000), 0)

    def test_splash_settings_defaults_and_clamping(self):
        self.assertEqual(main._splash_settings({}), (True, 0, 1000, {}))
        self.assertEqual(main._splash_settings(None), (True, 0, 1000, {}))
        self.assertEqual(
            main._splash_settings({"splash": {"enabled": False, "mode": 1, "duration_ms": -5}}),
            (False, 1, 0, {"enabled": False, "mode": 1, "duration_ms": -5}),
        )
        self.assertEqual(
            main._splash_settings({"splash": {"duration_ms": True}})[2], 1000
        )
        self.assertEqual(main._splash_settings({"splash": "bad"}), (True, 0, 1000, {}))

    def test_splash_version_pixel_size_scales_with_width(self):
        self.assertEqual(main._splash_version_pixel_size(300, 333), 111)
        self.assertEqual(main._splash_version_pixel_size(300, 500), 167)
        self.assertEqual(main._splash_version_pixel_size(300, 333, 50), 56)

    def test_splash_version_pixel_size_rejects_invalid_values(self):
        self.assertEqual(main._splash_version_pixel_size(0, 333), 1)
        self.assertEqual(main._splash_version_pixel_size(300, 0), 1)
        self.assertEqual(main._splash_version_pixel_size(-1, 333), 1)

    def test_window_maximum_mode(self):
        self.assertTrue(main._window_is_maximized({"size_mode": "maximum"}))
        self.assertFalse(main._window_is_maximized({"size_mode": "fixed"}))
        self.assertFalse(main._window_is_maximized({}))

    def test_window_fullscreen_flag(self):
        self.assertTrue(main._window_is_fullscreen({"fullscreen": True}))
        self.assertFalse(main._window_is_fullscreen({"fullscreen": False}))
        self.assertFalse(main._window_is_fullscreen({"fullscreen": "true"}))
        self.assertFalse(main._window_is_fullscreen({}))

    def test_fixed_size_exceeding_screen(self):
        oversized = {"size_mode": "fixed", "width": 2000, "height": 700}
        self.assertTrue(main._fixed_size_exceeds_screen(oversized, 1920, 1080))
        self.assertTrue(main._fixed_size_exceeds_screen(oversized, 2560, 600))
        self.assertFalse(main._fixed_size_exceeds_screen(oversized, 2560, 1080))
        self.assertFalse(main._fixed_size_exceeds_screen({"size_mode": "maximum"}, 800, 600))
        self.assertFalse(main._fixed_size_exceeds_screen({"size_mode": "fixed", "width": True, "height": 700}, 800, 600))

    def test_mode_constants_are_canonical(self):
        self.assertEqual(
            (
                main.MODE_MULTI,
                main.MODE_SCROLL_MULTI,
                main.MODE_SCROLL_SINGLE,
                main.MODE_SINGLE,
                main.MODE_LIFT,
                main.MODE_SCROLL_LIFT,
            ),
            ("Multi", "ScrollMulti", "ScrollSingle", "Single", "Lift", "ScrollLift"),
        )

    def test_quantity_clamp(self):
        self.assertEqual(main._clamp_quantity(0, 8), 1)
        self.assertEqual(main._clamp_quantity(5, 8), 5)
        self.assertEqual(main._clamp_quantity(99, 8), 8)
        self.assertEqual(main._clamp_quantity("bad", 8), 1)
        self.assertEqual(main._clamp_quantity(3, 0), 1)


class StartupTimingTests(unittest.TestCase):
    def test_summary_order_and_values(self):
        marks = {"entry": 10.0, "app": 10.25, "reveal": 11.5}
        self.assertEqual(
            main._startup_summary(10.0, marks),
            "entry=0ms;app=250ms;reveal=1500ms",
        )

    def test_summary_clamps_negative(self):
        # 计时点早于基准时按 0 处理，不产生负数。
        self.assertEqual(main._startup_summary(10.0, {"entry": 9.0}), "entry=0ms")

    def test_summary_empty(self):
        self.assertEqual(main._startup_summary(10.0, {}), "")

    def test_fast_splash_show_no_one_second_block(self):
        # Qt 6.11 的 QSplashScreen::event() 首显路径同步睡眠 1 秒；
        # FastSplashScreen 覆写 event() 后应远低于该阈值，且必须真正画出 pixmap
        # （3.12.8 前只覆写 event() 导致 paintEvent 不被调用，splash 呈黑框）。
        from PySide6.QtCore import QCoreApplication
        from PySide6.QtGui import QColor, QPixmap
        from PySide6.QtWidgets import QApplication

        app = QCoreApplication.instance() or QApplication([])
        import time

        pixmap = QPixmap(64, 32)
        pixmap.fill(QColor("#12ab34"))
        splash = main.FastSplashScreen(pixmap)
        start = time.perf_counter()
        splash.show()
        app.processEvents()
        elapsed_ms = (time.perf_counter() - start) * 1000
        center = splash.grab().toImage().pixelColor(32, 16).name()
        splash.close()
        self.assertLess(elapsed_ms, 500, f"splash 首显耗时 {elapsed_ms:.0f}ms")
        self.assertEqual(center, "#12ab34", "FastSplashScreen 未绘制 pixmap（黑框回归）")


if __name__ == "__main__":
    unittest.main()
