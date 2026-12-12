# SPDX-License-Identifier: GPL-3.0-only
# build the iDrive page and the native QNX reader and painter
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
OUT = ROOT / "build/boost-sport"
sys.path.insert(0, str(ROOT / "tools/build"))
import qnx_toolchain as qnx
from idrive_page import build_library, write_symbols, LANGUAGES

PROGRAMS = ("nbt_sport", "sport_panel")


def page(args, stage):
    sources = [HERE / "page" / f for f in ("entry.cpp", "page.cpp", "display.cpp", "subscriptions.cpp", "tick.cpp")]
    library = stage / "libBoostSport.so"
    nm, providers = build_library(args, library, sources)
    write_symbols(library, nm, providers, stage / "symbols.txt")
    for ext in (".xml", ".manifest"):
        shutil.copyfile(HERE / "page" / ("BoostSport" + ext), stage / ("BoostSport" + ext))
    shutil.copyfile(HERE / "scales.cfg", stage / "scales.cfg")
    with ZipFile(stage / "BoostSport_ALL_Texts.zip", "w", ZIP_DEFLATED) as texts:
        for language in LANGUAGES:
            texts.writestr(language + ".txt", f"100000={language}\n1=Boost Sport\n2=Boost\n")


def painter(args, stage):
    subprocess.run([qnx.tool("ntox86-gcc"), "-O2", "-Wall", "-Wextra", "-Werror", "-fno-exceptions",
                    "-fno-rtti", "-I", ROOT, "-Wl,-s", "-Wl,-rpath-link," + str(args.zlib.parent),
                    "-Wl,--allow-shlib-undefined", HERE / "painter/painter.cpp", OUT / "panel/panel.o",
                    args.zlib, "-o", stage / "sport_panel"], check=True)
    shutil.copyfile(OUT / "reader/nbt_sport", stage / "nbt_sport")


def package(stage, folder):
    payload = folder / "payload"
    payload.mkdir(exist_ok=True)
    with ZipFile(folder / "BoostSport.zip", "w") as archive:
        for path in sorted(stage.iterdir()):
            if path.name != "symbols.txt":
                info = ZipInfo("BoostSport/" + path.name)
                info.create_system = 3
                info.external_attr = (0o100755 if path.name in PROGRAMS else 0o100644) << 16
                archive.writestr(info, path.read_bytes(), compress_type=ZIP_DEFLATED)
            path.replace(payload / path.name)


def main():
    parser = argparse.ArgumentParser()
    source = parser.add_mutually_exclusive_group()
    source.add_argument("--hu", type=Path, help="root of the extracted NBT filesystem")
    source.add_argument("--fw", type=Path, default=ROOT / "local/hmi-libs", help="two Classic framework libraries")
    args = parser.parse_args()
    args.sdp = qnx.sdp_root()
    args.fw = (args.hu / "opt/hmi/lib" if args.hu else args.fw).resolve()
    libs = args.hu / "lib" if args.hu else args.sdp / "target/qnx6/x86/usr/lib"
    args.zlib = (libs / "libz.so.2").resolve(strict=True)
    qnx.use_toolchain()
    folder = OUT / "page"
    folder.mkdir(exist_ok=True, parents=True)
    os.environ["TMP"] = os.environ["TEMP"] = str(folder)
    for item in ("reader", "panel"):
        subprocess.run([sys.executable, "-B", HERE / item / "build.py"], cwd=ROOT, check=True)
    with tempfile.TemporaryDirectory(dir=folder) as temp:
        stage = Path(temp)
        page(args, stage)
        painter(args, stage)
        package(stage, folder)
    print(folder / "BoostSport.zip")


if __name__ == "__main__":
    main()
