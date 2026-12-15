import hashlib
import tempfile
import unittest
import zipfile
from pathlib import Path
from unittest.mock import patch
from PyQt6.QtGui import QImage
import hybrid_hd as hd


class TestPack(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.source = self.root / "source.webp"
        image = QImage(8, 8, QImage.Format.Format_RGBA8888)
        image.fill(0x80112233)
        self.assertTrue(image.save(str(self.source), "WEBP", 100))
        self.zip = self.root / "pack.zip"

    def run_install(self, name="scene/1234567890ABCDEF.webp", cancel=False, bad=False):
        with zipfile.ZipFile(self.zip, "w") as archive:
            archive.write(self.source, name)
            archive.writestr("manifest.csv", "test")
        data = self.zip.read_bytes()
        digest = hashlib.sha256(data).hexdigest()
        with patch.multiple(hd, SIZE=len(data), SHA256="" if bad else digest, COUNT=1), \
                patch.object(hd.shutil, "disk_usage", return_value=type("Disk", (), {"free": 10**10})):
            return hd.install(self.root, self.zip, lambda n: None, lambda: cancel)

    def test_roundtrip(self):
        self.assertTrue(self.run_install())
        img = QImage(str(self.root / hd.NAME / "scene/1234567890ABCDEF.png"))
        self.assertEqual(img.pixelColor(0,0).alpha(),128)
        with self.assertRaises(FileExistsError):
            self.run_install()

    def test_incomplete_installs_are_invisible(self):
        self.assertFalse(self.run_install(cancel=True))
        with self.assertRaises(ValueError):
            self.run_install(bad=True)
        with self.assertRaises(ValueError):
            self.run_install("../bad.webp")
        self.assertFalse((self.root / hd.NAME).exists())
        self.assertEqual(set(self.root.iterdir()), {self.zip, self.source})
