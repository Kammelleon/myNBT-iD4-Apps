# SPDX-License-Identifier: GPL-3.0-only
# build every app and stage it for the installer app: the pages, their readers, build/payload/ and its languages
# usage: python tools/build/build_manager_payload.py [--hmi-libs local/hmi-libs]
import argparse
import json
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


def stage_identify():
    built = REPOSITORY / "build/ecu-identify"
    target = REPOSITORY / "build/payload/identify"
    run(sys.executable, "-B", REPOSITORY / "platform/ecu-identify/build.py", "--out", built)
    target.mkdir(parents=True)
    shutil.copyfile(built / "nbt_identify", target / "nbt_identify")


def info(app):
    return json.loads((app / "app.json").read_text(encoding="utf-8"))


def styles(app):
    return [entry["id"] for entry in info(app).get("styles", [])]


def stage_boost(fw):
    reader = BUILD / "reader"
    run(sys.executable, "-B", BOOST_AND_TORQUE / "reader/build.py", "--out", reader)
    for index, style in enumerate(styles(BOOST_AND_TORQUE)):
        page = BUILD / (f"page-{style}" if index else "page")
        target = f"boost-and-torque/{style}" if index else "boost-and-torque"
        run(sys.executable, "-B", BOOST_AND_TORQUE / "page/build.py", "--fw", fw, "--style", style, "--out", page)
        run("node", "manager/tools/stage_payload.js", target, page, reader / "nbt_boost", reader / "nbt_log")


def stage_sport(name, fw):
    app = REPOSITORY / "apps" / name
    for style in styles(app) or [None]:
        options = ["--style", style] if style else []
        run(sys.executable, "-B", app / "build.py", "--fw", fw, *options)
        if info(app).get("manualGearbox"):
            run(sys.executable, "-B", app / "build.py", "--fw", fw, *options, "--manual-gearbox")
    run("node", app / "installer/stage.js")


def main():
    parser = argparse.ArgumentParser(description="Build the apps and stage them for the installer app.")
    parser.add_argument("--hmi-libs", type=Path, default=REPOSITORY / "local" / "hmi-libs",
                        help="folder with libAppFramework.A.so and libCoreFramework.A.so from the head unit")
    args = parser.parse_args()
    revision = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=REPOSITORY, text=True).strip()
    (REPOSITORY / "build" / "manager-bundles.json").unlink(missing_ok=True)
    # only what this run stages may end up in the installer
    shutil.rmtree(REPOSITORY / "build" / "payload", ignore_errors=True)
    stage_boost(args.hmi_libs)
    for app in ("boost-sport", "acceleration-timer", "trip-and-fuel", "g-force", "engine-temperatures",
                "tuning-health", "particulate-filter", "xdrive", "my-dash", "mhd", "battery", "cylinder-balance",
                "oil-pressure", "trip-cost", "modo-sovietico"):
        stage_sport(app, args.hmi_libs)
    stage_identify()
    faults = REPOSITORY / "build" / "fault-codes"
    run(sys.executable, "-B", REPOSITORY / "apps/fault-codes/reader/build.py", "--out", faults / "reader")
    run(sys.executable, "-B", REPOSITORY / "apps/fault-codes/page/build.py", "--fw", args.hmi_libs, "--out", faults / "page")
    run("node", "manager/tools/stage_payload.js", "fault-codes", faults / "page", faults / "reader" / "nbt_faults",
        faults / "reader" / "nbt_log", REPOSITORY / "apps/fault-codes/texts/dtc-texts.txt")
    run(sys.executable, "-B", REPOSITORY / "tools/build/language_packs.py")
    run("node", "manager/tools/verify_payload.js", revision)


if __name__ == "__main__":
    main()
