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

"""主窗口左下角模式切换按钮组回归测试（离屏 Qt）。"""

import os
import unittest
from unittest import mock

os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")

from PySide6.QtWidgets import QApplication

import main
from lib import LanguageManager, StateManager, ThemeManager, importnames
from test_quantity import _install_main_globals


class ModeNavTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _install_main_globals()
        cls.app = QApplication.instance() or QApplication([])
        cls.themes = ThemeManager.discover_themes()
        cls.languages, _, _ = LanguageManager.load_languages()

    def setUp(self):
        self.window = main.MainWindow(
            self.themes,
            "randname-dark",
            self.languages,
            "zh_CN",
            importnames.rosters,
            importnames.active_roster,
        )
        # 初始模式取决于本机配置，测试统一先切到循环起点。
        self.window._switch_mode(main.MODE_MULTI)

    def tearDown(self):
        self.window.deleteLater()

    def test_nav_widgets_created(self):
        # 三个按钮应创建并挂到中央部件（裸布局，不经容器 QWidget）。
        self.assertIsNotNone(self.window.mode_nav_prev)
        self.assertIsNotNone(self.window.mode_nav_button)
        self.assertIsNotNone(self.window.mode_nav_next)
        central = self.window.ui_main.centralwidget
        self.assertIs(self.window.mode_nav_prev.parentWidget(), central)
        self.assertIs(self.window.mode_nav_button.parentWidget(), central)
        self.assertIs(self.window.mode_nav_next.parentWidget(), central)

    def test_mode_button_text_syncs_on_start(self):
        self.window._update_status_info()
        expected = self.window._t("mode." + str(self.window.current_mode))
        self.assertEqual(self.window.mode_nav_button.text(), expected)

    def test_right_arrow_cycles_forward_with_wrap(self):
        order = main.MODE_NAV_ORDER
        self.assertEqual(self.window.current_mode, order[0])
        for expected in order[1:] + order[:1]:
            self.window.mode_nav_next.click()
            self.assertEqual(self.window.current_mode, expected)
            self.assertEqual(
                self.window.mode_nav_button.text(), self.window._t("mode." + expected)
            )

    def test_left_arrow_cycles_backward_with_wrap(self):
        order = main.MODE_NAV_ORDER
        self.assertEqual(self.window.current_mode, order[0])
        for expected in reversed(order[1:]):
            self.window.mode_nav_prev.click()
            self.assertEqual(self.window.current_mode, expected)

    def test_unknown_mode_falls_back_to_first(self):
        # current_mode 不在循环表内时，从左起第一个页面模式开始。
        self.window.current_mode = "Bogus"
        self.window._step_mode(1)
        self.assertEqual(self.window.current_mode, main.MODE_NAV_ORDER[1])

    def test_mode_button_pops_menu_mode(self):
        menu = self.window.ui_main.menu_mode
        with mock.patch.object(menu, "exec", return_value=None) as popup:
            self.window.mode_nav_button.click()
            self.assertTrue(popup.called)

    def test_nav_text_follows_language(self):
        self.window._select_language("en_US")
        self.assertEqual(self.window.mode_nav_button.text(), "Multi")
        self.assertEqual(self.window.mode_nav_prev.toolTip(), "Previous mode")
        self.window._select_language("zh_CN")
        self.assertEqual(self.window.mode_nav_button.text(), "多抽")
        self.assertEqual(self.window.mode_nav_next.toolTip(), "下一个模式")

    def test_exit_button_created_bottom_right(self):
        self.assertIsNotNone(self.window.exit_button)
        central = self.window.ui_main.centralwidget
        self.assertIs(self.window.exit_button.parentWidget(), central)
        # 位于底栏布局最后一个控件（addStretch 之后，贴右）。
        layout = self.window.mode_nav_layout
        self.assertEqual(layout.indexOf(self.window.exit_button), layout.count() - 1)
        # 字号与模式按钮一致（默认配置下为 15pt，比旧版 14pt 大一档）。
        self.assertEqual(
            self.window.exit_button.font().pointSize(),
            self.window.mode_nav_prev.font().pointSize(),
        )
        self.assertEqual(self.window.mode_nav_prev.font().pointSize(), 15)
        self.assertEqual(self.window.exit_button.text(), "退出")

    def test_exit_text_follows_language(self):
        self.window._select_language("en_US")
        self.assertEqual(self.window.exit_button.text(), "Exit")
        self.assertEqual(self.window.exit_button.toolTip(), "Exit")
        self.window._select_language("zh_CN")
        self.assertEqual(self.window.exit_button.text(), "退出")


if __name__ == "__main__":
    unittest.main()
