"""Run with python -B -m unittest test_jail_panel in this directory."""
import os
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
        with patch.object(panel.subprocess, "Popen") as start:
            for code in ("JP", "EN", "RU"):
                w.languages[code].click()
                w.launch()
                self.assertEqual(start.call_args.kwargs["env"]["JAIL_UI_LANG"], code)
                w.timer.stop()
                w.history.lock.unlock()
                w.process = None

    def test_old_ultrawide_settings(self):
        for old in (4,5):
            self.path.write_text(f"jail_aspect = {old}\n")
            w=panel.Panel(self.root)
            menu=w.fields["jail_aspect"][0]
            self.assertEqual(menu.count(),4)
            self.assertEqual(menu.currentText(),"16:9")
            self.assertTrue(w.save())
            self.assertEqual(w.ini.read()["jail_aspect"],"2")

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
