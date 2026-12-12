# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Valentin Radu
"""The QNX SDP 6.5.0 toolchain for the plugin builds: where it is, its license, the compiler options.

The toolchain part of tools/build/build_qnx.py of NBT-CarPlay, unchanged.
"""
import os
import shutil
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
# The toolchain (QNX SDP 6.5.0 for Windows hosts), the first of: the folder in NBT_QNX650, the installer's C:\QNX650,
# local/QNX650 (a copy, e.g. from local.7z in CI).
SDP_VARIABLE = "NBT_QNX650"
SDP_PLACES = [Path("C:/QNX650")] if os.name == "nt" else []
LOCAL_SDP = ROOT / "local" / "QNX650"
# Its license: qcc reads it from $QNX_CONFIGURATION/license/. The first of: the folder in QNX_CONFIGURATION, where the
# installer and qnxactivate put it (C:\Program Files (x86)\QNX Software Systems on 64-bit Windows), local/qnxconfig.
CONFIGURATION_VARIABLE = "QNX_CONFIGURATION"
CONFIGURATION_PLACES = ([Path("C:/Program Files (x86)/QNX Software Systems"),
                         Path("C:/Program Files/QNX Software Systems")] if os.name == "nt" else [])
LOCAL_CONFIGURATION = ROOT / "local" / "qnxconfig"
CC = ["-V4.4.2,gcc_ntox86"]
CXX = ["-V4.4.2,gcc_ntox86_cpp", "-lang-c++", "-O1", "-Wall", "-D_QNX_SOURCE", "-Wc,-std=gnu++0x"]


def host_dir(sdp=None):
    return (sdp or find_sdp()) / "host" / ("win32" if os.name == "nt" else "linux") / "x86"


def has_qcc(sdp):
    return shutil.which("qcc", path=str(host_dir(sdp) / "usr" / "bin")) is not None


def find_sdp():
    """The toolchain folder: NBT_QNX650 if set (also when wrong: then it is reported missing), else C:/QNX650 if it
    has qcc, else local/QNX650."""
    if os.environ.get(SDP_VARIABLE):
        return Path(os.environ[SDP_VARIABLE])
    for place in SDP_PLACES:
        if has_qcc(place):
            return place
    return LOCAL_SDP


def find_configuration():
    """The license folder (with license/ in it): QNX_CONFIGURATION if set, else the installer's, else
    local/qnxconfig."""
    if os.environ.get(CONFIGURATION_VARIABLE):
        return Path(os.environ[CONFIGURATION_VARIABLE])
    for place in CONFIGURATION_PLACES:
        if (place / "license").is_dir():
            return place
    return LOCAL_CONFIGURATION


def tool(name):
    """Full path of a toolchain program (on Windows, subprocess looks programs up in this process's PATH only)."""
    found = shutil.which(name, path=str(host_dir() / "usr" / "bin"))
    if not found:
        raise SystemExit("%s not found in %s" % (name, host_dir() / "usr" / "bin"))
    return found


def use_toolchain():
    """QNX_HOST / QNX_TARGET / PATH for the toolchain, and QNX_CONFIGURATION (the license), for this process and
    the compilers it starts."""
    sdp, configuration = find_sdp(), find_configuration()
    print("toolchain %s, license %s" % (sdp, configuration), flush=True)
    os.environ["QNX_CONFIGURATION"] = configuration.as_posix()
    os.environ["QNX_HOST"] = host_dir(sdp).as_posix()
    os.environ["QNX_TARGET"] = (sdp / "target" / "qnx6").as_posix()
    os.environ["PATH"] = str(host_dir(sdp) / "usr" / "bin") + os.pathsep + os.environ.get("PATH", "")
