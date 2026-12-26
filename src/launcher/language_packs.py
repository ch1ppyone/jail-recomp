"""Rebuild a JAIL language overlay from a pinned delta and the player's JP files."""
from hashlib import sha256
from io import BytesIO
import json
import mmap
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZipFile, ZipInfo

TAG = "languages-v2"
PACKS = {
    'ru': ('JAIL-PCSG00615-RU-desktop-v2.zip', 7940828, '9b344802dfc8de2bd1633f36995271b6564dedafd01a3f39123d6d0c8814a567'),
    'en': ('JAIL-PCSG00615-EN-desktop-v2.zip', 6247341, '821d675709ad62ccbce69dc629397ec0bcdff06042e697c06077d2a8a7831099'),
    'pt-br': ('JAIL-PCSG00615-PT-BR-desktop-v2.zip', 6609207, '6d7a708c1ad62a73d25bba18150dafa848bd178a4cc0b767c445556ca2d3f6d4'),
    'es': ('JAIL-PCSG00615-ES-desktop-v2.zip', 6640070, '4b158724ac6e67bb449ff1a0f0955d83ed453acab5c7aecb72a1a0e80e1f3e90'),
    'fr': ('JAIL-PCSG00615-FR-desktop-v2.zip', 6598217, 'c05e5ecc7e13a205f7d31aefe02a6780faba4bd38bb8eb37fa1828b0c9c0d424'),
    'de': ('JAIL-PCSG00615-DE-desktop-v2.zip', 6604415, '973854a80da00151ccdf27856a467e47318e97bf5c1a80a8df324291fe5302bb'),
    'it': ('JAIL-PCSG00615-IT-desktop-v2.zip', 6583855, '1ef67bb58e2a363af697a7c76bbb58670ad304c3bd175f9080c1b9ee2c4f80bd'),
    'zh-cn': ('JAIL-PCSG00615-ZH-CN-desktop-v2.zip', 7685110, '454b3f7473e849966c4479fa21c1caf07a3452762067061513196f41b3bd2eab'),
    'ko': ('JAIL-PCSG00615-KO-desktop-v2.zip', 6964420, '78f84b02fe90e8f165d0b909e2991d2cd844c9aa08f9cb7df3cd97f29d5f2351'),
}
VITA_SHA256 = {
    'ru': '48cb8a93f064c31059a187670f98c7726d22f6254ddbde0cca2f60ad38b6f3b0',
    'en': '5c1bc7d60b3572386a53b38f144a53f0252be31cffc23b3aac8ae2e9711c7af2',
    'pt-br': '9bd9b9b51661ca3687e80b1878e66c5162eb28ba29736e07b3bf17dcc50843c8',
    'es': '9f9d734022184aca93a74c9a0a792d81c2dbb3294a7690af02600e6b7b89952e',
    'fr': '629d3bc580970ea3afd60c282a94ff040b49614b31e91c5f2caa20a4d4f19502',
    'de': '380f42d2025800dfec7c718bfc71da429fa8c105ff09a06aa654b4de41b69258',
    'it': '9d63dabbe456e8182a283e9ed5de91028af3e87b554b74b14d919c4eaaa64401',
    'zh-cn': '0a227b2b33a3e6aff78df912d35b38bb21bdb34c1509e7368694b0efa15bd3ea',
    'ko': '9bdd19597c51ffb01687dad6b73fea74640fc8876deef7014f2a38fdc68faa18',
}

RU_ORIGINALS = tuple(f"env/env_{key}.dat" for key in ("aae_movie", "flowchart", "particle", "string_format"))

USR = Path("PSP2_GAME/USRDIR")
FILES = ("Font.gf", "first.dat", "resource.dat") + tuple(
    f"env/env_{name}.dat" for name in (
        "aae_scene", "backlog", "extra", "global", "key_help", "map", "option",
        "save_manager", "saveload", "scene_status", "scene_title", "script",
        "skill_sheet", "sub_story", "system_menu", "test_scene",
    )
)


def installed(code, target):
    """Cheap launcher check. Full hashes are verified before the directory is published."""
    root = target / USR
    try:
        return (code in PACKS
                and all(d.is_dir() and not d.is_symlink() for d in (target, root.parent, root, root / "env"))
                and all(p.is_file() and not p.is_symlink() and p.stat().st_size > 0
                        for p in (root / name for name in FILES)))
    except OSError:
        return False


def install(code, archive, source, target):
    """Apply one verified pack to an unmodified PCSG00615 app0, without writing there."""
    if target.exists() or target.is_symlink():
        raise FileExistsError(target)
    _, size, digest = PACKS[code]
    with archive.open("rb") as stream:
        data = stream.read(size + 1)
    if len(data) != size or sha256(data).hexdigest() != digest:
        raise ValueError(f"{code}: language pack SHA-256 mismatch")
    with ZipFile(BytesIO(data)) as package:
        manifest = json.loads(package.read("manifest.json"))
        patch = memoryview(package.read("changes.bin"))
    files = manifest["files"]
    if manifest["code"] != code or manifest["tag"] != TAG or set(files) != set(FILES):
        raise ValueError("Unexpected language pack contents")
    target.parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=target.parent) as tmp:
        stage = Path(tmp) / "overlay"
        (stage / USR / "env").mkdir(parents=True)
        cursor = 0
        for name in FILES:
            item = files[name]
            with (source / USR / name).open("rb") as src, mmap.mmap(src.fileno(), 0, access=mmap.ACCESS_READ) as base:
                if sha256(base).hexdigest() != item["base"]:
                    raise ValueError(f"Original PCSG00615 Japanese file required: {name}")
                result = sha256()
                with (stage / USR / name).open("xb") as out:
                    for offset, length in item["ops"]:
                        if offset == -1:
                            chunk = patch[cursor:cursor + length]
                            cursor += length
                        else:
                            chunk = base[offset:offset + length]
                        if offset < -1 or length < 1 or len(chunk) != length:
                            raise ValueError(f"Invalid delta range: {name}")
                        out.write(chunk)
                        result.update(chunk)
                if result.hexdigest() != item["sha256"]:
                    raise ValueError(f"Patched file SHA-256 mismatch: {name}")
        if cursor != len(patch):
            raise ValueError("Unexpected trailing delta data")
        (stage / "README.txt").write_bytes(manifest["readme"].encode())
        stage.rename(target)


def vita_name(code):
    revision = "R8" if code == "ru" else "R2"
    return f"JAIL-PCSG00615-rePatch-{code.upper()}-{revision}.zip"


def vita_zip(code, overlay, original):
    """Export a verified, byte-identical rePatch ZIP from the installed desktop files."""
    if not installed(code, overlay):
        raise ValueError("Incomplete localization")
    data = BytesIO()
    checks = []

    def add(name, payload):
        entry = ZipInfo(name)
        entry.create_system = 3  # Match the reference ZIP on Windows too.
        archive.writestr(entry, payload)
        checks.append(f"{sha256(payload).hexdigest()}  {name}\n")

    with ZipFile(data, "w") as archive:
        extra = RU_ORIGINALS if code == "ru" else ()
        for name in sorted(FILES + extra):
            path = (original if name in extra else overlay) / USR / name
            if path.is_symlink() or path.stat().st_size > 200_000_000:
                raise ValueError(name)
            add(f"rePatch/PCSG00615/{USR.as_posix()}/{name}", path.read_bytes())
        readme = overlay / "README.txt"
        if readme.is_symlink() or readme.stat().st_size > 16384:
            raise ValueError("README.txt")
        add("README.txt", readme.read_bytes())
        add("SHA256SUMS.txt", "".join(checks).encode())
    if sha256(data.getbuffer()).hexdigest() != VITA_SHA256[code]:
        raise ValueError("rePatch ZIP SHA-256 mismatch")
    return data.getvalue()
