# SPDX-License-Identifier: GPL-3.0-only
# build nbt_dpfreq, the program that asks the engine control unit for a regeneration
from pathlib import Path
import subprocess

import qnx_toolchain as qnx

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
TUNNEL = ("tunnel.cpp", "tunnel_events.cpp", "exchange.cpp")


def build_request(binary):
    most = ROOT / "platform/most-dsi"
    sources = [HERE / "main.cpp", HERE / "operation.cpp", *(ROOT / "platform/unit-tunnel" / name for name in TUNNEL),
               most / "dsi_client.cpp", most / "most/client.cpp"]
    command = [qnx.tool("qcc"), *qnx.CXX_FLAGS, "-I" + most.as_posix(), "-I" + ROOT.as_posix(),
               *(path.as_posix() for path in sources), "-o", binary.as_posix(), "-lm"]
    subprocess.run(command, cwd=binary.parent, check=True)
