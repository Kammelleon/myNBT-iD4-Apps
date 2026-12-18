# SPDX-License-Identifier: GPL-3.0-only
# build the Fault codes page and this app's copy of the QNX reader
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
OUT = ROOT / "build/fault-codes"
NAME = "FaultCodes"
sys.path.insert(0, str(ROOT / "tools/build"))
sys.path.insert(0, str(ROOT / "platform/sport-page/panel"))
sys.path.insert(0, str(HERE / "panel"))
from layout import Panel
import qnx_toolchain as qnx
from idrive_page import build_images, build_library, write_symbols, LANGUAGES

PROGRAMS = ("nbt_sport", "nbt_faults")


def page(args, stage):
    shared = ROOT / "platform/sport-page"
    files = ("page.cpp", "visit.cpp", "subscriptions.cpp", "tick.cpp")
    sources = [HERE / "page/entry.cpp", *(shared / f for f in files)]
    library = stage / f"lib{NAME}.so"
    nm, providers = build_library(args, library, sources)
    write_symbols(library, nm, providers, stage / "symbols.txt")
    build_images(stage / f"{NAME}_ALL_Images.zip", Panel().generate(stage / f"{NAME}.xml"))
    shutil.copyfile(HERE / f"page/{NAME}.manifest", stage / f"{NAME}.manifest")
    with ZipFile(stage / f"{NAME}_ALL_Texts.zip", "w", ZIP_DEFLATED) as texts:
        for language in LANGUAGES:
            texts.writestr(language + ".txt", f"100000={language}\n1=Fault codes\n2=Fault codes\n")


# the titles come from a file made on this computer by tools/make_fault_texts.py; without one the page has a single
# line that no real code matches and says it has no description
def titles(stage, source):
    target = stage / "fault_texts"
    if source:
        shutil.copyfile(source, target)
    else:
        target.write_text("00 000000 No titles installed\n")


def faults_program(binary):
    most = ROOT / "platform/most-dsi"
    sources = [HERE / "reader/nbt_faults.cpp", HERE / "reader/tunnel.cpp", most / "dsi_client.cpp", most / "most/client.cpp"]
    command = [qnx.tool("qcc"), *qnx.CXX_FLAGS, "-I" + most.as_posix(), "-I" + ROOT.as_posix(),
               *(path.as_posix() for path in sources), "-o", binary.as_posix(), "-lm"]
    subprocess.run(command, cwd=binary.parent, check=True)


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
    parser.add_argument("--texts", type=Path, default=OUT / "fault_texts.txt",
                        help="titles made by tools/make_fault_texts.py; none is installed when the file is absent")
    args = parser.parse_args()
    args.sdp = qnx.sdp_root()
    args.fw = (args.hu / "opt/hmi/lib" if args.hu else args.fw).resolve()
    qnx.use_toolchain()
    folder = OUT / "page"
    folder.mkdir(exist_ok=True, parents=True)
    os.environ["TMP"] = os.environ["TEMP"] = str(folder)
    reader = [ROOT / "platform/sport-reader/build.py", "--files", HERE / "reader/files.cpp", "--out", OUT / "reader"]
    subprocess.run([sys.executable, "-B", *reader], cwd=ROOT, check=True)
    with tempfile.TemporaryDirectory(dir=folder) as temp:
        stage = Path(temp)
        page(args, stage)
        shutil.copyfile(OUT / "reader/nbt_sport", stage / "nbt_sport")
        faults_program(stage / "nbt_faults")
        titles(stage, args.texts if args.texts.is_file() else None)
        package(stage, folder)
    print(folder / f"{NAME}.zip")


if __name__ == "__main__":
    main()
