# SPDX-License-Identifier: GPL-3.0-only
# build every app and stage it for the installer app: the page, the boost reader, then build/payload/
# usage: python tools/build/build_manager_payload.py [--hmi-libs local/hmi-libs]
import argparse
from pathlib import Path
import shutil
import subprocess
import sys

REPOSITORY = Path(__file__).resolve().parents[2]
BOOST_AND_TORQUE = REPOSITORY / "apps" / "boost-and-torque"
BUILD = REPOSITORY / "build" / "boost-and-torque"


def run(*command):
    print("+", " ".join(str(part) for part in command), flush=True)
    subprocess.run([str(part) for part in command], cwd=REPOSITORY, check=True)


def stage_phone():
    source = REPOSITORY / "installer" / "payload"
    target = REPOSITORY / "build" / "payload" / "phone"
    if target.resolve() != target:
        raise ValueError(f"Phone staging folder resolves outside its expected path: {target}")
    # an earlier package must not be packed in place of a missing one
    if target.exists():
        shutil.rmtree(target)
    if not (source / "manifest.json").is_file():
        print("Phone payload missing: run installer/make_payload.py to stage CarPlay and Android Auto.", flush=True)
        return
    shutil.copytree(source, target)
    print(f"Phone payload staged: {target}", flush=True)


def main():
    parser = argparse.ArgumentParser(description="Build the apps and stage them for the installer app.")
    parser.add_argument("--hmi-libs", type=Path, default=REPOSITORY / "local" / "hmi-libs",
                        help="folder with libAppFramework.A.so and libCoreFramework.A.so from the head unit")
    args = parser.parse_args()
    stage_phone()
    run(sys.executable, BOOST_AND_TORQUE / "page" / "build.py", "--fw", args.hmi_libs, "--out", BUILD / "page")
    run(sys.executable, "-B", BOOST_AND_TORQUE / "reader" / "build.py", "--out", BUILD / "reader")
    run("node", "manager/tools/stage_payload.js", "boost-and-torque", BUILD / "page", BUILD / "reader" / "nbt_boost")
    temperatures = REPOSITORY / "build" / "engine-temperatures" / "page"
    run(sys.executable, "-B", REPOSITORY / "apps/engine-temperatures/page/build.py",
        "--fw", args.hmi_libs, "--out", temperatures)
    run("node", "manager/tools/stage_payload.js", "engine-temperatures", temperatures)
    run(sys.executable, "-B", REPOSITORY / "apps/boost-sport/build.py", "--fw", args.hmi_libs)
    run("node", "apps/boost-sport/installer/stage.js")
    faults = REPOSITORY / "build" / "fault-codes"
    reader_build = REPOSITORY / "apps/fault-codes/reader/build.py"
    if reader_build.is_file():
        run(sys.executable, "-B", reader_build, "--out", faults / "reader")
    run(sys.executable, REPOSITORY / "apps/fault-codes/page/build.py", "--fw", args.hmi_libs, "--out", faults / "page")
    run("node", "manager/tools/stage_payload.js", "fault-codes", faults / "page")


if __name__ == "__main__":
    main()
