"""Run with python -B -m unittest test_jail_panel in this directory."""
import os
from io import BytesIO
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

os.environ.setdefault("QT_QPA_PLATFORM","offscreen")
import jail_panel as panel

class PanelTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.app=panel.QApplication.instance() or panel.QApplication([])
        cls.app.setStyle("Fusion")

    def setUp(self):
        temp=tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root=Path(temp.name)
        self.textures=self.root/"textures"
        self.patch=patch.object(panel,"TEXTURES",self.textures)
        self.patch.start()
        self.addCleanup(self.patch.stop)
        self.path=self.root/"settings.ini"

    def test_handheld_settings_survive_reopening(self):
        w = panel.Panel(self.root)
        w.handheld()
        self.assertTrue(w.save())
        reopened = panel.Panel(self.root)
        for key, value in dict(fullscreen=1, jail_aspect=3, render_scale=2,
                              frame_rate=60, anisotropy=4, jail_msaa=1, post_aa=1).items():
            self.assertEqual(reopened.fields[key][0].currentData(), value, key)

    def test_controller_navigation(self):
        import pad_navigation as pad
        w = panel.Panel(self.root)
        w.tabs.setCurrentIndex(0)
        pad.navigate(w, pad.LB)
        self.assertEqual(w.tabs.currentIndex(), w.tabs.count() - 1)
        pad.navigate(w, pad.RB)
        self.assertEqual(w.tabs.currentIndex(), 0)
        pad.navigate(w, pad.RB)
        pad.navigate(w, pad.EAST)
        self.assertEqual(w.tabs.currentIndex(), 0)
        with patch.object(w.play, "click") as play:
            pad.navigate(w, pad.START)
            play.assert_called_once()

    def test_first_run_and_installed_game(self):
        with patch.object(panel.setup, "DATA_DIR", self.root), \
             patch.object(panel.setup, "build_ready", return_value=False) as ready:
            w = panel.Panel(self.root)
            self.assertEqual(w.tabs.currentIndex(), w.install.page)
            self.assertFalse(w.install.build.isEnabled())
            self.assertFalse(w.play.isEnabled())
            self.assertFalse(w.findChild(panel.Banner).art.isNull())
            ready.return_value = True
            w.install.refresh()
            self.assertTrue(w.play.isEnabled())
            self.assertEqual(w.install.build.text(), "Пересобрать игру")

    def test_language_preserves_state_and_persists(self):
        w = panel.Panel(self.root)
        w.tabs.setCurrentIndex(2)
        w.set_field("volume", .53)
        w.keys["bind_cross"][0].set_idle_text("K")
        for code, tab, off in (("EN", "Controls", "Off"), ("JP", "操作", "オフ")):
            w.languages[code].click()
            self.assertEqual(w.tabs.currentIndex(), 2)
            self.assertEqual(w.tabs.tabText(2), tab)
            self.assertEqual(w.fields["fullscreen"][0].itemText(0), off)
            self.assertEqual(w.fields["volume"][0].value(), 53)
            self.assertEqual(w.keys["bind_cross"][0].text(), "K")
            w.scan()
            self.assertNotRegex(w.hd_info.text(), "[а-яА-Я]")
        self.assertFalse(self.path.exists())
        reopened = panel.Panel(self.root)
        self.assertEqual(reopened.lang, "JP")
        self.assertEqual(reopened.tabs.tabText(4), "インストール")
        reopened.languages["RU"].click()
        self.assertEqual(reopened.tabs.tabText(0), "Графика")

    def test_launch_passes_menu_language_independently(self):
        w = panel.Panel(self.root)
        self.assertEqual(w.game_language.count(), 10)
        self.assertEqual(w.language_pack(), ("jp", None))
        self.assertFalse(w.language_download.isEnabled())
        self.assertFalse(w.language_import.isEnabled())
        with patch.object(panel.subprocess, "Popen") as start, patch.dict(os.environ, JAIL_LOCALIZATION="stale"):
            for code in ("JP", "EN", "RU"):
                w.languages[code].click()
                w.launch()
                env = start.call_args.kwargs["env"]
                self.assertEqual(env["JAIL_UI_LANG"], code)
                self.assertEqual(env["JAIL_GAME_LANGUAGES"], "1")
                self.assertNotIn("JAIL_LOCALIZATION", env)
                w.timer.stop()
                w.history.lock.unlock()
                w.process = None

    def test_missing_language_and_unpublished_release(self):
        (self.root/"app0").mkdir()
        with patch.multiple(panel.setup, GAME_DIR=self.root, DATA_DIR=self.root), \
                patch.dict(panel.language_packs.PACKS, en=("english.zip", 10, "a"*64)), \
                patch.object(panel.subprocess, "Popen") as start, \
                patch.object(panel.hybrid_hd, "download") as fetch, \
                patch.object(panel.QMessageBox, "warning") as warn, \
                patch.object(panel.QMessageBox, "question") as ask:
            w = panel.Panel(self.root)
            w.set_language("EN")
            w.ini.update({"jail_game_language":1})
            w.reload()
            self.assertTrue(w.language_import.isEnabled())
            self.assertEqual(w.language_download.text(), "Download language pack")
            ask.return_value = panel.QMessageBox.StandardButton.No
            w.launch()
            self.assertEqual(w.tabs.currentIndex(), 1)
            fetch.assert_not_called()
            ask.return_value = panel.QMessageBox.StandardButton.Yes
            fetch.side_effect = panel.HTTPError("url", 404, "missing", {}, None)
            w.launch()
            self.assertTrue(w.pack_job.wait(3000))
            self.app.processEvents()
            self.assertIsNone(w.pack_job)
            self.assertIn("unavailable on GitHub", warn.call_args.args[2])
            start.assert_not_called()
            target = w.language_pack()[1]
            target.mkdir(parents=True)
            w.launch()
            self.assertIn(str(target), warn.call_args.args[2])
            fetch.assert_called_once()
            start.assert_not_called()

    def test_language_buttons_at_small_window_size(self):
        w = panel.Panel(self.root)
        self.addCleanup(w.close)
        w.tabs.setCurrentIndex(1)
        w.show()
        for code in ("RU", "EN", "JP"):
            w.languages[code].click()
            w.resize(800, 570)
            self.app.processEvents()
            self.assertLess(w.findChild(panel.Banner).height(), 170)
            self.assertTrue(w.tabs.tabBar().rect().contains(w.tabs.tabBar().tabRect(w.install.page)))
            for b in (w.language_download, w.language_import, w.play):
                self.assertTrue(b.isVisible())
                self.assertGreaterEqual(b.width(), b.sizeHint().width())
                self.assertTrue(w.rect().contains(b.mapTo(w, b.rect().bottomRight())))
            self.assertFalse(w.language_download.geometry().intersects(w.language_import.geometry()))

    def test_offline_language_and_download_before_play(self):
        source = self.root / "app0"
        source.mkdir()
        local = self.root / "de.zip"
        local.write_bytes(b"pack")
        target = self.root/"languages"/"de-bbbbbbbbbbbb"
        def install(code, path, base, dest):
            self.assertEqual((code, base, dest), ("de", source, target))
            self.assertEqual(path.read_bytes(), b"pack")
            for name in panel.language_packs.FILES:
                file = dest/panel.language_packs.USR/name
                file.parent.mkdir(parents=True, exist_ok=True)
                file.write_bytes(b"data")
        with patch.multiple(panel.setup, GAME_DIR=self.root, DATA_DIR=self.root), \
                patch.dict(panel.language_packs.PACKS, de=(local.name, 4, "b"*64)), \
                patch.object(panel.language_packs, "install", side_effect=install) as apply, \
                patch.object(panel.QFileDialog, "getOpenFileName", return_value=(str(local), "")), \
                patch.object(panel.hybrid_hd, "download", return_value=BytesIO(b"pack")) as fetch, \
                patch.object(panel.QMessageBox, "question", return_value=panel.QMessageBox.StandardButton.Yes), \
                patch.object(panel.QMessageBox, "warning") as warn, patch.object(panel.subprocess, "Popen") as start:
            w = panel.Panel(self.root)
            w.set_field("jail_game_language", 6)
            w.language_import.click()
            self.assertTrue(w.pack_job.wait(3000))
            self.app.processEvents()
            warn.assert_not_called()
            fetch.assert_not_called()
            apply.assert_called_once_with("de", local, source, target)
            self.assertFalse(w.language_download.isEnabled())
            start.assert_not_called()
            target.rename(target.with_name("old"))
            w.launch()
            start.assert_not_called()
            self.assertTrue(w.pack_job.wait(3000))
            self.app.processEvents()
            warn.assert_not_called()
            fetch.assert_called_once_with("https://github.com/ch1ppyone/jail-recomp/releases/download/languages-v2/de.zip")
            self.assertEqual(start.call_args.kwargs["env"]["JAIL_LOCALIZATION"], str(target.absolute()))
            self.assertEqual(w.ini.read()["jail_game_language"], "6")
            w.timer.stop()
            w.history.lock.unlock()

    def test_vita_export(self):
        w = panel.Panel(self.root)
        self.addCleanup(w.close)
        w.set_language("EN")
        w.set_field("jail_game_language", 1)
        w.tabs.setCurrentIndex(1)
        w.show()
        code, overlay = w.language_pack()
        self.assertTrue(w.vita_export.isHidden())
        out = self.root / "Vita.zip"
        with patch.object(panel.language_packs, "installed", return_value=True), \
                patch.object(panel.QFileDialog, "getSaveFileName", return_value=(str(out), "")), \
                patch.object(panel.language_packs, "vita_zip", return_value=b"ZIP") as export, \
                patch.object(panel.QMessageBox, "warning") as warn:
            w.scan_language()
            self.assertEqual(w.vita_export.text(), "Export for PS Vita")
            self.assertTrue(w.vita_export.isVisible())
            self.assertTrue(w.language_import.isHidden())
            w.vita_export.click()
            self.assertTrue(w.pack_job.wait(3000))
            self.app.processEvents()
            export.assert_called_once_with(code, overlay, panel.setup.GAME_DIR/"app0")
            self.assertEqual(out.read_bytes(), b"ZIP")
            export.side_effect = ValueError()
            w.vita_export.click()
            self.assertTrue(w.pack_job.wait(3000))
            self.app.processEvents()
            warn.assert_called_once()
            self.assertEqual(out.read_bytes(), b"ZIP")

    def test_local_game_language_and_profile(self):
        helper = str(self.root / "jail_desktop.py")
        with patch.object(panel, "DESKTOP", helper):
            w = panel.Panel(self.root)
            choice = w.fields["jail_game_language"][0]
            self.assertEqual(choice.count(), 10)
            for i in range(choice.count()):
                choice.setCurrentIndex(i)
                self.assertTrue(w.save())
                self.assertEqual(int(w.ini.read()["jail_game_language"]), i)
            w.languages["JP"].click()
            with patch.object(panel.subprocess, "Popen") as start:
                w.launch()
            self.assertEqual(start.call_args.args[0][-2:], [helper, "--languages"])
            env = start.call_args.kwargs["env"]
            self.assertEqual(env["JAIL_UI_LANG"], "JP")
            self.assertEqual(env["JAIL_PROFILE"], str(self.root.resolve()))
            self.assertEqual(panel.Panel(self.root).fields["jail_game_language"][0].currentText(), "한국어")
            w.timer.stop()
            w.history.lock.unlock()

    def test_ultrawide_settings(self):
        for mode, label in ((4,"21:9"),(5,"32:9"),(6,"16:9")):
            self.path.write_text(f"jail_aspect = {mode}\n")
            w=panel.Panel(self.root)
            menu=w.fields["jail_aspect"][0]
            self.assertEqual(menu.currentText(),label)
            self.assertTrue(w.save())
            self.assertEqual(w.ini.read()["jail_aspect"],str(mode if mode < 6 else 2))

    def test_setup_ultrawide_settings(self):
        setup=panel.setup
        self.path.write_text("aspect_ratio = 21:9\n")
        with patch.multiple(setup, DATA_DIR=self.root, LOG_PATH=self.root/"test.log",
                            RECOMP_DIR=self.root, shared_settings_path=lambda: self.root/"shared.ini"), \
             patch.object(setup.Launcher, "refresh_data"), \
             patch.object(setup.Launcher, "write_diagnostics"):
            w=setup.Launcher()
            self.assertEqual(w.aspect.currentData(),4)
            w.aspect.setCurrentText("32:9")
            self.assertEqual(w.runtime.game.read()["jail_aspect"],"5")
            self.assertNotIn("jail_aspect",w.runtime.shared.read())
            w.deleteLater()

    def test_aspect_and_mix_roundtrip(self):
        w=panel.Panel(self.root)
        options={"jail_aspect":3,"jail_bgm":30,"jail_voice":75,"jail_fx":55,"jail_level":1,"jail_rumble":40}
        for k,v in options.items():
            w.set_field(k,v)
        self.assertTrue(w.save())
        w=panel.Panel(self.root)
        self.assertEqual(w.fields["jail_aspect"][0].currentText(),"16:10")
        for k,v in options.items():
            self.assertEqual(int(w.ini.read()[k]),v)
            if k in ("jail_bgm","jail_voice","jail_fx"):
                self.assertEqual(w.fields[k][0].value(),v)

    def test_dialogue_and_graphics_roundtrip(self):
        w=panel.Panel(self.root)
        options={"frame_rate":120,"jail_msaa":4,"jail_contrast":110,
                 "jail_sat":90,"jail_panel":75,"jail_size":105}
        for key,value in options.items():
            w.set_field(key,value)
        self.assertTrue(w.save())
        copy=panel.Panel(self.root)
        for key,value in options.items():
            widget=copy.fields[key][0]
            current=widget.currentData() if key in ("frame_rate","jail_msaa") else widget.value()
            self.assertEqual(current,value,key)

    def test_bad_values_and_unknown_keys(self):
        self.path.write_text("# custom\nother=55\nvolume=nan\nframe_rate=999\njail_hud=bad\n")
        w=panel.Panel(self.root)
        self.assertEqual(w.fields["volume"][0].value(),100)
        self.assertEqual(w.fields["frame_rate"][0].currentData(),60)
        w.preset(False)
        self.assertTrue(w.save())
        self.assertIn("# custom\nother=55",self.path.read_text())
        self.assertEqual(w.ini.read()["frame_rate"],"30")
        w.preset(True)
        w.set_field("volume",0)
        self.assertTrue(w.save())
        w.reload()
        self.assertEqual(w.fields["volume"][0].value(),0)
        self.assertEqual(w.ini.read()["jail_aspect"],"2")

    def test_hd_install_and_disable(self):
        w=panel.Panel(self.root)
        self.assertFalse(w.fields["jail_hd"][0].isEnabled())
        folder=self.textures/"JAIL-Hybrid-HD"
        folder.mkdir(parents=True)
        (folder/"manifest.csv").write_text("textures")
        w.scan()
        self.assertTrue(w.fields["jail_hd"][0].isEnabled())
        for enabled in (1,0):
            w.set_field("jail_hd",enabled)
            with patch.object(panel.subprocess, "Popen") as start:
                w.launch()
                env=start.call_args.kwargs["env"]
                self.assertEqual(env.get("RECOMP_TEXTURE_PACK"),str(folder) if enabled else None)
                w.timer.stop()
                w.history.lock.unlock()
                w.process=None

    def test_cross_confirmation_default(self):
        w=panel.Panel(self.root)
        self.assertEqual(w.fields["jail_cross_confirm"][0].currentData(),1)
        w.set_field("jail_cross_confirm",0)
        self.assertTrue(w.save())
        w.reload()
        self.assertEqual(w.fields["jail_cross_confirm"][0].currentData(),0)

    def test_bind_and_reload(self):
        w=panel.Panel(self.root)
        w.keys["bind_cross"][0].set_idle_text("C")
        self.assertFalse(w.save())
        w.reset_keys()
        w.set_field("jail_prompts",3)
        self.assertTrue(w.save())
        w.ini.update({"jail_prompts":2})
        w.reload()
        self.assertEqual(w.fields["jail_prompts"][0].currentData(),2)

if __name__=="__main__":
    unittest.main()
