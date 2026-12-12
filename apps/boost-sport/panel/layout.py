# SPDX-License-Identifier: GPL-3.0-only
# pack the Sport background and reusable tiles with their pixel bounds
import struct
import zlib

from PIL import Image

from art import background, degrees, digit, strip, GRAY, NM_STEPS, RPM_LIMITS, scale_labels
import temperature


def header(width, height):
    ihdr = b"IHDR" + struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)
    return b"\x89PNG\r\n\x1a\n" + struct.pack(">I", 13) + ihdr + struct.pack(">I", zlib.crc32(ihdr))


class Canvas:
    def __init__(self, width, height):
        self.size = width, height
        self.tiles = {}
        self.slots = []
        self.line = width * 4
        image = background()
        temperature.scale(image, "COOLANT", 0, temperature.COOLANT)
        temperature.scale(image, "OIL", 195, temperature.OIL)
        raw = image.resize(self.size, Image.Resampling.LANCZOS).tobytes()
        self.pixels = bytearray(b"".join(b"\0" + raw[i:i + self.line] for i in range(0, len(raw), self.line)))
        self.frame_size = len(self.pixels)

    def xy(self, x, y):
        return round(x * self.size[0] / 1100), round(y * self.size[1] / 390)

    def add(self, name, pos, size, count, key, images):
        if key not in self.tiles:
            self.tiles[key] = len(self.pixels)
            for image in images:
                assert image.size == size
                assert image.mode == ("L" if name.endswith("_scale") else "RGBA")
                self.pixels.extend(image.tobytes())
        x, y = pos
        w, h = size
        cells = 1 if name.endswith("_bar") else count
        if x < 0 or y < 0 or x + w * cells > self.size[0] or y + h > self.size[1]:
            raise ValueError(f"{name} outside the canvas")
        fields = self.tiles[key], x, y, w, h, count
        self.slots.append(f"static const Slot {name} = {{{', '.join(map(str, fields))}}};")

    def number(self, name, right, center, width, height, count):
        x, y = self.xy(right, center)
        size = w, h = self.xy(width, height)
        self.add(name + "_slot", (x - w * count, y - h // 2), size, count, size, (digit(i, size) for i in range(12)))

    def bar(self, name, y, height, count, tilt):
        size = self.xy(710, height)
        slant = self.xy(tilt, 0)[0]
        images = (strip(*size, count, slant, state) for state in (False, True))
        self.add(name, self.xy(8, y), size, slant, name, images)

    def scale(self, name, y, limits, default):
        size = self.xy(728, 22)
        masks = (scale_labels(limit, name == "rpm", size) for limit in limits)
        self.add(name + "_scale", self.xy(0, y), size, 1, name, masks)
        values = ", ".join(map(str, limits))
        self.slots.append(f"static const unsigned {name}_limits[] = {{{values}}};")
        self.slots.append(f"#define {name.upper()}_DEFAULT_INDEX {tuple(limits).index(default)}")

    def save(self, folder):
        stream = zlib.compress(self.pixels, 9)
        (folder / "art.bin").write_bytes(stream)
        png = header(*self.size)
        lines = [
            "// SPDX-License-Identifier: GPL-3.0-only",
            "// generated Sport layout",
            f"#define MAX_TEMP_C {temperature.MAX_C}",
            f"static const unsigned char scale_rgb[3] = {{{GRAY[0]}, {GRAY[1]}, {GRAY[2]}}};",
            f"#define ROW_BYTES {self.line + 1}u",
            f"#define IMAGE_BYTES {self.frame_size}u",
            f"#define PIXEL_BYTES {len(self.pixels)}u",
            f"#define ART_BYTES {len(stream)}u",
            "extern const unsigned char sport_panel_art[ART_BYTES];",
            "static const unsigned char png_header[33] = {",
            *("    " + ", ".join(map(str, png[i:i + 12])) + "," for i in range(0, len(png), 12)),
            "};", *self.slots,
        ]
        dest = folder / "apps/boost-sport/panel"
        dest.mkdir(exist_ok=True, parents=True)
        (dest / "layout.h").write_text("\n".join(lines) + "\n", encoding="ascii")


def generate(folder, width, height):
    if not (440 <= width <= 1280 and 156 <= height <= 480):
        raise ValueError("supported width 440..1280 px, height 156..480 px")
    canvas = Canvas(width, height)
    canvas.number("rpm", 315, 59, 63, 71, 4)
    canvas.number("speed", 628, 80, 39, 44, 3)
    canvas.number("torque", 198, 250, 45, 51, 4)
    temperature.readings(canvas)
    size = canvas.xy(50, 56)
    canvas.add("degrees_slot", canvas.xy(12, 0), size, 1, "degrees", [degrees(size)])
    canvas.bar("rpm_bar", 115, 40, 25, 17)
    canvas.bar("torque_bar", 307, 40, 20, 17)
    canvas.scale("rpm", 159, RPM_LIMITS, 8000)
    canvas.scale("nm", 356, NM_STEPS, 600)
    canvas.save(folder)
