import os
import unittest
from tempfile import TemporaryDirectory
from pathlib import Path

os.environ.setdefault("QT_QPA_PLATFORM","offscreen")
from save_history import History, FILES, SIZES, ERRORS


class SavesTest(unittest.TestCase):
    def setUp(self):
        tmp=TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.h=History(Path(tmp.name))
        self.h.live.mkdir(parents=True)
        for name,size in zip(FILES,SIZES):
            (self.h.live/name).write_bytes(bytes(size))

    def test_roundtrip(self):
        h=self.h
        h.begin()
        saved=h.entries()[0]
        self.assertRaises(OSError,History(h.root.parent).restore,saved)
        h.lock.unlock()
        path=h.live/"data.bin"
        path.write_bytes(b"x"*SIZES[0])
        h.restore(saved)
        self.assertEqual(path.read_bytes(),bytes(SIZES[0]))
        self.assertEqual(h.unpack(h.entries()[0])["data.bin"],b"x"*SIZES[0])

    def test_auto_and_quick(self):
        h=self.h
        h.begin()
        h.create("auto")
        self.assertEqual(len(h.entries()),1)
        (h.root/"quick").touch()
        h.poll(None,True)
        self.assertEqual(len(h.entries()),2)
        (h.live/"system.bin").write_bytes(b"y"*SIZES[1])
        h.poll(None,True)
        self.assertEqual(len(h.entries()),3)
        h.lock.unlock()

    def test_incomplete_and_duplicate_profiles(self):
        h=self.h
        h.begin()
        with self.assertRaises(OSError):
            History(h.root.parent).begin()
        h.lock.unlock()
        (h.live/"data.bin").write_bytes(b"partial")
        with self.assertRaises(ValueError):
            h.create("quick")
        self.assertEqual(len(h.entries()),1)

    def test_corruption(self):
        h=self.h
        h.create("quick")
        entry=h.entries()[0]
        entry.write_bytes(b"broken")
        before=h.read()
        with self.assertRaises(ERRORS):
            h.restore(entry)
        self.assertEqual(h.read(),before)
        self.assertFalse(h.lock.isLocked())
