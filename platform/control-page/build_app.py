# SPDX-License-Identifier: GPL-3.0-only
# build an app made of the control page, its program for the engine unit and this app's copy of the QNX reader
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools/build"), str(ROOT / "platform/sport-page/panel"),
                str(ROOT / "platform/control-page/panel")]
import qnx_toolchain as qnx
from idrive_page import write_texts, build_images, build_library, write_symbols
from session_log import build_session_log

PAGE = ("page.cpp", "visit.cpp", "subscriptions.cpp", "reports.cpp", "tick.cpp", "task.cpp", "popup.cpp", "settings.cpp")
PROGRAM = ("engine-control/main.cpp", "engine-control/operation.cpp", "engine-control/active.cpp", "unit-tunnel/tunnel.cpp",
           "unit-tunnel/tunnel_events.cpp", "unit-tunnel/exchange.cpp", "most-dsi/dsi_client.cpp",
           "most-dsi/most/client.cpp")


class App:
    # name: of the plugin and its files; program: the file that talks to the engine unit; panel: a ControlPanel
    def __init__(self, folder, name, title, program, panel):
        self.folder, self.name, self.title, self.program, self.panel = folder, name, title, program, panel
        self.out = ROOT / "build" / folder.name

    def page(self, args, stage):
        sources = [self.folder / "page/entry.cpp", self.folder / "commands.cpp", self.folder / "reader/files.cpp"]
        sources += [ROOT / "platform/sport-page" / name for name in PAGE]
        sources += ["-DSPORT_PAGE_CHANNELS=sport::channelCount", "-DSPORT_PAGE_RAW_LIMIT=0xFFFFFFFFu"]
        library = stage / f"lib{self.name}.so"
        nm, providers = build_library(args, library, sources)
        write_symbols(library, nm, providers, stage / "symbols.txt")
        build_images(stage / f"{self.name}_ALL_Images.zip", self.panel.generate(stage / f"{self.name}.xml"))
        shutil.copyfile(self.folder / f"page/{self.name}.manifest", stage / f"{self.name}.manifest")
        write_texts(stage / f"{self.name}_ALL_Texts.zip", (self.title, self.title, *self.panel.texts()),
                    stage / f"{self.name}.xml")

    def helper(self, binary):
        sources = [self.folder / "commands.cpp", *(ROOT / "platform" / name for name in PROGRAM)]
        most = ROOT / "platform/most-dsi"
        command = [qnx.tool("qcc"), *qnx.CXX_FLAGS, "-I" + most.as_posix(), "-I" + ROOT.as_posix(),
                   *(path.as_posix() for path in sources), "-o", binary.as_posix(), "-lm"]
        subprocess.run(command, cwd=binary.parent, check=True)

    def package(self, stage, folder):
        payload = folder / "payload"
        payload.mkdir(exist_ok=True)
        programs = ("nbt_sport", "nbt_log", self.program)
        with ZipFile(folder / f"{self.name}.zip", "w") as archive:
            for path in sorted(stage.iterdir()):
                if path.name != "symbols.txt":
                    info = ZipInfo(f"{self.name}/" + path.name)
                    info.create_system = 3
                    info.external_attr = (0o100755 if path.name in programs else 0o100644) << 16
                    archive.writestr(info, path.read_bytes(), compress_type=ZIP_DEFLATED)
                path.replace(payload / path.name)

    def build(self):
        parser = argparse.ArgumentParser()
        source = parser.add_mutually_exclusive_group()
        source.add_argument("--hu", type=Path, help="root of the extracted NBT filesystem")
        source.add_argument("--fw", type=Path, default=ROOT / "local/hmi-libs", help="two Classic framework libraries")
        args = parser.parse_args()
        args.sdp = qnx.sdp_root()
        args.fw = (args.hu / "opt/hmi/lib" if args.hu else args.fw).resolve()
        qnx.use_toolchain()
        folder = self.out / "page"
        folder.mkdir(exist_ok=True, parents=True)
        os.environ["TMP"] = os.environ["TEMP"] = str(folder)
        reader = [ROOT / "platform/sport-reader/build.py", "--files", self.folder / "reader/files.cpp",
                  "--out", self.out / "reader"]
        subprocess.run([sys.executable, "-B", *reader], cwd=ROOT, check=True)
        with tempfile.TemporaryDirectory(dir=folder) as temp:
            stage = Path(temp)
            self.page(args, stage)
            shutil.copyfile(self.out / "reader/nbt_sport", stage / "nbt_sport")
            build_session_log(stage / "nbt_log")
            self.helper(stage / self.program)
            self.package(stage, folder)
        print(folder / f"{self.name}.zip")
