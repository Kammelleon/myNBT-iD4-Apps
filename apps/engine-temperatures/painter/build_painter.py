# SPDX-License-Identifier: GPL-3.0-only
# build the temperature painter and its glyph atlas for QNX x86
import os
from pathlib import Path
import subprocess
import sys
import tempfile

from artwork import ROOT, generate

sys.path.insert(0, str(ROOT / "tools/build"))
import qnx_toolchain as qnx

HERE = Path(__file__).resolve().parent
PROGRAM = "temperature_panel"


def build(args, stage):
    qnx.use_toolchain()
    zlib = args.sdp / "target/qnx6/x86/usr/lib/libz.so.2"
    with tempfile.TemporaryDirectory(dir=stage) as temp:
        folder = Path(temp)
        generate(folder)
        env = dict(os.environ, TMP=str(folder), TEMP=str(folder))
        subprocess.run([qnx.tool("ntox86-gcc"), "-c", "art.S", "-o", "art.o"],
                       cwd=folder, env=env, check=True)
        subprocess.run([qnx.tool("ntox86-gcc"), "-O2", "-Wall", "-Wextra", "-Werror",
                        "-fno-exceptions", "-fno-rtti", "-I", ROOT, "-I", folder,
                        "-Wl,-s", "-Wl,--allow-shlib-undefined", "-Wl,-rpath-link," + str(zlib.parent),
                        HERE / "main.cpp", HERE / "draw.cpp", HERE.parent / "exchange/exchange.cpp",
                        folder / "art.o", zlib, "-o", stage / PROGRAM], env=env, check=True)
    return (PROGRAM,)
