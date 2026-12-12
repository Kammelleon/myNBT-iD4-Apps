# SPDX-License-Identifier: GPL-3.0-only
# build nbt_gearbox for Classic x86 QNX and audit its dynamic imports
import argparse
import os
from pathlib import Path
import subprocess
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.dont_write_bytecode = True
sys.path.insert(0, str(ROOT / "tools/build"))
import qnx_toolchain as qnx


def readelf(path, *flags):
    result = subprocess.run([qnx.tool("ntox86-readelf"), *flags, str(path)],
                            capture_output=True, text=True, check=True)
    for line in result.stderr.splitlines():
        # the boot libc has PT_DYNAMIC without a section header
        if line != "readelf: Error: no .dynamic section in the dynamic segment":
            print(line, file=sys.stderr)
    return result.stdout


def imports(binary):
    rows = subprocess.check_output([qnx.tool("ntox86-nm"), "-D", "-u", str(binary)], text=True).splitlines()
    undefined = {name: kind for kind, name in (line.split() for line in rows)}
    relocations = (line.split() for line in readelf(binary, "-r", "-W").splitlines())
    copies = {fields[4] for fields in relocations if len(fields) >= 5 and fields[2] == "R_386_COPY"}
    return undefined, copies


def exports(path):
    rows = (line.split() for line in readelf(path, "-D", "-s", "-W").splitlines())
    symbols = {row[8] for row in rows if len(row) == 9 and row[0].isdigit() and row[5] in {"GLOBAL", "WEAK"}
               and row[6] in {"DEFAULT", "PROTECTED"} and row[7] != "UND"}
    if not symbols:
        raise SystemExit(f"No dynamic export definitions found in {path}")
    return symbols


def audit(undefined, copies, paths, report):
    libraries = {path.name: exports(path) for path in paths}
    missing = []
    with report.open("w", encoding="ascii") as output:
        output.write("Symbol Type Providers\n")
        for name, kind in sorted([*undefined.items(), *((name, "COPY") for name in copies)]):
            providers = [lib for lib, symbols in libraries.items() if name in symbols]
            output.write(f"{name} {kind} {', '.join(providers) or 'UNRESOLVED'}\n")
            if not providers:
                missing.append(name)
    if missing:
        raise SystemExit("Missing from car libraries: " + ", ".join(missing))
    print(f"Verified {len(undefined)} imports and {len(copies)} copy relocations in {report}")


def main():
    parser = argparse.ArgumentParser(description="Build the standalone QNX nbt_gearbox reader")
    parser.add_argument("--out", type=Path, default=ROOT / "build/engine-temperatures/gearbox")
    parser.add_argument("--car-libs", nargs="+", type=Path, help="paths to extracted QNX shared libraries")
    args = parser.parse_args()
    out = args.out.resolve()
    if ROOT / "build" not in out.parents:
        parser.error("--out must be under build/ in the repository")
    out.mkdir(parents=True, exist_ok=True)
    qnx.use_toolchain()
    for name in ("TMP", "TEMP", "TMPDIR"):
        os.environ[name] = str(out)
    most = ROOT / "platform/most-dsi"
    binary = out / "nbt_gearbox"
    sources = ["main.cpp", "session.cpp", "stats.cpp", "options.cpp", "records.cpp", "heartbeat.cpp"]
    platform = ["dsi_client.cpp", "most/client.cpp", "tunnel/tunnel.cpp", "tunnel/lock/lock.cpp",
                "tunnel/transport/transport.cpp", "tunnel/transport/events.cpp"]
    # the C++ startup object probes a weak Java hook absent from the head unit
    command = [qnx.tool("qcc"), *qnx.CXX_FLAGS, "-I" + most.as_posix(), "-I" + ROOT.as_posix(),
               *((HERE / name).as_posix() for name in sources), *((most / name).as_posix() for name in platform),
               "-o", binary.as_posix(), "-lm", "-Wl,--defsym,_Jv_RegisterClasses=0"]
    subprocess.run(command, cwd=out, check=True)
    undefined, copies = imports(binary)
    (out / "symbols.txt").write_text("".join(name + "\n" for name in sorted(undefined)), encoding="ascii")
    print(f"Built {binary} ({binary.stat().st_size} bytes)")
    print(f"Wrote {len(undefined)} dynamic imports to {out / 'symbols.txt'}")
    if args.car_libs:
        audit(undefined, copies, [path.resolve() for path in args.car_libs], out / "imports-audit.txt")


if __name__ == "__main__":
    main()
