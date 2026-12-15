"""Profile-local snapshots of completed Vita saves. Never edit a live save."""
from datetime import datetime
import hashlib
import json
import os
from pathlib import Path
import tempfile
import time
import zlib
from zipfile import ZipFile, ZIP_DEFLATED, BadZipFile
from PyQt6.QtCore import Qt, QLockFile
from PyQt6.QtGui import QPixmap
from PyQt6.QtWidgets import (QDialog, QVBoxLayout, QHBoxLayout, QLabel,
                             QListWidget, QPushButton, QMessageBox)

FILES = ("data.bin", "system.bin", ".slot0")
SIZES = (3686400, 122880, 844)
ERRORS = (OSError, ValueError, BadZipFile, KeyError, RuntimeError, zlib.error, EOFError)
LABELS = {
    "auto": ("Автокопия", "Automatic", "自動バックアップ"),
    "quick": ("Быстрая копия", "Quick backup", "クイックバックアップ"),
    "before": ("До восстановления", "Before restore", "復元前"),
    "title": ("История сохранений", "Save history", "セーブ履歴"),
    "empty": ("Копий пока нет", "No backups yet", "バックアップはありません"),
    "none": ("Без снимка", "No preview", "プレビューなし"),
    "restore": ("Восстановить", "Restore", "復元"),
    "close": ("Закрыть", "Close", "閉じる"),
    "copy": ("Создать копию", "Back up", "バックアップ"),
    "later": ("Восстановление после выхода из игры.", "Restores after exiting the game.", "ゲーム終了後に復元します。"),
    "help": ("F5 копирует записанный прогресс. F9 открывает историю.", "F5 backs up saved progress. F9 opens history.", "F5でセーブ済みのデータをコピー、F9で履歴を表示します。"),
    "confirm": ("Восстановить выбранную копию? Текущие файлы сохранятся отдельно.",
                "Restore this backup? Current files will be backed up first.",
                "このバックアップを復元しますか？現在のデータも別途保存されます。"),
    "busy": ("Профиль занят", "Profile in use", "使用中のプロフィール"),
    "invalid": ("Нет полного сохранения или копия повреждена.", "No complete save or backup is corrupt.", "セーブが未完了か、バックアップが破損しています。"),
    "queue": ("Выбрать копию", "Select backup", "バックアップを選択"),
    "queued": ("После выхода из игры подтвердите восстановление.", "Confirm the restore after exiting the game.", "ゲーム終了後に復元を確認してください。"),
    "done": ("Копия восстановлена", "Backup restored", "復元しました"),
}


def digest(data):
    return {name: hashlib.sha256(raw).hexdigest() for name, raw in data.items()}


def commit(path, data):
    with tempfile.NamedTemporaryFile(dir=path.parent, delete=False) as out:
        tmp = Path(out.name)
        try:
            out.write(data)
            out.flush()
            os.fsync(out.fileno())
            out.close()
            tmp.replace(path)
        finally:
            tmp.unlink(missing_ok=True)


class History:
    def __init__(self, profile):
        self.live = profile / "fs/savedata0"
        self.root = profile / "save-history"
        self.lock = QLockFile(str(self.root/"session.lock"))
        self.lock.setStaleLockTime(0)
        self.dialog = None
        self.pending = None
        self.queued = None
        self.previous = None
        self.stamp = None

    def entries(self):
        return sorted(self.root.glob("20*-*.zip"), reverse=True)

    def signature(self):
        try:
            return tuple((self.live/n).stat().st_mtime_ns for n in FILES)
        except FileNotFoundError:
            return None

    def read(self):
        start = self.signature()
        if start is None:
            raise ValueError()
        data = {}
        for name, size in zip(FILES, SIZES):
            path = self.live/name
            if path.is_symlink() or path.stat().st_size != size:
                raise ValueError()
            data[name] = path.read_bytes()
        if self.signature()!=start:
            raise ValueError()
        return data

    def unpack(self, entry):
        with ZipFile(entry) as z:
            if z.getinfo("checksums.json").file_size > 1024:
                raise ValueError()
            for name, size in zip(FILES, SIZES):
                if z.getinfo(name).file_size!=size:
                    raise ValueError()
            data = {n:z.read(n) for n in FILES}
            if digest(data)!=json.loads(z.read("checksums.json")):
                raise ValueError()
            return data

    def create(self, kind, preview=None, data=None):
        data = data or self.read()
        hashes = digest(data)
        if kind=="auto" and self.previous==hashes:
            return
        self.root.mkdir(parents=True,exist_ok=True)
        path = self.root/(datetime.now().strftime("%Y%m%d-%H%M%S-%f")+f"-{kind}.zip")
        tmp = path.with_suffix(".part")
        try:
            with ZipFile(tmp,"x",ZIP_DEFLATED,compresslevel=1) as z:
                for name,raw in data.items():
                    z.writestr(name,raw)
                z.writestr("checksums.json",json.dumps(hashes))
                if preview and preview.is_file():
                    z.write(preview,"preview.bmp")
            self.unpack(tmp)
            tmp.replace(path)
        finally:
            tmp.unlink(missing_ok=True)
        self.previous = hashes
        if kind=="auto":
            for old in sorted(self.root.glob("20*-auto.zip"),reverse=True)[12:]:
                old.unlink(missing_ok=True)

    def restore(self, entry):
        if not self.lock.tryLock(0):
            raise OSError("Profile in use")
        try:
            content = self.unpack(entry)
            if any((self.live/n).exists() for n in FILES):
                self.create("before")
            self.live.mkdir(parents=True, exist_ok=True)
            with tempfile.TemporaryDirectory(dir=self.live) as staging:
                for name,raw in content.items():
                    commit(Path(staging)/name,raw)
                old = {n:(self.live/n).read_bytes() for n in FILES if (self.live/n).exists()}
                changed = []
                try:
                    for n in FILES:
                        (Path(staging)/n).replace(self.live/n)
                        changed.append(n)
                except OSError:
                    for n in changed:
                        if n in old:
                            commit(self.live/n,old[n])
                        else:
                            (self.live/n).unlink(missing_ok=True)
                    raise
            self.previous = digest(content)
        finally:
            self.lock.unlock()

    def begin(self):
        self.root.mkdir(parents=True,exist_ok=True)
        if not self.lock.tryLock(0):
            raise OSError("Profile in use")
        try:
            for n in ("quick","history","capture","preview.bmp"):
                (self.root/n).unlink(missing_ok=True)
            self.pending = None
            self.queued = None
            self.stamp = self.signature()
            if self.stamp:
                try:
                    entries = self.entries()
                    if entries:
                        self.previous = digest(self.unpack(entries[0]))
                except ERRORS:
                    self.previous = None
                try:
                    self.create("auto")
                except ValueError:
                    pass
        except Exception:
            self.lock.unlock()
            raise

    def poll(self, owner, finished):
        now = time.monotonic()
        stamp = self.signature()
        if (self.root/"history").exists():
            (self.root/"history").unlink(missing_ok=True)
            self.show(owner)
        quick = self.root/"quick"
        capture = self.root/"capture"
        preview = self.root/"preview.bmp"
        if quick.exists() or stamp!=self.stamp:
            manual = quick.exists() or (self.pending and self.pending[0]=="quick")
            self.stamp = stamp
            quick.unlink(missing_ok=True)
            self.pending = ("quick" if manual else "auto", now)
            if not finished:
                preview.unlink(missing_ok=True)
                capture.touch()
        if self.pending:
            kind, start = self.pending
            if finished or (now-start>.55 and (not capture.exists() or now-start>3)):
                self.pending = None
                if stamp:
                    self.create(kind,preview if not capture.exists() else None)
                    if self.dialog:
                        self.dialog.refresh_entries()
                elif kind=="quick":
                    raise ValueError()

    def show(self, owner):
        if self.dialog and self.dialog.isVisible():
            self.dialog.raise_()
            return
        def tr(k):
            return LABELS[k][{"RU":0,"EN":1,"JP":2}[owner.lang]]
        dlg = QDialog(owner)
        self.dialog = dlg
        dlg.setWindowTitle("JAIL   /   "+tr("title"))
        dlg.setAttribute(Qt.WidgetAttribute.WA_DeleteOnClose)
        dlg.finished.connect(lambda _: setattr(self,"dialog",None))
        dlg.resize(835,430)
        dlg.setStyleSheet("QPushButton:disabled{color:#71747f} QListWidget{background:#191a22;border:none} QListWidget::item{padding:9px} QListWidget::item:selected{background:#bd1639}")
        layout = QVBoxLayout(dlg)
        header = QLabel(tr("title"))
        header.setStyleSheet("font-size:22px;font-weight:bold;padding:10px")
        layout.addWidget(header)
        row = QHBoxLayout()
        layout.addLayout(row,1)
        items = QListWidget()
        row.addWidget(items,1)
        image = QLabel()
        image.setFixedSize(460,265)
        image.setAlignment(Qt.AlignmentFlag.AlignCenter)
        image.setStyleSheet("background:#08090d;color:#bbb")
        row.addWidget(image)
        actions = QHBoxLayout()
        layout.addLayout(actions)
        tip = QLabel(tr("later" if owner.process else "help"))
        tip.setWordWrap(True)
        actions.addWidget(tip,1)
        copy,restore,close = [QPushButton(tr(k)) for k in ("copy","restore","close")]
        if owner.process:
            copy.hide()
            restore.setText(tr("queue"))
        for b in (copy,restore,close):
            b.setAutoDefault(False)
            actions.addWidget(b)
        close.clicked.connect(dlg.close)
        entries = []
        def select(index):
            image.setText(tr("none") if entries else tr("empty"))
            restore.setEnabled(0<=index<len(entries))
            if index<0 or index>=len(entries):
                return
            try:
                with ZipFile(entries[index]) as z:
                    pm = QPixmap()
                    if z.getinfo("preview.bmp").file_size<=1024*1024 and pm.loadFromData(z.read("preview.bmp"),"BMP"):
                        image.setPixmap(pm.scaled(image.size(),Qt.AspectRatioMode.KeepAspectRatio,Qt.TransformationMode.SmoothTransformation))
            except ERRORS:
                pass
        def refresh():
            items.clear()
            entries.clear()
            for path in self.entries():
                try:
                    stamp,kind = path.stem.rsplit("-",1)
                    date = datetime.strptime(stamp,"%Y%m%d-%H%M%S-%f")
                    items.addItem(date.strftime("%d.%m.%y   %H:%M:%S")+"    "+tr(kind))
                    entries.append(path)
                except (KeyError, ValueError):
                    continue
            copy.setEnabled(not owner.process and bool(self.signature()))
            items.setCurrentRow(0)
            select(items.currentRow())
        def act(load):
            if owner.process:
                if load and items.currentRow()>=0:
                    self.queued=entries[items.currentRow()]
                    tip.setText(tr("queued"))
                return
            try:
                if load:
                    entry=entries[items.currentRow()]
                    if QMessageBox.question(dlg,tr("restore"),tr("confirm"),QMessageBox.StandardButton.Yes|QMessageBox.StandardButton.No,QMessageBox.StandardButton.No)!=QMessageBox.StandardButton.Yes:
                        return
                    self.restore(entry)
                    tip.setText(tr("done"))
                else:
                    self.create("quick")
                refresh()
            except ERRORS as exc:
                QMessageBox.warning(dlg,tr("title"),tr("invalid")+"\n"+str(exc))
        items.currentRowChanged.connect(select)
        restore.clicked.connect(lambda:act(True))
        copy.clicked.connect(lambda:act(False))
        refresh()
        dlg.refresh_entries = refresh
        dlg.setModal(True)
        dlg.show()
        dlg.raise_()
        dlg.activateWindow()
        if not owner.process and self.queued:
            entry,self.queued=self.queued,None
            if entry in entries:
                items.setCurrentRow(entries.index(entry))
                act(True)
