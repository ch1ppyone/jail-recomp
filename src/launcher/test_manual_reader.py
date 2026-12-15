"""Run from src/launcher with python -B -m unittest test_manual_reader."""
import os
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")
from PyQt6.QtCore import QPointF, QTimer, Qt
from PyQt6.QtTest import QTest
from PyQt6.QtWidgets import QApplication, QPushButton

import jail_panel
import pyqt_launcher as setup
from manual_reader import LANGS, Manual, manual_dir


class ReaderTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.app = QApplication.instance() or QApplication([])

    def test_launch_buttons(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            with patch.multiple(setup, DATA_DIR=root, LOG_PATH=root/"test.log",
                                RECOMP_DIR=root, shared_settings_path=lambda: root/"shared.ini"), \
                 patch.object(setup.Launcher, "refresh_data"), \
                 patch.object(setup.Launcher, "write_diagnostics"):
                for owner, caption, lang in [(jail_panel.Panel(root), "Руководство", "RU"),
                                             (setup.Launcher(), "06   MANUAL", "EN")]:
                    button = next(b for b in owner.findChildren(QPushButton) if b.text()==caption)
                    QTimer.singleShot(30, lambda: owner.manual.reject())
                    button.click()
                    self.assertEqual(owner.manual.lang, lang)
                    self.assertFalse(owner.manual.sheet.pixmap.isNull())
                    owner.deleteLater()

    def test_panel_manual_language(self):
        with tempfile.TemporaryDirectory() as tmp:
            w = jail_panel.Panel(Path(tmp))
            for lang, name, title in [("RU","Руководство","Руководство"),
                                      ("EN","Manual","Game Manual"), ("JP","説明書","ゲーム説明書")]:
                w.languages[lang].click()
                b = next(b for b in w.findChildren(QPushButton) if b.text()==name)
                QTimer.singleShot(20, lambda: w.manual.reject())
                b.click()
                self.assertIn(title, w.manual.windowTitle())
                self.assertEqual(w.manual.lang, lang)
                if lang=="RU":
                    w.manual.show_page(10)
                    w.manual.magnify(.25)
                self.assertEqual(w.manual.page, 10)
                self.assertEqual(w.manual.sheet.zoom, 1.25)

    def test_pages_and_contents(self):
        reader = Manual(None, manual_dir(setup.NATIV), "RU")
        reader.show()
        self.app.processEvents()
        sheet = reader.sheet
        for code in LANGS:
            reader.slider.setValue(2)
            reader.languages[code].click()
            self.assertEqual((reader.lang, reader.page), (code, 2))
            self.assertTrue((reader.root/f"{code}.pdf").is_file())
            self.assertEqual(len(sheet.links), 9)
            for x, y, right, bottom, dest in sheet.links:
                r = sheet.bounds()
                pos = QPointF(r.left()+r.width()*(x+right)/1920, r.top()+r.height()*(y+bottom)/1088)
                QTest.mouseClick(sheet, Qt.MouseButton.LeftButton, pos=pos.toPoint())
                self.assertEqual(reader.page, dest)
                reader.show_page(2)
            for n in range(1, 23):
                reader.slider.setValue(n)
                self.assertEqual(reader.page, n)
                self.assertFalse(sheet.pixmap.isNull(), (code, n))
            self.assertFalse(reader.next.isEnabled())
        reader.magnify(.25)
        self.assertEqual(sheet.zoom, 1.25)
        reader.percent.click()
        self.assertEqual(sheet.zoom, 1)
        reader.close()
