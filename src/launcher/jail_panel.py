"""Cross-platform pre-game panel. The running game owns settings until exit."""
from __future__ import annotations

from hashlib import sha256
import os
from pathlib import Path
import sys
import subprocess
import tempfile
from urllib.error import HTTPError
from PyQt6.QtCore import QIODevice, QProcess, QProcessEnvironment, QSaveFile, Qt, QTimer, QUrl, QRectF, QSize, QThread, pyqtSignal
from PyQt6.QtGui import QIcon, QPainter, QPixmap, QColor, QLinearGradient, QDesktopServices
from PyQt6.QtWidgets import (QProgressDialog, QFileDialog, QButtonGroup, QApplication, QWidget, QLabel, QPushButton, QComboBox,
    QHBoxLayout, QVBoxLayout, QTabWidget, QSlider, QMessageBox)
import pyqt_launcher as setup
import hybrid_hd
import language_packs
from save_history import History, ERRORS as HISTORY_ERRORS
from launcher_i18n import LANGUAGES, TEXT, translate
from manual_reader import open_manual, manual_dir

PROFILE = setup.RECOMP_DIR
DESKTOP = os.environ.get("JAIL_DESKTOP")
TEXTURES = (setup.LIBRARY if setup.APP_MODE else setup.ROOT) / "textures"
# Indices are shared with the in-game language selector and the local desktop helper.
GAME_LANGUAGES = {"ru":"Русский", "en":"English", "jp":"日本語", "pt-br":"Português (BR)",
                  "es":"Español", "fr":"Français", "de":"Deutsch", "it":"Italiano",
                  "zh-cn":"简体中文", "ko":"한국어"}

STYLE = """
QWidget {background:#101116;color:#f4f3f5;font-size:14px;}
QLabel {background:transparent;}
QLabel#section {color:#eb5166;font-size:12px;font-weight:700;letter-spacing:1.6px;}
QLabel#info {color:#adb1be;font-size:13px;}
QLabel:disabled,QComboBox:disabled,QPushButton:disabled {color:#818491;}
QPushButton,QComboBox {border:1px solid #383a45;background:#20212a;border-radius:5px;padding:7px 12px;}
QPushButton:hover,QComboBox:hover,QPushButton:focus,QComboBox:focus {border-color:#e44a62;}
QComboBox::drop-down {width:23px;border:none;}
QComboBox QAbstractItemView {background:#20212a;selection-background-color:#ae1634;padding:5px;}
QPushButton#play {background:#da183b;border:none;font-size:16px;font-weight:800;letter-spacing:2px;}
QPushButton#play:hover,QPushButton#play:focus {background:#fb3050;}
QPushButton#play:disabled {background:#462532;}
QPushButton#language {font-size:12px;font-weight:600;background:#191a22;border:0;padding:6px 10px;color:#b9bbca;}
QPushButton#language:checked {background:#ca173a;color:white;}
QPushButton#language:hover {color:white;}
QTabWidget::pane {border:0;border-top:1px solid #32333d;}
QTabBar::tab {color:#aaadbb;padding:14px 13px;font-size:15px;font-weight:600;border-bottom:3px solid transparent;}
QTabBar::tab:selected {border-bottom:3px solid #f12649;color:white;}
QTabBar::tab:hover {color:#ff5069;}
QSlider::groove:horizontal {height:4px;background:#383942;}
QSlider::sub-page:horizontal {background:#dc2447;}
QSlider::handle:horizontal {background:white;width:13px;margin:-5px 0;border-radius:6px;}
"""

class Banner(QWidget):
    def __init__(self):
        super().__init__()
        self.art = QPixmap(str(setup.NATIV / "assets/jail/kaneki-banner.png"))
        self.setMinimumHeight(52)
        self.setMaximumHeight(170)

    def sizeHint(self):
        return QSize(0, 170)

    def paintEvent(self, event):
        p = QPainter(self)
        w,h = self.width(),self.height()
        p.fillRect(self.rect(),QColor("#090a0f"))
        if not self.art.isNull() and w:
            p.setRenderHint(QPainter.RenderHint.SmoothPixmapTransform)
            # SP00.usm at 0.5 s. Keep the central eye strip visible on wide windows.
            scale = max(h/self.art.height(), min(w/self.art.width(), h/140))
            width, height = self.art.width()*scale, self.art.height()*scale
            left = w-width
            top = (h-height)/2
            p.drawPixmap(QRectF(left,top,width,height),self.art,QRectF(self.art.rect()))
        else:
            left = 0
        gradient = QLinearGradient(max(0,left),0,w,0)
        for t,color in [(0,"#090a0f"),(.31,"#ec0b0c11"),(.70,"#05000000"),(1,"#39000000")]:
            gradient.setColorAt(t,QColor(color))
        p.fillRect(self.rect(),gradient)
        p.translate(24, h/2)
        compact = h < 114
        p.fillRect(0,-16 if compact else -47,4,32 if compact else 94,QColor("#f32046"))
        lines = [(22,8,"JAIL   /   RECOMPILED","#ffffff")] if compact else [
            (17,-30,"T O K Y O   G H O U L","#ffffff"), (59,24,"JAIL","#ffffff"),
            (12,47,"R E C O M P I L E D","#ff536e")]
        for size,y,text,color in lines:
            font=p.font()
            font.setBold(True)
            font.setPixelSize(size)
            p.setFont(font)
            p.setPen(QColor(color))
            p.drawText(22,y,text)

def button(text, fn):
    b=QPushButton(text)
    b.clicked.connect(fn)
    b.setCursor(Qt.CursorShape.PointingHandCursor)
    return b

def label(text, style="info"):
    l=QLabel(text)
    l.setObjectName(style)
    return l

def installed():
    manifest = TEXTURES / "JAIL-Hybrid-HD" / "manifest.csv"
    try:
        return manifest.is_file() and manifest.stat().st_size > 0
    except OSError:
        return False


class LanguageInstaller(QThread):
    progress = pyqtSignal(int)

    def __init__(self, parent, code, target, local):
        super().__init__(parent)
        self.code, self.target, self.local = code, target, local
        self.error = None
        self.success = False

    def run(self):
        try:
            name, size, _ = language_packs.PACKS[self.code]
            with tempfile.TemporaryDirectory() as tmp:
                path = self.local or Path(tmp) / name
                if not self.local:
                    url = f"https://github.com/ch1ppyone/jail-recomp/releases/download/{language_packs.TAG}/{name}"
                    with hybrid_hd.download(url) as src, path.open("wb") as dst:
                        while chunk := src.read(1024 * 1024):
                            if self.isInterruptionRequested():
                                return
                            if dst.tell() + len(chunk) > size:
                                raise ValueError("Unexpected archive size")
                            dst.write(chunk)
                            self.progress.emit(dst.tell() * 90 // size)
                if self.isInterruptionRequested():
                    return
                self.progress.emit(90)
                language_packs.install(self.code, path, setup.GAME_DIR/"app0", self.target)
                self.success = True
        except HTTPError as exc:
            exc.close()
            self.error = "Пакет недоступен на GitHub. Установите ZIP с диска или попробуйте позже." if exc.code == 404 else str(exc)
        except Exception as exc:
            self.error = str(exc)


class VitaExporter(QThread):
    progress = pyqtSignal(int)

    def __init__(self, parent, code, overlay, path):
        super().__init__(parent)
        self.code, self.overlay, self.path = code, overlay, path
        self.error = None
        self.success = False

    def run(self):
        try:
            if DESKTOP:
                path = Path(os.environ["JAIL_VITA_ZIPS"]) / language_packs.vita_name(self.code)
                data = path.read_bytes()
                if sha256(data).hexdigest() != language_packs.VITA_SHA256[self.code]:
                    raise ValueError("Invalid reference ZIP")
            else:
                data = language_packs.vita_zip(self.code, self.overlay, setup.GAME_DIR/"app0")
            self.progress.emit(60)
            if self.isInterruptionRequested():
                return
            out = QSaveFile(self.path)
            if not out.open(QIODevice.OpenModeFlag.WriteOnly) or out.write(data) != len(data):
                raise OSError(out.errorString())
            if self.isInterruptionRequested():
                out.cancelWriting()
                return
            if not out.commit():
                raise OSError(out.errorString())
            self.success = True
        except (ValueError, FileNotFoundError):
            self.error = "Файлы локализации не прошли проверку. Переустановите пакет."
        except Exception as exc:
            self.error = str(exc)


class Binding(setup.KeyButton):
    def begin_capture(self):
        super().begin_capture()
        self.setText(self.window().text_for("Введите…"))

    def focusOutEvent(self,event):
        if self._capturing:
            self._capturing=False
            self.set_idle_text(self._idle)
        super().focusOutEvent(event)

class Choice(QComboBox):
    def paintEvent(self,event):
        super().paintEvent(event)
        if self.isEnabled():
            painter=QPainter(self)
            painter.setRenderHint(QPainter.RenderHint.Antialiasing)
            painter.setPen(QColor("#dadce6"))
            x,y=self.width()-18,self.height()//2
            painter.drawLine(x-4,y-2,x,y+2)
            painter.drawLine(x,y+2,x+4,y-2)

class Installation(setup.GameInputs):
    """Manage game files without replacing a player's profile or saves."""
    def __init__(self, panel):
        self.panel = panel
        self._pkg_cache = {}
        self.inputs = {}
        self.selected = {}
        self.running = False
        self.process = QProcess(panel)
        self.process.setWorkingDirectory(str(setup.NATIV))
        self.process.setProcessChannelMode(QProcess.ProcessChannelMode.MergedChannels)
        self.process.finished.connect(self.finished)
        self.process.errorOccurred.connect(self.error)
        self.log = panel.ini.path.parent / "build-launcher.log"
        panel.tab("Установка")
        self.page = panel.tabs.count()-1
        panel.section(0, "ФАЙЛЫ ИГРЫ")
        panel.section(1, "СБОРКА")
        self.rows = []
        self.files = [("Игра", "pkg"), ("Лицензия", "licence"), ("Прошивка", "firmware")]
        for title, key in self.files:
            line = QHBoxLayout()
            line.addWidget(QLabel(title))
            line.addStretch()
            value = label("")
            line.addWidget(value)
            self.rows.append(value)
            line.addWidget(button("Выбрать", lambda _, k=key: self.choose(k)))
            panel.columns[0].addLayout(line)
        self.state = QLabel()
        panel.add(1, self.state)
        self.detail = label("")
        self.detail.setWordWrap(True)
        panel.add(1, self.detail)
        self.build = button("", self.start)
        panel.add(1, self.build)
        self.check = button("Проверить файлы", self.refresh)
        self.folder = button("Папка игры", self.open_folder)
        self.logs = button("Журнал сборки", lambda: QDesktopServices.openUrl(QUrl.fromLocalFile(str(self.log))))
        panel.tools(self.check, self.folder, self.logs)
        self.refresh()

    def open_folder(self):
        path = setup.DATA_DIR
        try:
            path.mkdir(parents=True, exist_ok=True)
            QDesktopServices.openUrl(QUrl.fromLocalFile(str(path)))
        except OSError as exc:
            QMessageBox.warning(self.panel, self.panel.text_for("Папка игры"), str(exc))

    def choose(self, key):
        filters = {"pkg":"*.pkg *.PKG", "licence":"*.rif *.RIF work.bin", "firmware":"*.pup *.PUP"}
        path, _ = QFileDialog.getOpenFileName(self.panel, self.panel.text_for("Выберите файл"), "", filters[key])
        if path:
            self.selected[key] = Path(path)
            self.refresh()

    def update_tooltip(self, row):
        path = row.property("invalidPath")
        if path:
            row.setToolTip(path+"\n"+self.panel.text_for("Файл не подходит для этой игры."))

    def refresh(self):
        if self.running:
            return
        self.detect_all()
        self.inputs.update(self.selected)
        valid = True
        for row, (_, key) in zip(self.rows, self.files):
            path = self.inputs[key]
            ok = bool(path and path.exists())
            detail = ""
            if ok:
                try:
                    ok, detail = {"pkg":self.pkg_info, "licence":self.licence_info,
                                  "firmware":self.pup_info}[key](path)
                except OSError as exc:
                    ok, detail = False, str(exc)
            valid &= ok
            self.panel.message(row, "Готово" if ok else "Проверьте файл" if path and path.exists() else "Отсутствует")
            row.setProperty("invalidPath", str(path) if not ok and detail else "")
            row.setToolTip(str(path) if path else "")
            self.update_tooltip(row)
            row.setStyleSheet("color:#a1dbbf" if ok else "color:#ff627e")
        self.ready = setup.build_ready()
        self.panel.message(self.state, "Готово к запуску" if self.ready else "Требуется установка")
        self.panel.message(self.detail, "Пересборка обновит исполняемый файл. Сохранения и настройки останутся на месте."
                            if self.ready else "Проверьте файлы игры и запустите сборку. Это может занять несколько минут.")
        self.panel.message(self.build, "Пересобрать игру" if self.ready else "Установить игру")
        self.build.setEnabled(valid or self.ready)
        self.logs.setEnabled(self.log.is_file())
        self.panel.play.setEnabled(self.ready)

    def start(self):
        self.refresh()
        if self.running or self.panel.pack_job or not self.build.isEnabled():
            return
        if self.ready:
            self.queue = [[str(setup.PIPELINE), "build", setup.TITLE]]
        else:
            data = self.inputs
            self.queue = [[str(setup.PIPELINE), *args] for args in (
                ["firmware", str(data["firmware"])],
                ["licenses", "import", str(data["licence"])],
                ["add", str(data["pkg"]), "--license", str(data["licence"])])]
        try:
            self.log.parent.mkdir(parents=True, exist_ok=True)
            self.log.write_text("", encoding="utf-8")
        except OSError as exc:
            QMessageBox.warning(self.panel, self.panel.text_for("Журнал сборки"), str(exc))
            return
        self.running = True
        self.panel.tabs.widget(self.page).setEnabled(False)
        self.panel.play.setEnabled(False)
        env = QProcessEnvironment.systemEnvironment()
        env.insert("ATIV_DUMP", str(setup.DUMP))
        env.insert("ATIV_PACKS", str(setup.NATIV/"packs"))
        env.insert(setup.TOOLCHAIN_ENV, str(setup.TOOLCHAIN))
        env.insert("JAIL_PROFILE", str(self.panel.ini.path.parent))
        if not env.contains("JOBS"):
            env.insert("JOBS", str(min(6, os.cpu_count() or 1)))
        self.process.setProcessEnvironment(env)
        self.next_stage()

    def next_stage(self):
        args = self.queue.pop(0)
        self.panel.message(self.state, {"firmware":"Установка прошивки…", "licenses":"Импорт лицензии…"}.get(args[1], "Сборка игры…"))
        self.process.setStandardOutputFile(str(self.log), QIODevice.OpenModeFlag.Append)
        self.process.start(sys.executable, ["-B", "-u", *args])

    def error(self, code):
        if code == QProcess.ProcessError.FailedToStart:
            self.finished(1, QProcess.ExitStatus.CrashExit)

    def finished(self, code, status):
        success = code == 0 and status == QProcess.ExitStatus.NormalExit
        if success and self.queue:
            self.next_stage()
            return
        self.running = False
        self.panel.tabs.widget(self.page).setEnabled(True)
        self.refresh()
        self.panel.message(self.state, "Сборка завершена" if success and self.ready else "Ошибка сборки. Откройте журнал.")


def preferences(profile):
    # Keep launcher preferences outside the game settings and clean install tree.
    folder = setup.LOG_PATH.parent if profile == setup.RECOMP_DIR else profile
    return setup.IniFile(folder/"launcher-language.ini")


def read_language(profile):
    lang = preferences(profile).read().get("language", "RU")
    return lang if lang in LANGUAGES else "RU"


def launcher_icon():
    name = "icon-macos-512.png" if sys.platform=="darwin" else "jail.ico" if sys.platform=="win32" else "icon-256.png"
    return QIcon(str(setup.NATIV / "assets/jail" / name))


class Panel(QWidget):
    def __init__(self,profile=PROFILE):
        super().__init__()
        self.setWindowTitle("Tokyo Ghoul  /  JAIL Recompiled")
        self.setWindowIcon(launcher_icon())
        self.resize(min(1000,self.screen().availableGeometry().width()),min(676,self.screen().availableGeometry().height()-38))
        self.preferences=preferences(profile)
        self.lang=read_language(profile)
        self.messages={}
        self.ini=setup.IniFile(profile / "settings.ini")
        self.log=profile / "game-launch.log"
        self.history=History(profile)
        self.fields={}
        self.process=None
        self.setStyleSheet(STYLE)
        layout=QVBoxLayout(self)
        layout.setContentsMargins(0,0,0,0)
        layout.setSpacing(0)
        layout.addWidget(Banner())
        self.tabs=QTabWidget()
        self.tabs.tabBar().setDrawBase(False)
        self.tabs.tabBar().setExpanding(False)
        layout.addWidget(self.tabs,1)
        self.tab("Графика")
        self.section(0,"ЭКРАН")
        self.combo(0,"jail_aspect","Формат",["Авто","Vita",*setup.WINDOW_RATIOS],2)
        self.combo(0,"render_scale","Масштаб рендера",{i:f"{i}×" for i in range(1,7)},2)
        self.combo(0,"frame_rate","Частота кадров",{n:f"{n} FPS" for n in (30,60,120,144)},60)
        self.combo(0,"fullscreen","Полный экран")
        self.combo(0,"osd","Счётчик FPS",["Выкл.","Вкл.","Подробный"])
        self.section(1,"ИЗОБРАЖЕНИЕ")
        aa=["Выкл.","FXAA"]+(["FXAA HD"] if sys.platform=="darwin" else [])
        self.combo(1,"post_aa","Сглаживание",aa,len(aa)-1)
        self.combo(1,"anisotropy","Анизотропия",{n:f"{n}×" for n in (1,2,4,8,16)},16)
        self.slider(1,"sharpen","Резкость",35,0,100,100)
        self.slider(1,"jail_hud","Положение HUD",100,0,100)
        self.combo(0,"jail_msaa","MSAA",{1:"Выкл.",2:"2×",4:"4×"},1)
        self.slider(1,"jail_sat","Насыщенность",100,50,150)
        self.slider(1,"jail_contrast","Контраст",100,50,150)
        presets=[button("Classic   /   30 FPS",lambda:self.preset(False)),
                 button("HD   /   60 FPS",lambda:self.preset(True))]
        if sys.platform.startswith("linux"):
            presets.append(button("Handheld   /   16:10",self.handheld))
        self.tools(*presets)
        self.tab("Звук и текст")
        self.section(0,"ЗВУК")
        self.slider(0,"volume","Громкость",100,0,100,100)
        self.slider(0,"jail_bgm","Музыка",100,0,100)
        self.slider(0,"jail_voice","Голоса",100,0,100)
        self.slider(0,"jail_fx","Эффекты",100,0,100)
        self.combo(0,"jail_level","Выравнивание громкости")
        self.section(1,"ДИАЛОГИ")
        self.game_language = self.combo(1, "jail_game_language", "Язык игры",
                                       GAME_LANGUAGES.values(), 0 if DESKTOP else 2)
        self.vita_export = button("Экспорт для PS Vita", self.export_vita)
        if not DESKTOP:
            self.language_status = label("")
            self.add(1, self.language_status)
            self.language_download = button("Скачать локализацию", lambda: self.download_language(False))
            self.language_import = button("Установить ZIP", lambda: self.download_language(True))
            line = QHBoxLayout()
            line.addWidget(self.language_download)
            line.addWidget(self.language_import)
            line.addWidget(self.vita_export)
            self.columns[1].addLayout(line)
        else:
            self.add(1, self.vita_export)
        self.game_language.currentIndexChanged.connect(self.scan_language)
        self.slider(1,"jail_size","Размер",100,85,115)
        self.slider(1,"jail_panel","Непрозрачность",100,0,100)
        self.tools(label("F3   /   Журнал и озвучка"))
        self.tab("Управление")
        self.section(0,"УСТРОЙСТВА")
        self.combo(0,"input_mode","Ввод",{"auto":"Авто","pad":"Геймпад","kbm":"Клавиатура"},"auto")
        self.combo(0,"jail_prompts","Значки кнопок",["Авто","Клавиатура","PlayStation","Xbox"])
        self.combo(0,"jail_cross_confirm","Подтверждение",["Круг / B","Крест / A"],1)
        self.combo(0,"jail_clicks","Клики в игре",default=1)
        self.combo(0,"shoulder_buttons","Кнопки L и R",{"triggers":"Триггеры","bumpers":"Бамперы"},"triggers")
        self.slider(0,"jail_rumble","Вибрация",65,0,100)
        self.section(1,"КЛАВИШИ")
        self.keys={}
        for i in range(12,20,2):
            line=QHBoxLayout()
            for key,caption,_,default in setup.KEY_BINDINGS[i:i+2]:
                b=Binding(default)
                b.setMinimumWidth(94)
                b.captured.connect(b.set_idle_text)
                self.keys[key]=(b,default)
                caption=caption.split(" (")[0]
                line.addWidget(QLabel({"Cross":"Крест","Circle":"Круг","Square":"Квадрат","Triangle":"Треугольник"}.get(caption,caption)))
                line.addWidget(b)
            self.columns[1].addLayout(line)
        self.tools(button("Сбросить клавиши",self.reset_keys),label("Нажмите на кнопку и введите новую клавишу."))
        self.tab("Hybrid HD")
        self.section(0,"ТЕКСТУРЫ")
        self.combo(0,"jail_hd","Hybrid HD",default=1)
        self.hd_info=label("")
        self.hd_info.setWordWrap(True)
        self.add(0,self.hd_info)
        self.section(1,"4×   /   654 MB")
        tip=label("Для установки нужно 7 ГБ. Можно выбрать ZIP с диска.")
        tip.setWordWrap(True)
        self.add(1,tip)
        self.pack_job = None
        self.hd_download = button("Скачать Hybrid HD",lambda: self.download_hd(False))
        self.hd_import = button("Установить ZIP",lambda: self.download_hd(True))
        self.tools(self.hd_download,self.hd_import,button("Папка текстур",self.folder),button("Обновить список",self.scan))
        footer=QHBoxLayout()
        footer.setSpacing(14)
        footer.setContentsMargins(24,15,24,22)
        self.status=label("")
        self.status.setWordWrap(True)
        footer.addWidget(self.status,1)
        footer.addWidget(button("Сохранения",lambda:self.history.show(self)))
        footer.addWidget(button("Руководство",lambda:open_manual(self,setup.NATIV,self.lang)))
        footer.addWidget(button("Сохранить",self.save))
        self.play=button("▶   ИГРАТЬ",self.launch)
        self.play.setObjectName("play")
        self.play.setFixedSize(211,48)
        footer.addWidget(self.play)
        layout.addLayout(footer)
        self.timer=QTimer(self)
        self.timer.timeout.connect(self.poll)
        self.reload()
        self.install = Installation(self)
        self.setup_languages()
        if not self.install.ready or "--setup" in sys.argv:
            self.tabs.setCurrentIndex(self.install.page)

    def text_for(self, source):
        return translate(self.lang, source)

    def message(self, widget, source, **values):
        # Keep the template so even an in-progress build can change language.
        self.messages[widget] = (source, values)
        widget.setText(self.text_for(source).format(**values) if values else self.text_for(source))

    def setup_languages(self):
        self.tab_names = [self.tabs.tabText(i) for i in range(self.tabs.count())]
        self.options = [(c, i, c.itemText(i)) for c in self.findChildren(Choice)
                        for i in range(c.count()) if c.itemText(i) in TEXT]
        for kind in (QLabel, QPushButton):
            for widget in self.findChildren(kind):
                if widget not in self.messages and widget.text() in TEXT and not isinstance(widget, Binding):
                    self.messages[widget] = (widget.text(), {})
        bar = QWidget()
        row = QHBoxLayout(bar)
        row.setContentsMargins(0, 0, 24, 10)
        row.setSpacing(4)
        self.language_group = QButtonGroup(self)
        self.languages = {}
        for code, name in LANGUAGES.items():
            b = button("日本語" if code=="JP" else code, lambda _, lang=code: self.set_language(lang))
            b.setObjectName("language")
            b.setCheckable(True)
            b.setAccessibleName(name)
            b.setToolTip(name)
            self.language_group.addButton(b)
            self.languages[code] = b
            row.addWidget(b)
        self.tabs.setCornerWidget(bar)
        self.set_language(self.lang)

    def set_language(self, lang):
        changed = lang != self.lang
        self.lang = lang
        self.languages[lang].setChecked(True)
        self.tabs.cornerWidget().setAccessibleName(self.text_for("Язык лаунчера"))
        for i, name in enumerate(self.tab_names):
            self.tabs.setTabText(i, self.text_for(name))
        for combo, i, source in self.options:
            combo.setItemText(i, self.text_for(source))
        for widget, (source, values) in self.messages.items():
            text = self.text_for(source)
            widget.setText(text.format(**values) if values else text)
        for row in self.install.rows:
            self.install.update_tooltip(row)
        self.update_pack_text()
        if changed:
            try:
                self.preferences.update({"language":lang})
            except OSError as exc:
                QMessageBox.warning(self,self.text_for("Не удалось сохранить"),str(exc))

    def closeEvent(self, event):
        if self.pack_job:
            self.pack_job.requestInterruption()
            event.ignore()
        elif self.install.running:
            self.message(self.status, "Дождитесь завершения сборки")
            event.ignore()
        else:
            event.accept()

    def tab(self,title):
        page=QWidget()
        self.tabs.addTab(page,title)
        self.body=QVBoxLayout(page)
        self.body.setContentsMargins(24,19,24,10)
        grid=QHBoxLayout()
        grid.setSpacing(24)
        self.body.addLayout(grid,1)
        self.columns=[QVBoxLayout(),QVBoxLayout()]
        for col in self.columns:
            col.setSpacing(12)
            grid.addLayout(col,1)

    def tools(self,*items):
        for col in self.columns:
            col.addStretch(1)
        line=QHBoxLayout()
        for item in items:
            line.addWidget(item)
        line.addStretch()
        self.body.addLayout(line)

    def add(self,col,widget):
        self.columns[col].addWidget(widget)

    def section(self,col,text):
        self.add(col,label(text,"section"))

    def field(self,col,key,title,control,default):
        line=QHBoxLayout()
        line.addWidget(QLabel(title),1)
        line.addWidget(control)
        self.columns[col].addLayout(line)
        self.fields[key]=(control,default)

    def combo(self,col,key,title,choices=("Выкл.","Вкл."),default=0):
        c=Choice()
        c.setFixedWidth(179)
        for value,text in (choices.items() if isinstance(choices,dict) else enumerate(choices)):
            c.addItem(text,value)
        self.field(col,key,title,c,default)
        return c

    def slider(self,col,key,title,default,lo,hi,divisor=1):
        slider=QSlider(Qt.Orientation.Horizontal)
        slider.setRange(lo,hi)
        slider.setFixedWidth(126)
        slider.divisor=divisor
        amount=QLabel()
        amount.setFixedWidth(47)
        amount.setAlignment(Qt.AlignmentFlag.AlignRight|Qt.AlignmentFlag.AlignVCenter)
        def fmt(v):
            amount.setText(str(v) if key=="jail_cps" else f"{v/10:+.1f}" if key=="jail_spacing" else f"{v}%")
        slider.valueChanged.connect(fmt)
        fmt(default)
        self.field(col,key,title,slider,default/divisor)
        self.columns[col].itemAt(self.columns[col].count()-1).layout().addWidget(amount)

    def set_field(self,key,value):
        widget,default=self.fields[key]
        try:
            if isinstance(widget,QSlider):
                widget.setValue(round(float(value)*widget.divisor))
            else:
                index=widget.findData(value if isinstance(default,str) else int(value))
                widget.setCurrentIndex(index if index>=0 else widget.findData(default))
        except (ValueError,TypeError,OverflowError):
            self.set_field(key,default)

    def reload(self):
        data=self.ini.read()
        for key,(field,default) in self.fields.items():
            self.set_field(key,data.get(key,default))
        for key,(b,default) in self.keys.items():
            b.set_idle_text(data.get(key,default))
        self.scan()
        self.message(self.status, "F10   /   Настройки во время игры")

    def preset(self,hd):
        for key,value in dict(render_scale=2 if hd else 1,jail_aspect=2 if hd else 1,
                frame_rate=60 if hd else 30,post_aa=int(hd),anisotropy=16 if hd else 1,
                sharpen=.35 if hd else 0).items():
            self.set_field(key,value)
        self.message(self.status, "Профиль выбран.")

    def handheld(self):
        # Fullscreen uses the actual drawable (1280x800 on a Deck).
        for key,value in dict(jail_aspect=3,fullscreen=1,render_scale=2,frame_rate=60,
                              anisotropy=4,jail_msaa=1,post_aa=1,sharpen=.35).items():
            self.set_field(key,value)
        self.message(self.status, "Профиль выбран.")

    def reset_keys(self):
        for b,default in self.keys.values():
            b.set_idle_text(default)

    def folder(self):
        try:
            TEXTURES.mkdir(exist_ok=True,parents=True)
            if not QDesktopServices.openUrl(QUrl.fromLocalFile(str(TEXTURES))):
                self.message(self.status, str(TEXTURES))
        except OSError as exc:
            QMessageBox.warning(self,self.text_for("Папка текстур"),str(exc))

    def language_pack(self):
        code = tuple(GAME_LANGUAGES)[self.game_language.currentData()]
        if code == "jp":
            return code, None
        digest = language_packs.PACKS[code][2]
        return code, self.ini.path.parent.absolute() / "languages" / f"{code}-{digest[:12]}"

    def scan_language(self):
        code, target = self.language_pack()
        if DESKTOP:
            self.vita_export.setVisible(target is not None and bool(os.environ.get("JAIL_VITA_ZIPS")))
            self.vita_export.setEnabled(not self.pack_job)
            return
        missing = target is not None and not language_packs.installed(code, target)
        status = "Нет пакета" if missing else "Локализация установлена" if target else "Японский оригинал"
        self.message(self.language_status, status)
        for action in (self.language_download, self.language_import):
            action.setEnabled(missing and not self.pack_job)
            action.setVisible(not target or missing)
        self.vita_export.setVisible(target is not None and not missing)
        self.vita_export.setEnabled(not self.pack_job and target is not None and not missing)

    def export_vita(self):
        code, target = self.language_pack()
        if not target or self.pack_job or self.install.running or self.process:
            return
        title = self.text_for("Экспорт для PS Vita")
        filename = language_packs.vita_name(code)
        path, _ = QFileDialog.getSaveFileName(self, title, filename, "ZIP (*.zip)")
        if not path:
            return
        if Path(path).suffix.lower() != ".zip":
            QMessageBox.warning(self, title, self.text_for("Выберите имя файла с расширением .zip"))
            return
        self.install_pack(title, VitaExporter(self, code, target, path),
                          lambda: self.message(self.status, "ZIP для PS Vita сохранён"))

    def download_language(self, offline, play=False):
        if self.pack_job or self.install.running or self.process:
            return
        code, target = self.language_pack()
        if not target or language_packs.installed(code, target):
            self.scan_language()
            return
        title = self.text_for("Язык игры") + " · " + GAME_LANGUAGES[code]
        if not (setup.GAME_DIR/"app0").is_dir():
            QMessageBox.warning(self, title, self.text_for("Сначала установите игру."))
            return
        if target.exists() or target.is_symlink():
            warning = self.text_for("Папка локализации неполная. Переместите её и повторите установку.")
            QMessageBox.warning(self, title, f"{warning}\n{target}")
            return
        name, size, _ = language_packs.PACKS[code]
        local = None
        if offline:
            path, _ = QFileDialog.getOpenFileName(self, title + " · " + name, "", "*.zip *.ZIP")
            if not path:
                return
            local = Path(path)
        else:
            question = self.text_for("Скачать локализацию с GitHub ({mb} МБ)?").format(mb=(size+999999)//1000000)
            if QMessageBox.question(self, title, question) != QMessageBox.StandardButton.Yes:
                return

        def finish():
            self.message(self.status, "Локализация установлена")
            if play and self.language_pack() == (code, target) and language_packs.installed(code, target):
                self.launch()
        self.install_pack(title, LanguageInstaller(self, code, target, local), finish)

    def download_hd(self, offline):
        if self.pack_job or self.install.running:
            return
        local = None
        if offline:
            path, _ = QFileDialog.getOpenFileName(self, "Hybrid HD", "", "*.zip")
            if not path:
                return
            local = Path(path)
        elif QMessageBox.question(self,"Hybrid HD",self.text_for("Скачать пакет с GitHub? Нужно 7 ГБ свободного места.")) != QMessageBox.StandardButton.Yes:
            return
        def finish():
            self.set_field("jail_hd", 1)
            self.message(self.status,"Hybrid HD установлен")
        self.install_pack("Hybrid HD 4×", hybrid_hd.Installer(self, TEXTURES, local), finish)

    def install_pack(self, title, job, on_success):
        dialog = QProgressDialog(title, self.text_for("Отмена"), 0, 100, self)
        dialog.setWindowModality(Qt.WindowModality.ApplicationModal)
        dialog.setAutoClose(False)
        dialog.setMinimumWidth(360)
        self.pack_job = job
        dialog.canceled.connect(job.requestInterruption)
        job.progress.connect(dialog.setValue)

        def finish():
            self.pack_job = None
            canceled = dialog.wasCanceled()
            dialog.close()
            dialog.deleteLater()
            job.deleteLater()
            self.scan()
            if not canceled:
                if job.error:
                    QMessageBox.warning(self, title, self.text_for(job.error))
                elif job.success:
                    on_success()
        job.finished.connect(finish)
        dialog.show()
        job.start()

    def scan(self):
        self.scan_language()
        available=installed()
        c=self.fields["jail_hd"][0]
        c.setEnabled(available)
        if not available:
            c.setCurrentIndex(-1)
        elif c.currentIndex()<0:
            self.set_field("jail_hd",self.ini.read().get("jail_hd",1))
        for action in (self.hd_download,self.hd_import):
            action.setEnabled(not available and not self.pack_job)
        self.update_pack_text()

    def update_pack_text(self):
        field=self.fields["jail_hd"][0]
        field.setPlaceholderText(self.text_for("Нет пакета"))
        self.hd_info.setText(self.text_for("Hybrid HD установлен" if field.isEnabled() else "Нет пакета"))

    def save(self):
        data={}
        for key,(field,_) in self.fields.items():
            if key=="jail_hd" and not field.isEnabled():
                continue
            data[key]=field.currentData() if isinstance(field,QComboBox) else f"{field.value()/field.divisor:g}"
            if key=="jail_hd" and data[key] and not installed():
                self.scan()
                self.message(self.status, "Нет пакета")
                return False
        for key,(b,_) in self.keys.items():
            if b._capturing:
                self.message(self.status, "Завершите назначение клавиши или нажмите Esc.")
                return False
            data[key]=b.text()
        names=[b.text().lower() for b,_ in self.keys.values()]
        if len(set(names)) != len(names) or set(names).intersection(("f3","f5","f9","f10")):
            self.message(self.status, "Клавиши должны различаться. F3, F5, F9 и F10 заняты.")
            self.tabs.setCurrentIndex(2)
            return False
        try:
            self.ini.update(data)
        except OSError as exc:
            QMessageBox.warning(self,self.text_for("Не удалось сохранить"),str(exc))
            return False
        self.message(self.status, "Настройки сохранены")
        return True

    def launch(self):
        if self.process or self.pack_job or self.install.running or not self.save():
            return
        if not DESKTOP:
            code, target = self.language_pack()
            if target and not language_packs.installed(code, target):
                self.tabs.setCurrentIndex(1)
                self.scan_language()
                self.download_language(False, play=True)
                return
        try:
            self.history.begin()
        except HISTORY_ERRORS as exc:
            QMessageBox.warning(self,self.text_for("Сохранения"),str(exc))
            return
        env=dict(os.environ,JAIL_SNAPSHOT_DIR=str(self.history.root.resolve()),JAIL_UI_LANG=self.lang,JAIL_MANUAL=str(manual_dir(setup.NATIV)),RECOMP_SETTINGS=str(self.ini.path),
                 ATIV_DUMP=str(setup.DUMP),ATIV_PACKS=str(setup.NATIV/"packs"))
        env["RECOMP_SETTINGS_SHARED"]=str(setup.shared_settings_path())
        env[setup.TOOLCHAIN_ENV]=str(setup.TOOLCHAIN)
        for k in ("RECOMP_HEADLESS","RECOMP_INPUT","RECOMP_TEXTURE_PACK",
                  "RECOMP_FRAME_RATE","RECOMP_RENDER_SCALE","RECOMP_NO_MENU","RECOMP_STOCK_MENU"):
            env.pop(k,None)
        if installed() and self.fields["jail_hd"][0].currentData():
            env["RECOMP_TEXTURE_PACK"]=str(TEXTURES / "JAIL-Hybrid-HD")
        command=[sys.executable,"-B",str(setup.PIPELINE),"run",setup.TITLE]
        if DESKTOP:
            env["JAIL_PROFILE"] = str(self.ini.path.parent.resolve())
            command = [sys.executable, "-B", DESKTOP, "--languages"]
        else:
            env["JAIL_GAME_LANGUAGES"] = "1"
            env.pop("JAIL_LOCALIZATION", None)
            if target:
                env["JAIL_LOCALIZATION"] = str(target)
        try:
            with self.log.open("wb") as stream:
                self.process=subprocess.Popen(command,cwd=setup.NATIV,env=env,
                    stdout=stream,stderr=subprocess.STDOUT)
        except OSError as exc:
            self.history.lock.unlock()
            QMessageBox.warning(self,self.text_for("Запуск игры"),str(exc))
            return
        self.hide()
        self.timer.start(350)

    def poll(self):
        code=self.process.poll()
        try:
            self.history.poll(self,code is not None)
        except HISTORY_ERRORS as exc:
            with self.log.open("a",encoding="utf-8") as log:
                log.write("Save history: "+repr(exc)+"\n")
            self.history.pending=None
        if code is None:
            return
        self.timer.stop()
        self.history.lock.unlock()
        history_open = self.history.dialog and self.history.dialog.isVisible()
        if history_open:
            self.history.dialog.close()
        self.process=None
        self.reload()
        self.show()
        if history_open or self.history.queued:
            QTimer.singleShot(0,lambda:self.history.show(self))
        if code:
            self.message(self.status, "Ошибка запуска ({code}). Подробности в game-launch.log", code=code)
            QMessageBox.warning(self,self.text_for("Игра завершилась с ошибкой"),str(self.log))

def main():
    app=QApplication(sys.argv)
    app.setWindowIcon(launcher_icon())
    app.setStyle("Fusion")
    app.setQuitOnLastWindowClosed(False)
    panel=Panel()
    if sys.platform.startswith("linux") and "--no-pad" not in sys.argv:
        import pad_navigation
        library=setup.TOOLCHAIN/"SDL3/lib/libSDL3.so.0"
        pad_navigation.install(panel, library if library.exists() else "libSDL3.so.0")
    panel.setAttribute(Qt.WidgetAttribute.WA_DeleteOnClose)
    panel.destroyed.connect(app.quit)
    panel.show()
    return app.exec()

if __name__=="__main__":
    sys.exit(main())
