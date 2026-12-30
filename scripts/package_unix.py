#!/usr/bin/env python3
"""Packs the release build for players on macOS and Linux.

macOS: mm6r.app (signed ad hoc) and README.txt in a .zip:
  Contents/MacOS/mm6r                      the program
  Contents/Resources/share/mm6r/...        mm6r's own rules, ui, lang
Linux: mm6r-<version>-linux-<arch>.tar.gz, a prefix that runs from any folder:
  bin/mm6r, share/mm6r/..., share/applications/mm6r.desktop, share/icons/...

Installed so, mm6r writes into the user's own folder of the system and asks
for the folder of the game on the first start (src/app/places.h). Nothing of
the original goes in. Windows: scripts/package.py.

Usage: python scripts/package_unix.py [--build build/release] [--out dist]
"""

from __future__ import annotations

import argparse
import platform
import plistlib
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
from pathlib import Path

sys.dont_write_bytecode = True  # no scripts/__pycache__ in the tree
from check_package import check_entry  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
OWN_FOLDERS = ("rules", "ui", "lang")
ICON = ROOT / "ui" / "images" / "tent.png"


def version() -> str:
    text = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    found = re.search(r"project\(mm6r VERSION ([0-9.]+)", text)
    if not found:
        raise SystemExit("CMakeLists.txt: no version of the project")
    return found.group(1)


def run(*command: str | Path) -> str:
    return subprocess.run([str(c) for c in command], check=True, capture_output=True, text=True).stdout


def fresh(folder: Path) -> Path:
    if folder.exists():
        shutil.rmtree(folder)
    folder.mkdir(parents=True)
    return folder


def copy_own(share: Path) -> None:
    ignore = shutil.ignore_patterns("user", ".DS_Store")  # rules/user: local tweaks
    for folder in OWN_FOLDERS:
        shutil.copytree(ROOT / folder, share / folder, ignore=ignore)
    shutil.copy2(ROOT / "LICENSE", share / "LICENSE")


def check(stage: Path) -> None:
    """No original data in it; paths of the build machine are only told."""
    problems = []
    for file in sorted(p for p in stage.rglob("*") if p.is_file()):
        problems += check_entry(file.relative_to(stage).as_posix(), file.read_bytes())
    paths = [p for p in problems if "home directory" in p]
    if len(paths) != len(problems):
        raise SystemExit("\n".join(p for p in problems if p not in paths))
    if paths:
        print(f"note: {len(paths)} paths of this machine are in the program; "
              "do not publish this package", file=sys.stderr)


def minimum_macos(exe: Path) -> str:
    found = re.search(r"minos ([0-9.]+)", run("otool", "-l", exe))
    return found.group(1) if found else "13.3"


def make_icns(target: Path, work: Path) -> None:
    iconset = fresh(work / "mm6r.iconset")
    for size in (16, 32, 128, 256, 512):
        run("sips", "-z", size, size, ICON, "--out", iconset / f"icon_{size}x{size}.png")
        run("sips", "-z", size * 2, size * 2, ICON, "--out", iconset / f"icon_{size}x{size}@2x.png")
    run("iconutil", "-c", "icns", iconset, "-o", target)
    shutil.rmtree(iconset)


def package_macos(exe: Path, out: Path) -> Path:
    stage = fresh(out / "macos")
    contents = stage / "mm6r.app" / "Contents"
    resources = contents / "Resources"
    (contents / "MacOS").mkdir(parents=True)
    resources.mkdir()
    shutil.copy2(exe, contents / "MacOS" / "mm6r")
    run("strip", "-x", contents / "MacOS" / "mm6r")
    # CMake's run paths into Conan's folder: everything there is linked in.
    for path in re.findall(r"cmd LC_RPATH\n.*\n\s+path (.+) \(offset", run("otool", "-l", exe)):
        run("install_name_tool", "-delete_rpath", path, contents / "MacOS" / "mm6r")
    copy_own(resources / "share" / "mm6r")
    make_icns(resources / "mm6r.icns", out)
    with (contents / "Info.plist").open("wb") as plist:
        plistlib.dump({
            "CFBundleName": "mm6r",
            "CFBundleDisplayName": "mm6r",
            "CFBundleIdentifier": "io.github.vvv104.mm6r",
            "CFBundleExecutable": "mm6r",
            "CFBundleIconFile": "mm6r",
            "CFBundlePackageType": "APPL",
            "CFBundleInfoDictionaryVersion": "6.0",
            "CFBundleShortVersionString": version(),
            "CFBundleVersion": version(),
            "LSMinimumSystemVersion": minimum_macos(exe),
            "LSApplicationCategoryType": "public.app-category.role-playing-games",
            "NSHighResolutionCapable": True,
            "NSSupportsAutomaticGraphicsSwitching": False,
        }, plist)
    shutil.copy2(ROOT / "packaging" / "mm6r-readme-macos.txt", stage / "README.txt")
    check(stage)
    app = stage / "mm6r.app"
    run("codesign", "--force", "--sign", "-", app)
    run("codesign", "--verify", "--deep", "--strict", app)
    target = out / f"mm6r-{version()}-macos-{platform.machine()}.zip"
    target.unlink(missing_ok=True)
    # Without extended attributes: unzip makes files of them, which break the
    # signature. The zip is unpacked with it and checked.
    run("ditto", "-c", "-k", "--norsrc", "--noextattr", stage, target)
    with tempfile.TemporaryDirectory() as unpacked:
        run("unzip", "-q", target, "-d", unpacked)
        run("codesign", "--verify", "--deep", "--strict", Path(unpacked) / "mm6r.app")
    return target


# What the program may be linked to: the C and C++ libraries. SDL, bgfx and
# miniaudio load what else there is (X11, Wayland, Vulkan, OpenGL, sound).
SYSTEM_LIBRARIES = re.compile(
    r"ld-linux|lib(c|m|dl|rt|pthread|stdc\+\+|gcc_s)\.so")


def check_libraries(exe: Path) -> None:
    """Only the system's libraries, and no path of the build machine to them."""
    dynamic = run("readelf", "-d", exe)
    needed = re.findall(r"\(NEEDED\).*\[(.+)\]", dynamic)
    foreign = [name for name in needed if not SYSTEM_LIBRARIES.match(name)]
    if foreign or re.search(r"\((RPATH|RUNPATH)\)", dynamic):
        raise SystemExit(f"{exe}: not a program for other machines: {foreign or 'it has a run path'}")
    print("needs: " + " ".join(needed))


def package_linux(exe: Path, out: Path) -> Path:
    name = f"mm6r-{version()}-linux-{platform.machine()}"
    prefix = fresh(out / name)
    (prefix / "bin").mkdir()
    shutil.copy2(exe, prefix / "bin" / "mm6r")
    run("strip", prefix / "bin" / "mm6r")
    run("patchelf", "--remove-rpath", prefix / "bin" / "mm6r")
    check_libraries(prefix / "bin" / "mm6r")
    copy_own(prefix / "share" / "mm6r")
    icons = prefix / "share" / "icons" / "hicolor" / "256x256" / "apps"
    icons.mkdir(parents=True)
    shutil.copy2(ICON, icons / "mm6r.png")
    applications = prefix / "share" / "applications"
    applications.mkdir()
    shutil.copy2(ROOT / "packaging" / "mm6r.desktop", applications / "mm6r.desktop")
    shutil.copy2(ROOT / "packaging" / "mm6r-readme-unix.txt", prefix / "README.txt")
    check(prefix)
    target = out / f"{name}.tar.gz"
    with tarfile.open(target, "w:gz") as archive:
        archive.add(prefix, arcname=name)
    return target


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--build", type=Path, default=ROOT / "build" / "release")
    parser.add_argument("--out", type=Path, default=ROOT / "dist")
    args = parser.parse_args()
    exe = args.build / "apps" / "mm6r" / "mm6r"
    if not exe.is_file():
        raise SystemExit(f"{exe}: not built (cmake --build --preset release)")
    args.out.mkdir(parents=True, exist_ok=True)
    pack = {"Darwin": package_macos, "Linux": package_linux}.get(platform.system())
    if pack is None:
        raise SystemExit("macOS and Linux only; on Windows scripts/package.py")
    print(pack(exe.resolve(), args.out.resolve()))
    return 0


if __name__ == "__main__":
    sys.exit(main())
