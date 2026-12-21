# SPDX-License-Identifier: GPL-3.0-only
# build the Boost library with the bar renderer and include the matching reader in its payload
import argparse
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

from idrive_page import build_images, build_library, write_symbols, write_texts
from layout import Panel
import qnx_toolchain as qnx

NAME = "BoostAndTorque"
PROGRAMS = ("nbt_boost", "nbt_log")


def package(page, sources, texts, options):
    root = page.parents[2]
    parser = argparse.ArgumentParser()
    parser.add_argument("--sdp", type=Path, default=qnx.sdp_root())
    parser.add_argument("--fw", type=Path, required=True)
    parser.add_argument("--out", type=Path, default=root / "build/boost-and-torque/page-bars")
    args = parser.parse_args(options)
    payload = args.out / "payload"
    payload.mkdir(exist_ok=True, parents=True)
    with tempfile.TemporaryDirectory(dir=args.out) as temp:
        stage = Path(temp).resolve()
        reader = page.parent / "reader/build.py"
        subprocess.run([sys.executable, "-B", reader], check=True)
        for program in PROGRAMS:
            shutil.copyfile(root / "build/boost-and-torque/reader" / program, stage / program)
        library = stage / f"lib{NAME}.so"
        inputs = [page / name for name in sources + ["bar_refresh.cpp"]]
        nm, providers = build_library(args, library, inputs + ["-DDESIGN_BARS"])
        xml = stage / f"{NAME}.xml"
        build_images(stage / f"{NAME}_ALL_Images.zip", Panel().generate(xml))
        write_texts(stage / f"{NAME}_ALL_Texts.zip", texts, xml)
        shutil.copyfile(page / f"{NAME}.manifest", stage / f"{NAME}.manifest")
        write_symbols(library, nm, providers, stage / "symbols.txt")
        with ZipFile(args.out / f"{NAME}.zip", "w") as archive:
            for path in sorted(stage.iterdir()):
                if path.name != "symbols.txt":
                    info = ZipInfo(f"{NAME}/{path.name}")
                    info.create_system = 3
                    info.external_attr = (0o100755 if path.name in PROGRAMS else 0o100644) << 16
                    archive.writestr(info, path.read_bytes(), compress_type=ZIP_DEFLATED)
                path.replace(payload / path.name)
