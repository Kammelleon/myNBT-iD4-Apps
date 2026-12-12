# SPDX-License-Identifier: GPL-3.0-only
# generate acceleration artwork and link one QNX x86 object
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys

sys.dont_write_bytecode = True

from artwork import generate

MODULE = Path(__file__).resolve().parent
ROOT = MODULE.parents[3]
OUTPUT = ROOT / "build/acceleration"
SOURCES = ("acceleration.c", "draw.c")
FLAGS = ("-std=c99", "-O2", "-fPIC", "-Wall", "-Wextra", "-Werror")

sys.path.insert(0, str(ROOT / "tools/build"))
from qnx_toolchain import tool, use_toolchain


def prepare(folder):
    headers = folder / MODULE.relative_to(ROOT)
    headers.mkdir(parents=True, exist_ok=True)
    generate(folder, headers)
    shutil.copyfile(MODULE.parents[1] / "panel/encode.h", headers / "encode.h")
    (folder / "art.S").write_text(
        "// SPDX-License-Identifier: GPL-3.0-only\n// embed compressed acceleration artwork\n"
        '.section .rodata\n.balign 4\n.globl acceleration_art\n.hidden acceleration_art\n'
        'acceleration_art:\n.incbin "art.bin"\n'
        '#if defined(__linux__)\n.section .note.GNU-stack,"",@progbits\n#endif\n', encoding="ascii")


def compile_qnx(folder):
    use_toolchain()
    env = dict(os.environ, TMP=str(folder), TEMP=str(folder))

    def run(name, *args):
        subprocess.run([tool("ntox86-" + name), *args], cwd=folder, env=env, check=True)

    run("gcc", "-c", "art.S", "-o", "art.o")
    for source in SOURCES:
        run("gcc", *FLAGS, "-I", ROOT, "-I", folder, "-c", MODULE / source, "-o", Path(source).with_suffix(".o"))
    run("ld", "-r", "acceleration.o", "draw.o", "art.o", "-o", "acceleration.tmp.o")
    (folder / "acceleration.tmp.o").replace(OUTPUT / "acceleration.o")


def main():
    parser = argparse.ArgumentParser(description="Build the acceleration timer for QNX x86")
    parser.add_argument("--art-only", action="store_true", help="generate the inputs for the Docker host suite")
    args = parser.parse_args()
    folder = OUTPUT / "obj"
    prepare(folder)
    if not args.art_only:
        compile_qnx(folder)
        print(OUTPUT / "acceleration.o")


if __name__ == "__main__":
    main()
