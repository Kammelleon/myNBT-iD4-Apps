# SPDX-License-Identifier: GPL-3.0-only
# build the CPU Sport panel as one relocatable object for QNX x86
import argparse
import os
from pathlib import Path
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True

from layout import generate

MODULE = Path(__file__).resolve().parent
ROOT = MODULE.parents[2]


sys.path.insert(0, str(ROOT / "tools/build"))
from qnx_toolchain import tool, use_toolchain


def compile_object(folder):
    use_toolchain()
    env = dict(os.environ, TMP=str(folder), TEMP=str(folder))

    def run(name, *args):
        subprocess.run([tool("ntox86-" + name), *args], cwd=folder, env=env, check=True)

    (folder / "art.S").write_text(
        "// SPDX-License-Identifier: GPL-3.0-only\n// compressed Sport tiles\n"
        '.section .rodata\n.balign 4\n.globl sport_panel_art\nsport_panel_art:\n.incbin "art.bin"\n',
        encoding="ascii")
    run("gcc", "-c", "art.S", "-o", "art.o")
    run("gcc", "-std=c99", "-O2", "-fPIC", "-Wall", "-Wextra", "-Werror", "-I", ROOT,
        "-I", folder, "-c", MODULE / "panel.c", "-o", "draw.o")
    run("ld", "-r", "draw.o", "art.o", "-o", "panel.o")


def main():
    parser = argparse.ArgumentParser(description="Build the Sport PNG panel for QNX i386")
    parser.add_argument("--out", type=Path, default=ROOT / "build/boost-sport/panel")
    parser.add_argument("--width", type=int, default=1024)
    parser.add_argument("--height", type=int, default=374)
    args = parser.parse_args()
    output = args.out.resolve()
    output.mkdir(exist_ok=True, parents=True)
    with tempfile.TemporaryDirectory(dir=output) as temp:
        folder = Path(temp)
        generate(folder, args.width, args.height)
        compile_object(folder)
        (folder / "panel.o").replace(output / "panel.o")
    print(output / "panel.o")


if __name__ == "__main__":
    main()
