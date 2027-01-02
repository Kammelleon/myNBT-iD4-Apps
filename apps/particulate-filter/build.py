# SPDX-License-Identifier: GPL-3.0-only
# build the Particulate filter page and this app's copy of the QNX reader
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
OUT = ROOT / "build/particulate-filter"
NAME = "ParticulateFilter"
sys.path.insert(0, str(ROOT / "tools/build"))
sys.path.insert(0, str(ROOT / "platform/sport-page/panel"))
sys.path.insert(0, str(HERE / "art"))
sys.path.insert(0, str(HERE / "request"))
import qnx_toolchain as qnx
import styles
from idrive_page import write_texts, build_images, build_library, write_symbols
from session_log import build_session_log
from request_button import TEXTS
from build_request import build_request

PROGRAMS = ("nbt_sport", "nbt_dpfreq", "nbt_log")


def page(args, stage):
    panel, flag = styles.panel(HERE, args.style)
    shared = ROOT / "platform/sport-page"
    files = ("page.cpp", "visit.cpp", "subscriptions.cpp", "reports.cpp", "tick.cpp", "task.cpp", "popup.cpp", "settings.cpp")
    sources = [HERE / "page/entry.cpp", *(shared / f for f in files)]
    sources += ["-DSPORT_PAGE_CHANNELS=sport::channelCount", "-DSPORT_PAGE_RAW_LIMIT=0xFFFFFFFFu", HERE / "reader/files.cpp"]
    sources.append(flag)
    library = stage / f"lib{NAME}.so"
    nm, providers = build_library(args, library, sources)
    write_symbols(library, nm, providers, stage / "symbols.txt")
    build_images(stage / f"{NAME}_ALL_Images.zip", panel.generate(stage / f"{NAME}.xml"))
    shutil.copyfile(HERE / f"page/{NAME}.manifest", stage / f"{NAME}.manifest")
    texts = ("Particulate filter", "Particulate filter", *TEXTS)
    write_texts(stage / f"{NAME}_ALL_Texts.zip", texts, stage / f"{NAME}.xml")


def package(stage, folder):
    payload = folder / "payload"
    payload.mkdir(exist_ok=True)
    with ZipFile(folder / f"{NAME}.zip", "w") as archive:
        for path in sorted(stage.iterdir()):
            if path.name != "symbols.txt":
                info = ZipInfo(f"{NAME}/" + path.name)
                info.create_system = 3
                info.external_attr = (0o100755 if path.name in PROGRAMS else 0o100644) << 16
                archive.writestr(info, path.read_bytes(), compress_type=ZIP_DEFLATED)
            path.replace(payload / path.name)


def main():
    parser = argparse.ArgumentParser()
    source = parser.add_mutually_exclusive_group()
    source.add_argument("--hu", type=Path, help="root of the extracted NBT filesystem")
    source.add_argument("--fw", type=Path, default=ROOT / "local/hmi-libs", help="two Classic framework libraries")
    styles.add_argument(parser, HERE)
    args = parser.parse_args()
    args.sdp = qnx.sdp_root()
    args.fw = (args.hu / "opt/hmi/lib" if args.hu else args.fw).resolve()
    qnx.use_toolchain()
    folder = OUT / styles.folder(HERE, args.style)
    folder.mkdir(exist_ok=True, parents=True)
    os.environ["TMP"] = os.environ["TEMP"] = str(folder)
    reader = [ROOT / "platform/sport-reader/build.py", "--files", HERE / "reader/files.cpp", "--out", OUT / "reader"]
    subprocess.run([sys.executable, "-B", *reader], cwd=ROOT, check=True)
    with tempfile.TemporaryDirectory(dir=folder) as temp:
        stage = Path(temp)
        page(args, stage)
        shutil.copyfile(OUT / "reader/nbt_sport", stage / "nbt_sport")
        build_session_log(stage / "nbt_log")
        build_request(stage / "nbt_dpfreq")
        package(stage, folder)
    print(folder / f"{NAME}.zip")


if __name__ == "__main__":
    main()
