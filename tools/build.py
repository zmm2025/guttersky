"""Build a standalone game for Windows or Linux using Python and Zig 0.14.1."""
import argparse
import hashlib
import io
import os
from pathlib import Path
import shutil
import stat
import struct
import subprocess
import sys
import tarfile
import tempfile
import urllib.request
import zipfile

ROOT = Path(__file__).resolve().parent.parent
WORK = ROOT / ".work"
SDK = WORK / "sdk"
RAY = "raylib-6.2_"
WIN = RAY + "win64_mingw-w64"
LIN = RAY + "linux_amd64"
URL = "https://github.com/raysan5/raylib/releases/download/6.2/"
FILES = {
    WIN: (URL + WIN + ".zip", "48ba378d100fe7e13fc2c35d708764b855b815596f3b0a31746e37259283961f"),
    LIN: (URL + LIN + ".tar.gz", "586bbc32f3596d439382b1c5dbc6c1c573eb7e1d00fe92be7d4deb116883720d"),
    "xlib": ("https://deb.debian.org/debian/pool/main/libx/libx11/libx11-6_1.8.4-2+deb12u2_amd64.deb",
             "d88c973e79fd9b65838d77624142952757e47a6eb1a58602acf0911cf35989f4"),
}


def fetch(name):
    url, digest = FILES[name]
    target = SDK / url.split("/")[-1]
    if not target.is_file():
        with urllib.request.urlopen(url, timeout=60) as response:
            data = response.read()
        if hashlib.sha256(data).hexdigest() != digest:
            raise ValueError("Unexpected download for " + name)
        target.write_bytes(data)
    if hashlib.sha256(target.read_bytes()).hexdigest() != digest:
        raise ValueError(f"Invalid archive {target}")
    return target


def prepare(windows):
    name = WIN if windows else LIN
    dest = SDK / name
    if not (dest / "lib/libraylib.a").is_file():
        archive = fetch(name)
        if windows:
            with zipfile.ZipFile(archive) as archive_zip:
                archive_zip.extractall(SDK)
        else:
            with tarfile.open(archive) as archive_tar:
                for f in archive_tar:
                    if f.isfile() and f.name.endswith((".a", ".h")):
                        archive_tar.extract(f, SDK, filter="data")
    lib = [dest / "lib/libraylib.a"]
    if windows:
        lib += ["-lwinmm", "-lgdi32", "-lopengl32", "-lshell32", "-luser32"]
    else:
        # This is only the link-time input. The distro's own X11 library runs the game.
        xlib = SDK / "libX11.so.6"
        if not xlib.exists():
            raw = fetch("xlib").read_bytes()
            pos = 8
            while pos + 60 <= len(raw):
                header = raw[pos:pos+60]
                size = int(header[48:58])
                pos += 60
                if header.startswith(b"data.tar"):
                    with tarfile.open(fileobj=io.BytesIO(raw[pos:pos+size])) as deb:
                        xlib.write_bytes(deb.extractfile("./usr/lib/x86_64-linux-gnu/libX11.so.6.4.0").read())
                    break
                pos += size + (size & 1)
        lib += [xlib, "-ldl", "-lpthread", "-lm"]
    return dest / "include", lib


def pack(path):
    paths = sorted(f for f in (ROOT / "assets").rglob("*") if f.is_file() and
                   f.suffix in (".ogg", ".ttf", ".png", ".license", ".vert", ".frag", ".bin"))
    with path.open("ab") as dest:
        index = dest.tell()
        for f in paths:
            tag = f.relative_to(ROOT / "assets").as_posix().encode()
            assert len(tag) < 64
            dest.write(struct.pack("<64sI", tag, f.stat().st_size))
            dest.write(f.read_bytes())
        dest.write(struct.pack("<QI8s", index, len(paths), b"GUTTER01"))


def build(args, system):
    windows = system == "win"
    target = "x86_64-windows-gnu" if windows else "x86_64-linux-gnu.2.35"
    inc, libs = prepare(windows)
    zig = os.environ.get("ZIG") or shutil.which("zig")
    if not zig:
        embedded = SDK / "ziglang" / ("zig.exe" if sys.platform == "win32" else "zig")
        if embedded.is_file():
            zig = str(embedded)
        else:
            import ziglang
            zig = str(Path(ziglang.__file__).parent / embedded.name)
    name = args.name or "Guttersky"
    out = ROOT / "play" / (name + (".exe" if windows else ".x86_64"))
    out.parent.mkdir(exist_ok=True)
    bin_dir = WORK / system
    bin_dir.mkdir(parents=True, exist_ok=True)
    flags = ["-target", target, "-std=c++20", "-DNDEBUG", "-fno-exceptions",
             "-fno-rtti", "-Wall", "-Wextra", "-Wno-missing-field-initializers",
             "-I", inc, "-I", ROOT / "src", "-O1" if args.fast else "-O2", "-g0"]
    ext = ".exe" if windows else ""
    binary = bin_dir / ("program" + ext)
    source = ROOT / "src/main.cpp"
    command = [zig, "c++", *flags, source, *libs, "-o", binary, "-s"]
    if windows and not args.console:
        command += ["-Wl,--subsystem,windows"]
    print("Compiling", system, flush=True)
    subprocess.run(command, check=True)
    with tempfile.TemporaryDirectory(dir=WORK) as tmp_dir:
        temp = Path(tmp_dir) / out.name
        shutil.copy(binary, temp)
        pack(temp)
        temp.chmod(stat.S_IRWXU | 0o055)
        temp.replace(out)
    size = out.stat().st_size
    print(f"{out.name}   {size / 1048576:.2f} MiB   {hashlib.sha256(out.read_bytes()).hexdigest()[:16]}")
    if args.archive:
        if windows:
            with zipfile.ZipFile(out.with_suffix(".zip"), "w", compression=zipfile.ZIP_DEFLATED) as z:
                z.write(out, out.name)
        else:
            with tarfile.open(out.with_suffix(".tar.gz"), "w:gz", compresslevel=5) as t:
                info = t.gettarinfo(str(out), arcname=out.name)
                info.mode = 0o755
                info.uid, info.gid, info.uname, info.gname = 0, 0, "", ""
                with out.open("rb") as f:
                    t.addfile(info, f)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("target", choices=("win", "linux", "both"), nargs="?",
                        default="win" if sys.platform == "win32" else "linux")
    parser.add_argument("--name")
    parser.add_argument("--fast", action="store_true")
    parser.add_argument("--console", action="store_true")
    parser.add_argument("--archive", action="store_true")
    args = parser.parse_args()
    os.chdir(ROOT)
    SDK.mkdir(parents=True, exist_ok=True)
    os.environ.setdefault("ZIG_GLOBAL_CACHE_DIR", str(WORK / "zig"))
    os.environ.setdefault("ZIG_LOCAL_CACHE_DIR", str(WORK / "cache"))
    for platform in ["win", "linux"] if args.target == "both" else [args.target]:
        build(args, platform)
