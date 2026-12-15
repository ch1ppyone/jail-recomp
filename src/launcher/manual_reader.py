"""The same pre-rendered pages and 960x544 link rectangles as the SDL reader."""
from pathlib import Path
import os

from PyQt6.QtCore import Qt, QPointF, QRectF, QUrl
from PyQt6.QtGui import QDesktopServices, QPainter, QPixmap, QColor, QShortcut, QKeySequence
from PyQt6.QtWidgets import (QDialog, QVBoxLayout, QHBoxLayout, QLabel, QPushButton,
                             QWidget, QSlider, QMessageBox)

LANGS = ("RU", "EN", "JP")
COUNT = 22


def manual_dir(nativ):
    return Path(os.getenv("JAIL_MANUAL") or nativ / "assets/jail/manual").resolve()


class Sheet(QWidget):
    def __init__(self, reader):
        super().__init__(reader)
        self.reader = reader
        self.setMouseTracking(True)
        self.setMinimumSize(480, 272)
        self.offset = QPointF()
        self.start = None
        self.zoom = 1.0
        self.links = []
        self.pixmap = QPixmap()

    def bounds(self):
        scale = min(self.width()/960, self.height()/544) * self.zoom
        w, h = 960*scale, 544*scale
        dx, dy = max(0, (w-self.width())/2), max(0, (h-self.height())/2)
        self.offset = QPointF(max(-dx, min(dx, self.offset.x())),
                              max(-dy, min(dy, self.offset.y())))
        return QRectF((self.width()-w)/2, (self.height()-h)/2, w, h).translated(self.offset)

    def paintEvent(self, event):
        p = QPainter(self)
        p.fillRect(self.rect(), QColor("#08090e"))
        if self.pixmap.isNull():
            p.setPen(QColor("white"))
            p.drawText(self.rect(), Qt.AlignmentFlag.AlignCenter,
                       self.reader.tr2("Страница недоступна", "Page unavailable","ページを表示できません"))
            return
        p.setRenderHint(QPainter.RenderHint.SmoothPixmapTransform)
        p.drawPixmap(self.bounds(), self.pixmap, QRectF(self.pixmap.rect()))

    def target(self, pos):
        r = self.bounds()
        x = (pos.x()-r.left())*960/r.width()
        y = (pos.y()-r.top())*544/r.height()
        return next((dest for l,t,right,b,dest in self.links if l<=x<right and t<=y<b), None)

    def mousePressEvent(self, ev):
        if ev.button() == Qt.MouseButton.LeftButton:
            self.start = ev.position()
            self.old = self.offset

    def mouseMoveEvent(self, ev):
        if self.start is not None:
            self.offset = self.old + ev.position() - self.start
            self.update()
            self.setCursor(Qt.CursorShape.ClosedHandCursor)
        else:
            self.setCursor(Qt.CursorShape.PointingHandCursor if self.target(ev.position())
                           else Qt.CursorShape.OpenHandCursor if self.zoom>1 else Qt.CursorShape.ArrowCursor)

    def mouseReleaseEvent(self, ev):
        if self.start is None:
            return
        click = (self.start-ev.position()).manhattanLength() < 5
        self.start = None
        self.unsetCursor()
        dest = self.target(ev.position())
        if click and dest:
            self.reader.show_page(dest)

    def wheelEvent(self, ev):
        if ev.angleDelta().y():
            self.reader.magnify(0.25 if ev.angleDelta().y()>0 else -0.25)

    def mouseDoubleClickEvent(self, ev):
        self.reader.magnify(0)


class Manual(QDialog):
    def __init__(self, owner, root, lang):
        super().__init__(owner)
        self.root, self.lang, self.page = root, lang, 1
        self.ui_lang = lang
        self.tr2 = lambda ru,en,jp: {"RU":ru,"EN":en,"JP":jp}[lang]
        tr = self.tr2
        self.setWindowTitle("Tokyo Ghoul [JAIL]   /   "+tr("Руководство","Game Manual","ゲーム説明書"))
        self.setWindowFlags(self.windowFlags() | Qt.WindowType.WindowMaximizeButtonHint)
        screen = self.screen().availableGeometry()
        self.resize(min(1200, screen.width()-32), min(800, screen.height()-60))
        self.setStyleSheet("""
            QWidget { color:#eeeef3; background:#14151c; font-size:14px; }
            QLabel#title { font-weight:700; letter-spacing:2px; color:#ff4867; }
            QPushButton { background:#21232e; border:1px solid #363947; border-radius:4px;
                          padding:7px 11px; color:white; }
            QPushButton:hover, QPushButton:focus { border-color:#ef365c; }
            QPushButton:checked { background:#cb173e; border-color:#f43356; }
            QPushButton:disabled { color:#777986; }
            QSlider::groove:horizontal { height:4px; background:#373946; }
            QSlider::sub-page:horizontal { background:#d71d44; }
            QSlider::handle:horizontal { background:white; width:12px; margin:-5px 0; border-radius:6px; }
        """)
        layout = QVBoxLayout(self)
        layout.setContentsMargins(0,0,0,0)
        layout.setSpacing(0)
        def strip():
            row = QHBoxLayout()
            row.setContentsMargins(16,10,16,10)
            row.setSpacing(8)
            layout.addLayout(row)
            return row
        def button(row, caption, fn):
            b = QPushButton(caption)
            b.setAutoDefault(False)
            b.setCursor(Qt.CursorShape.PointingHandCursor)
            b.clicked.connect(fn)
            row.addWidget(b)
            return b
        top = strip()
        title = QLabel("JAIL   /   "+tr("РУКОВОДСТВО","MANUAL","ゲーム説明書"))
        title.setObjectName("title")
        top.addWidget(title)
        top.addStretch()
        button(top,tr("Содержание","Contents","目次"),lambda:self.show_page(2))
        self.languages = {}
        for code in LANGS:
            b = button(top,code,lambda _,k=code:self.show_page(self.page,k))
            b.setCheckable(True)
            self.languages[code] = b
        button(top,"PDF",self.open_pdf)
        button(top,tr("Закрыть","Close","閉じる"),self.reject)
        self.sheet = Sheet(self)
        layout.addWidget(self.sheet,1)
        bottom = strip()
        self.prev = button(bottom,"‹",lambda:self.show_page(self.page-1))
        self.counter = QLabel()
        bottom.addWidget(self.counter)
        self.next = button(bottom,"›",lambda:self.show_page(self.page+1))
        self.slider = QSlider(Qt.Orientation.Horizontal)
        self.slider.setRange(1,COUNT)
        self.slider.valueChanged.connect(self.show_page)
        self.slider.setTracking(False)
        bottom.addWidget(self.slider,1)
        button(bottom,"−",lambda:self.magnify(-.25))
        self.percent = button(bottom,"100%",lambda:self.magnify(0))
        self.percent.setToolTip(tr("Вписать страницу","Fit page","ページ全体を表示"))
        button(bottom,"+",lambda:self.magnify(.25))
        for keys, fn in [
            (["Left","PgUp"],self.prev.click),(["Right","PgDown"],self.next.click),
            (["Home"],lambda:self.show_page(1)),(["End"],lambda:self.show_page(COUNT)),
            (["C"],lambda:self.show_page(2)),(["+","="],lambda:self.magnify(.25)),
            (["-"],lambda:self.magnify(-.25)),(["0"],lambda:self.magnify(0))]:
            for key in keys:
                QShortcut(QKeySequence(key),self,activated=fn)
        self.show_page(1)

    def show_page(self, page, code=None):
        self.lang = code or self.lang
        self.page = max(1,min(COUNT,page))
        for k,b in self.languages.items():
            b.setChecked(k==self.lang)
        self.prev.setEnabled(self.page>1)
        self.next.setEnabled(self.page<COUNT)
        self.counter.setText(f"{self.page:02} / {COUNT}")
        self.slider.blockSignals(True)
        self.slider.setValue(self.page)
        self.slider.blockSignals(False)
        self.sheet.pixmap = QPixmap(str(self.root/f"{self.lang}-{self.page:02}.png"))
        self.sheet.links = []
        try:
            for row in (self.root/f"{self.lang}.links").read_text(encoding="ascii").splitlines():
                n,x,y,r,b,dest = map(int,row.split())
                if n==self.page:
                    self.sheet.links.append((x,y,r,b,dest))
        except (OSError,ValueError):
            pass
        if not code:
            self.sheet.offset = QPointF()
        self.sheet.update()

    def magnify(self, delta):
        old = self.sheet.zoom
        self.sheet.zoom = max(1,min(4,old+delta)) if delta else 1
        self.sheet.offset *= self.sheet.zoom/old
        self.percent.setText(f"{self.sheet.zoom:.0%}")
        self.sheet.update()

    def open_pdf(self):
        path = self.root/f"{self.lang}.pdf"
        if not path.is_file() or not QDesktopServices.openUrl(QUrl.fromLocalFile(str(path))):
            QMessageBox.warning(self,"PDF",str(path))


def open_manual(owner, nativ, default="RU"):
    previous = getattr(owner, "manual", None)
    if previous is None or previous.ui_lang != default:
        owner.manual = Manual(owner, manual_dir(nativ), default)
        if previous is not None:
            owner.manual.show_page(previous.page)
            owner.manual.magnify(previous.sheet.zoom-1)
            previous.deleteLater()
    owner.manual.exec()
