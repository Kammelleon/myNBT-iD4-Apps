# SPDX-License-Identifier: GPL-3.0-only
# build Classic NBT x86 artifacts with an external NBTFoundry toolchain
import re
import shlex
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

from elf_symbols import HMI_LIBS, RUNTIME_LIBS

ROOT = Path(__file__).resolve().parents[2]


class Toolchain:
    def __init__(self, root):
        root = Path(root).resolve()
        self.bin = root / "bin"
        self.target = root / "i686-nbt" / "qnx"
        makefile = self.target / "target.mk"
        if not makefile.is_file():
            raise SystemExit(f"NBTFoundry x86 QNX target not found: {makefile}")
        text = makefile.read_text(encoding="utf-8").replace("\\\n", " ")
        self.values = dict(re.findall(r"^(NBT_QNX_\w+)\s*:?=\s*(.+)$", text, flags=re.MULTILINE))

    def flags(self, name):
        return [
            part for word in shlex.split(self.values["NBT_QNX_" + name])
            for part in self.expand(word)
        ]

    def expand(self, word):
        if re.fullmatch(r"\$\(NBT_QNX_\w+\)", word):
            return self.flags(word[len("$(NBT_QNX_"):-1])
        return [word.replace("$(NBT_QNX)", self.target.as_posix())]

    def executable(self, tool):
        for name in (tool, tool + ".exe"):
            candidate = self.bin / name
            if candidate.is_file():
                return candidate
        raise SystemExit(f"NBTFoundry tool {tool} not found in {self.bin}")

    def run(self, tool, *args):
        subprocess.run([self.executable(tool), *args], check=True)

    def objects(self, work, sources, *, cpp, standard, options=()):
        compiler = "clang++" if cpp else "clang"
        flags = self.flags("CXXFLAGS" if cpp else "CFLAGS")
        objects = []
        for i, source in enumerate(sources):
            obj = work / f"source-{i}.o"
            self.run(compiler, *flags, "-std=" + standard, "-O2", "-Wall", "-I", ROOT,
                     *options, "-c", source, "-o", obj)
            objects.append(obj)
        return objects

    def program(self, work, target, sources, *, cpp=False, libraries=(), options=()):
        standard = "gnu++11" if cpp else "gnu99"
        objects = self.objects(work, sources, cpp=cpp, standard=standard, options=options)
        self.run("ld.lld", *self.flags("LDFLAGS"), *objects, *libraries, *self.flags("LDLIBS"), "-o", target)

    def library(self, args, target, sources):
        providers = [args.fw / name for name in (*HMI_LIBS, *RUNTIME_LIBS)]
        for file in providers:
            if not file.is_file():
                raise SystemExit(f"Guest library not found: {file}")
        files = [source for source in sources if not str(source).startswith("-")]
        flags = [source for source in sources if str(source).startswith("-")]
        with TemporaryDirectory(dir=target.parent) as temp:
            objects = self.objects(Path(temp), files, cpp=True, standard="gnu++03", options=(
                "-Wextra", "-Werror", "-fvisibility=hidden", "-fno-exceptions", "-fno-rtti", *flags,
            ))
            # link with the stub, then verify imports against the guest libc
            self.run("ld.lld", "-shared", "-z", "defs", "--no-rosegment", "--disable-new-dtags",
                     "--hash-style=both", "-z", "norelro", "-z", "max-page-size=4096", "-soname", target.name,
                     *objects, *providers[:-1], "-L" + str(self.target / "lib"), "-lc", "-o", target)
        return self.executable("llvm-nm"), providers
