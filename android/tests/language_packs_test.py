"""Offline JVM test. Supply the original app0, desktop language ZIP directory, and optional rePatch directory."""
import argparse
from hashlib import sha256
import os
from pathlib import Path
import runpy
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[1]
JDK = Path(os.environ["JAVA_HOME"]) / "bin" if "JAVA_HOME" in os.environ else None
SDK = Path(os.getenv("ANDROID_HOME") or os.getenv("ANDROID_SDK_ROOT") or Path.home() / "Library/Android/sdk")
packs = runpy.run_path(str(ROOT.parent / "src/launcher/language_packs.py"))
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("app0", type=Path)
parser.add_argument("zips", type=Path)
parser.add_argument("--repatch", type=Path)
args = parser.parse_args()
subprocess.run([sys.executable, "-B", ROOT / "scripts/gen_language_pins.py", "--check"], check=True)

# Use the Android SDK's actual streaming parser. Only SAF and app-private storage need host substitutes.
sdk = max((SDK / "sources").glob("android-*/android/util/JsonReader.java")).parents[2]
sources = [sdk / "android/util" / f"{s}.java" for s in ("JsonReader", "JsonToken", "JsonScope", "MalformedJsonException")]
sources.append(sdk / "com/android/internal/util/StringPool.java")
ravenwood = sdk / "android/ravenwood/annotation/RavenwoodKeepWholeClass.java"
if ravenwood.exists():
    sources.append(ravenwood)

with TemporaryDirectory() as tmp:
    root = Path(tmp)
    (root / "Context.java").write_text("""
        package android.content;
        import java.io.*;
        public class Context {
            private final File root;
            public Context(File root) { this.root = root; }
            public File getFilesDir() { return root; }
            public Context getContentResolver() { return this; }
            public InputStream openInputStream(android.net.Uri uri) throws IOException {
                return new FileInputStream(uri.file);
            }
        }
    """)
    (root / "Uri.java").write_text("""
        package android.net;
        public class Uri {
            public java.io.File file;
            public static Uri fromFile(java.io.File f) { Uri uri = new Uri(); uri.file = f; return uri; }
        }
    """)
    subprocess.run([JDK / "javac" if JDK else "javac", "-d", root, *sources, root / "Context.java", root / "Uri.java",
                    ROOT / "app/src/main/java/dev/ch1ppy/jail/LanguagePacks.java", ROOT / "tests/LanguagePackCheck.java"], check=True)
    data = root / "files"
    jp = data / "fs/app0" / packs["USR"]
    (jp / "env").mkdir(parents=True)
    for name in packs["FILES"]:
        shutil.copyfile(args.app0 / packs["USR"] / name, jp / name)

    def invoke(code, archive, *error):
        cmd = [JDK / "java" if JDK else "java", "-ea", "-Xmx64m", "-cp", root,
               "dev.ch1ppy.jail.LanguagePackCheck", data, code, archive, *error]
        return Path(subprocess.check_output(cmd, text=True).strip())

    en = args.zips / packs["PACKS"]["en"][0]
    bad = root / "bad.zip"
    payload = bytearray(en.read_bytes())
    payload[-1] ^= 1
    bad.write_bytes(payload)
    assert not invoke("en", bad, "ZIP verification failed").exists()
    damaged = jp / "env/env_key_help.dat"
    original = damaged.read_bytes()
    damaged.write_bytes(b"wrong base")
    assert not invoke("en", en, "Original Japanese file required").exists()
    damaged.write_bytes(original)
    print("Bad ZIP and bad source rejected without publishing an overlay", flush=True)

    for code, (filename, size, digest) in packs["PACKS"].items():
        archive = args.zips / filename
        target = invoke(code, archive)
        assert packs["installed"](code, target)
        assert {f.relative_to(target / packs["USR"]).as_posix() for f in (target / packs["USR"]).rglob("*")
                if f.is_file()} == set(packs["FILES"])
        if args.repatch:
            vita = args.repatch / packs["vita_name"](code)
            assert sha256(vita.read_bytes()).hexdigest() == packs["VITA_SHA256"][code]
            with ZipFile(vita) as z:
                for name in packs["FILES"]:
                    assert (target / packs["USR"] / name).read_bytes() == z.read(f"rePatch/PCSG00615/PSP2_GAME/USRDIR/{name}"), name
                assert (target / "README.txt").read_bytes() == z.read("README.txt")
        if code == "en":
            assert invoke(code, archive, "already installed") == target
            (target / packs["USR"] / "Font.gf").unlink()
            assert invoke(code, archive) == target and packs["installed"](code, target)
        print(code, "19 installed files verified", flush=True)
        shutil.rmtree(target)
    for name in packs["FILES"]:
        assert (jp / name).read_bytes() == (args.app0 / packs["USR"] / name).read_bytes()
    print("Original files unchanged", flush=True)
