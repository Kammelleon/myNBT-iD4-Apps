# SPDX-License-Identifier: GPL-3.0-only
# build nbt_switch, the program that sets the map, the exhaust flap, the cooling and the drive
from pathlib import Path
import subprocess

import qnx_toolchain as qnx

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
SOURCES = ("main.cpp", "operation.cpp", "active_map.cpp", "tunnel.cpp", "tunnel_events.cpp", "exchange.cpp")


def build_switch(binary):
    most = ROOT / "platform/most-dsi"
    sources = [*(HERE / name for name in SOURCES), most / "dsi_client.cpp", most / "most/client.cpp"]
    command = [qnx.tool("qcc"), *qnx.CXX_FLAGS, "-I" + most.as_posix(), "-I" + ROOT.as_posix(),
               *(path.as_posix() for path in sources), "-o", binary.as_posix(), "-lm"]
    subprocess.run(command, cwd=binary.parent, check=True)
