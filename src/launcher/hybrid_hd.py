"""Install the pinned desktop texture pack into a writable user library."""
import hashlib
import re
import shutil
import ssl
import tempfile
import urllib.request
import zipfile
from pathlib import Path

from PyQt6.QtCore import QThread, pyqtSignal
from PyQt6.QtGui import QImage

NAME = "JAIL-Hybrid-HD"
ARCHIVE = NAME + "-4x-v1.zip"
URL = "https://github.com/ch1ppyone/jail-recomp/releases/download/hd-4x-v1/" + ARCHIVE
SIZE = 653827266
SHA256 = "b66c4969e7e94264cb9a99875d9c3b755ace4643c22b459fd83b732c194e9d82"
COUNT = 2396


def download(url=None):
    ctx = ssl.create_default_context()
    if not ctx.get_ca_certs():
        from pip._vendor import certifi
        ctx.load_verify_locations(certifi.where())
    response = urllib.request.urlopen(url or URL, timeout=30, context=ctx)
    if not response.geturl().startswith("https://"):
        response.close()
        raise ValueError("HTTPS required")
    return response


def install(root, local, progress, cancelled):
    root.mkdir(exist_ok=True, parents=True)
    target = root / NAME
    if target.exists():
        raise FileExistsError(str(target))
    if shutil.disk_usage(root).free < 6_000_000_000 + SIZE:
        raise OSError("Hybrid HD requires 7 GB of free space.")
    with tempfile.TemporaryDirectory(dir=root) as tmp:
        path = Path(tmp) / ARCHIVE
        digest = hashlib.sha256()
        with (local.open("rb") if local else download()) as src, path.open("wb") as dst:
            while chunk := src.read(1024 * 1024):
                if cancelled():
                    return False
                if dst.tell() + len(chunk) > SIZE:
                    raise ValueError("Unexpected archive size")
                digest.update(chunk)
                dst.write(chunk)
                progress(dst.tell() * 50 // SIZE)
        if path.stat().st_size != SIZE or digest.hexdigest() != SHA256:
            raise ValueError("Hybrid HD v1 SHA-256 mismatch")
        stage = Path(tmp) / NAME
        stage.mkdir()
        seen = set()
        with zipfile.ZipFile(path) as archive:
            members = archive.infolist()
            if len(members) != COUNT + 1:
                raise ValueError("Incomplete Hybrid HD archive")
            for i, member in enumerate(members):
                if cancelled():
                    return False
                if member.filename == "manifest.csv":
                    (stage / "manifest.csv").write_bytes(archive.read(member))
                    continue
                match = re.fullmatch(r"(background|scene|character|effect|interface)/([A-F0-9]{16})\.webp", member.filename)
                if not match or match[2] in seen:
                    raise ValueError("Unexpected texture")
                seen.add(match[2])
                dest = stage / match[1] / (match[2] + ".png")
                dest.parent.mkdir(exist_ok=True)
                # Qt probes a fixed header even for tiny lossless WebP tiles.
                data = archive.read(member)
                image = QImage.fromData(data.ljust(64, b"\x00"), b"webp")
                if image.isNull() or not image.save(str(dest), "PNG", 85):
                    raise OSError(f"Cannot install {member.filename}")
                progress(50 + i * 50 // len(members))
        if len(seen) != COUNT or not (stage / "manifest.csv").is_file():
            raise ValueError("Missing textures or manifest")
        if cancelled():
            return False
        stage.rename(target)
        return True


class Installer(QThread):
    progress = pyqtSignal(int)

    def __init__(self, parent, root, local):
        super().__init__(parent)
        self.root, self.local = root, local
        self.success = False
        self.error = None

    def run(self):
        try:
            self.success = install(self.root, self.local, self.progress.emit, self.isInterruptionRequested)
        except Exception as exc:
            self.error = str(exc)
