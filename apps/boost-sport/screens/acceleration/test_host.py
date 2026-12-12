# SPDX-License-Identifier: GPL-3.0-only
# run the C tests and decode their PNGs with the Docker image's Python
import csv
from datetime import datetime
import hashlib
from pathlib import Path
import struct
import subprocess
import zlib

MODULE = Path(__file__).resolve().parent
ROOT = MODULE.parents[3]
BUILD = ROOT / "build/acceleration"
PREVIEWS = ("ready", "running", "done", "aborted")
WIDTH, HEIGHT = (1024, 374)
LIMIT = 128 * 1024
RECORDED_SHA256 = "4dbdec8bdbec8b90edc170ab0c7ed4159a6fb59ca04df6c3dc2deebb85a3db9a"


def build_and_run():
    folder = str(BUILD / "obj")
    compiler = ["gcc", "-std=c99", "-O2", "-Wall", "-Wextra", "-Werror", "-I", str(ROOT), "-I", folder]
    recording = BUILD / "recorded.csv"
    normalized = b""
    if recording.is_file():
        with recording.open("rb") as source:
            assert hashlib.sha256(source.read()).hexdigest() == RECORDED_SHA256
        with recording.open() as source:
            rows = csv.reader(source)
            next(rows)
            normalized = recorded_samples(rows)
    else:
        print("acceleration: recorded.csv not downloaded, recorded replay skipped")
    subprocess.check_call(compiler + ["-o", "test_logic", str(MODULE / "acceleration.c"),
                                      str(MODULE / "test_logic.c")], cwd=folder)
    with subprocess.Popen(["./test_logic"], stdin=subprocess.PIPE, cwd=folder) as test:
        test.communicate(normalized)
        assert test.returncode == 0
    zlib_headers = BUILD / "zlib"
    zlib_library = "-l:libz.so.1" if zlib_headers.is_dir() else "-lz"
    sources = [str(MODULE / name) for name in ("acceleration.c", "draw.c", "test_frames.c")]
    subprocess.check_call(compiler + ["-I", str(zlib_headers)] + sources +
                          ["art.S", zlib_library, "-o", "test_frames"], cwd=folder)
    subprocess.check_call([str(BUILD / "obj/test_frames")], cwd=str(BUILD))


def recorded_samples(rows):
    origin, last_ms = None, -200
    samples = []
    for stamp, value in rows:
        instant = datetime.strptime(stamp, "%Y-%m-%dT%H:%M:%S.%fZ")
        if origin is None:
            origin = instant
        span = instant - origin
        ms = span.seconds * 1000 + span.microseconds // 1000
        if ms - last_ms >= 200:
            samples.append("{} {}\n".format(ms, round(float(value))))
            last_ms = ms
    return "".join(samples).encode("ascii")


def decode(data):
    assert data.startswith(b"\x89PNG\r\n\x1a\n")
    chunks = []
    pos = 8
    while pos < len(data):
        length, kind = struct.unpack_from(">I4s", data, pos)
        end = pos + 8 + length
        payload = data[pos + 8:end]
        assert zlib.crc32(kind + payload) == struct.unpack_from(">I", data, end)[0]
        chunks.append((kind, payload))
        pos = end + 4
    assert pos == len(data) and [kind for kind, _ in chunks] == [b"IHDR", b"IDAT", b"IEND"]
    assert struct.unpack(">IIBBBBB", chunks[0][1]) == (WIDTH, HEIGHT, 8, 6, 0, 0, 0)
    raw = zlib.decompress(chunks[1][1])
    stride = WIDTH * 4 + 1
    assert len(raw) == stride * HEIGHT
    rows = [raw[i:i + stride] for i in range(0, len(raw), stride)]
    assert all(row[0] == row[4] == row[-1] == 0 for row in rows)
    assert not any(rows[0][4::4]) and not any(rows[-1][4::4])
    assert any(0 < alpha < 255 for row in rows for alpha in row[4::4])
    assert any(255 in row[4::4] for row in rows)
    return rows


def check_images():
    previews = [ROOT / "build" / ("boost-sport-acceleration-" + name + ".png") for name in PREVIEWS]
    stress = [BUILD / "frame-empty.png"] + [BUILD / ("frame-stress-%d.png" % i) for i in range(9)]
    sizes = {}
    trace_colors = ((117, 145, 169), (58, 184, 250), (82, 231, 122), (255, 99, 87))
    for path in previews + stress:
        with path.open("rb") as frame:
            data = frame.read()
        assert 0 < len(data) < LIMIT
        rows = decode(data)
        sizes[path.name] = len(data)
        if path in previews:
            color = trace_colors[previews.index(path)]
            chart = [row[1 + 4 * 56:1 + 4 * 627] for row in rows[230:331]]
            marker = bytes(color + (255,))
            assert any(marker in row for row in chart)
    print("{} RGBA PNGs decoded. Largest frame {} ({} bytes)".format(
        len(sizes), max(sizes, key=sizes.get), max(sizes.values())))
    for path in previews:
        print(path.name, sizes[path.name])


if __name__ == "__main__":
    build_and_run()
    check_images()
