"""Run with python -m unittest test_language_packs. No game files required."""
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch
from zipfile import ZipFile

import language_packs as lp


class LanguagePacks(unittest.TestCase):
    def setUp(self):
        work = TemporaryDirectory()
        self.addCleanup(work.cleanup)
        root = Path(work.name)
        self.source = root / "jp"
        self.target = root / "overlays/en"
        self.archive = root / "en.zip"
        self.file = self.source / lp.USR / lp.FILES[-1]
        self.file.parent.mkdir(parents=True)
        self.files = {}
        for name in lp.FILES:
            (self.source / lp.USR / name).write_bytes(b"abcdef")
            self.files[name] = dict(base=sha256(b"abcdef").hexdigest(), sha256=sha256(b"ef!ab").hexdigest(),
                                    ops=[[4, 2], [-1, 1], [0, 2]])
        swap = patch.dict(lp.PACKS)
        swap.start()
        self.addCleanup(swap.stop)
        self.package()

    def package(self):
        with ZipFile(self.archive, "w") as archive:
            archive.writestr("changes.bin", b"!" * len(lp.FILES))
            archive.writestr("manifest.json", json.dumps(dict(code="en", tag=lp.TAG, files=self.files, readme="Manual")))
        data = self.archive.read_bytes()
        lp.PACKS["en"] = (self.archive.name, len(data), sha256(data).hexdigest())

    def install(self):
        lp.install("en", self.archive, self.source, self.target)

    def test_roundtrip(self):
        self.assertFalse(lp.installed("en", self.target))
        self.install()
        self.assertTrue(lp.installed("en", self.target))
        self.assertEqual(self.file.read_bytes(), b"abcdef")
        for name in lp.FILES:
            self.assertEqual((self.target / lp.USR / name).read_bytes(), b"ef!ab")
        with self.assertRaises(FileExistsError):
            self.install()
        (self.target / lp.USR / lp.FILES[0]).write_bytes(b"")
        self.assertFalse(lp.installed("en", self.target))

    def test_bad_zip_and_wrong_game(self):
        data = self.archive.read_bytes()
        self.archive.write_bytes(b"!" + data[1:])
        with self.assertRaisesRegex(ValueError, "SHA-256"):
            self.install()
        self.assertFalse(self.target.exists())
        self.archive.write_bytes(data)
        self.file.write_bytes(b"abcde?")
        with self.assertRaisesRegex(ValueError, "Japanese"):
            self.install()
        self.assertEqual(list(self.target.parent.iterdir()), [])

    def test_invalid_delta_or_destination(self):
        item = self.files[lp.FILES[-1]]
        for ops in ([[5, 2]], [[0, 3]], [[-1, 10]], [[-2, 1]]):
            item["ops"] = ops
            self.package()
            with self.assertRaises(ValueError):
                self.install()
            self.assertFalse(self.target.exists())
        self.files["../../outside"] = item
        self.package()
        with self.assertRaisesRegex(ValueError, "contents"):
            self.install()
        self.assertFalse(self.target.exists())


class Catalog(unittest.TestCase):
    def test_languages(self):
        self.assertEqual(set(lp.PACKS), {"ru", "en", "es", "pt-br", "fr", "it", "de", "ko", "zh-cn"})
