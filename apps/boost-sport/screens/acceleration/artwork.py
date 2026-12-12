# SPDX-License-Identifier: GPL-3.0-only
# rasterize the acceleration panel and pack reusable glyphs
import sys
import zlib
from pathlib import Path

from PIL import Image, ImageDraw

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "panel"))
from art import GRAY, WHITE, digit, label, strip
from layout import header

WIDTH, HEIGHT = 1024, 374
CHART = (58, 232, 624, 328)
BAR_WIDTH, BAR_HEIGHT, BAR_COUNT, BAR_TILT = 604, 15, 20, 10
BLUE, GREEN, ORANGE, RED = (58, 184, 250), (82, 231, 122), (255, 164, 64), (255, 99, 87)
PALETTE = (BLUE, GREEN, ORANGE, RED)
TIME_SCALES = (2, 4, 6, 8, 10, 12, 16, 20, 30, 45, 60, 90, 120)
SCALE_FONT = "segoeuii.ttf"


def background():
    image = Image.new("RGBA", (WIDTH, HEIGHT))
    rules = ImageDraw.Draw(image)
    rules.line((657, 10, 657, 363), fill=(145, 157, 174, 132))
    label(image, "km/h", 549, 108, 23)
    label(image, "LAST (s)", 884, 33, 18, GRAY, 1)
    label(image, "BEST (s)", 1004, 33, 18, GRAY, 1)
    for y in (58, 145, 234):
        rules.line((689, y, 1007, y), fill=(145, 157, 174, 88))
    for y, title in zip((103, 191, 280), ("0–100", "100–200", "80–120")):
        label(image, title, 691, y, 22)
    label(image, "km/h", 691, 324, 15, GRAY, font=SCALE_FONT)
    left, top, right, bottom = CHART
    for k in range(5):
        y = top + k * (bottom - top) // 4
        x = left + k * (right - left) // 4
        rules.line((left, y, right, y), fill=(145, 157, 174, 86 if k in (0, 4) else 39))
        rules.line((x, top, x, bottom), fill=(145, 157, 174, 66 if k in (0, 4) else 39))
    label(image, "km/h", right, 213, 15, GRAY, 1, SCALE_FONT)
    label(image, "0", left, 348, 15, GRAY, .5, SCALE_FONT)
    return image


def words(text, size, height, color=WHITE, font="arialbi.ttf", width=220, align=0):
    image = Image.new("RGBA", (width, height))
    label(image, text, width - 2 if align else 1, height // 2, size, color, align, font)
    return image


def bars():
    off = strip(BAR_WIDTH, BAR_HEIGHT, BAR_COUNT, BAR_TILT, False)
    lit = strip(BAR_WIDTH, BAR_HEIGHT, BAR_COUNT, BAR_TILT, True)
    yield off
    for color in PALETTE:
        bar = Image.new("RGBA", lit.size)
        bar.putdata([(0, 0, 0, 0) if not a else
                     (*(c * (150 + r * 105 // 255) // 255 for c in color), a) for r, _, _, a in lit.getdata()])
        yield bar


class Atlas:
    def __init__(self):
        raw = background().tobytes()
        line = WIDTH * 4
        self.data = bytearray(b"".join(b"\0" + raw[i:i + line] for i in range(0, len(raw), line)))
        self.lines = [f"#define ROW_BYTES {line + 1}u", f"#define IMAGE_BYTES {len(self.data)}u"]

    def add(self, name, images):
        images = list(images)
        width, height = images[0].size
        self.lines.append(f"static const Tile {name} = {{{len(self.data)}, {width}, {height}}};")
        for image in images:
            assert image.size == (width, height)
            self.data.extend(image.tobytes())

    def save(self, folder, headers):
        stream = zlib.compress(self.data, 9)
        (folder / "art.bin").write_bytes(stream)
        png = header(WIDTH, HEIGHT)
        names = ("CHART_LEFT", "CHART_TOP", "CHART_RIGHT", "CHART_BOTTOM")
        lines = [
            "// SPDX-License-Identifier: GPL-3.0-only", "// generated acceleration tile locations",
            *self.lines, *(f"#define {key} {value}" for key, value in zip(names, CHART)),
            f"#define BAR_COUNT {BAR_COUNT}", f"#define BAR_TILT {BAR_TILT}",
            f"#define ART_BYTES {len(stream)}u", f"#define ATLAS_BYTES {len(self.data)}u",
            "extern const unsigned char acceleration_art[ART_BYTES];",
            "static const unsigned char png_header[33] = {",
            *("    " + ", ".join(map(str, png[i:i + 12])) + "," for i in range(0, len(png), 12)),
            "};",
        ]
        (headers / "acceleration_art.h").write_text("\n".join(lines) + "\n", encoding="ascii")


def generate(folder, headers):
    atlas = Atlas()
    for name, size in (("timer", (65, 77)), ("speed", (40, 47)), ("result", (23, 29))):
        atlas.add(name, (digit(i, size) for i in range(11)))
        if name != "speed":
            dot_end = size[1] - 4
            dot_size = 7 if name == "timer" else 4
            dot = Image.new("RGBA", (dot_size + 2, size[1]))
            ImageDraw.Draw(dot).polygon(((0, dot_end), (dot_size - 1, dot_end),
                                         (dot_size + 1, dot_end - dot_size), (2, dot_end - dot_size)), fill=WHITE)
            atlas.add(name + "_dot", [dot])
    atlas.add("seconds", [words("s", 24, 32, width=20)])
    atlas.add("titles", [words(t, 23, 30) for t in ("0–100 km/h", "100–200 km/h", "80–120 km/h", "Acceleration")])
    statuses = (
        ("Ready", BLUE), ("Running", BLUE), ("Done", GREEN), ("Aborted", RED),
        ("Aborted", ORANGE), ("Waiting", GRAY),
    )
    atlas.add("statuses", [words(t.upper(), 19, 26, color, width=105) for t, color in statuses])
    reasons = ("Launch from standstill", "Cross 80 or 100 km/h", "New best", "Sample gap", "Speed unavailable",
               "Speed out of range", "Slowing down", "No speed gain", "Time limit", "Crossings too close",
               "Hold at 0 km/h")
    atlas.add("details", [words(t, 17, 26, GRAY, SCALE_FONT) for t in reasons])
    atlas.add("track", bars())
    atlas.add("chart_title", [words(t, 16, 24, GRAY, width=190) for t in ("SPEED TRACE", "LAST SPEED TRACE")])
    atlas.add("speed_ticks", [words(str(v), 15, 20, GRAY, SCALE_FONT, 40, 1) for v in (0, 100, 80, 200, 120)])
    atlas.add("time_ticks", [words(f"{v} s", 15, 20, GRAY, SCALE_FONT, 52, 1) for v in TIME_SCALES])
    scales_ms = ", ".join(str(s * 1000) for s in TIME_SCALES)
    atlas.lines.append("static const unsigned time_scales_ms[] = {" + scales_ms + "};")
    atlas.lines.append("static const unsigned char trace_rgb[][3] = {")
    atlas.lines.extend("    {" + ", ".join(map(str, color)) + "}," for color in PALETTE)
    atlas.lines.append("};")
    atlas.save(folder, headers)
