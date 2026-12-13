# SPDX-License-Identifier: GPL-3.0-only
# build the installed image database and matching Classic model positions
import io
import struct
import zlib
import xml.etree.ElementTree as ET
from pathlib import Path

from PIL import Image, ImageDraw

from art import background, degrees, digit, strip, GRAY, NM_STEPS, RPM_LIMITS, scale_labels
import temperature


def header(width, height):
    ihdr = b"IHDR" + struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)
    return b"\x89PNG\r\n\x1a\n" + struct.pack(">I", 13) + ihdr + struct.pack(">I", zlib.crc32(ihdr))


def xy(x, y):
    return round(x * 1024 / 1100), round(y * 374 / 390)


def bars(count):
    size = w, h = xy(710, 40)
    tilt = xy(17, 0)[0]
    off, on = (strip(w, h, count, tilt, state) for state in (False, True))
    for level in range(count + 1):
        image = off.copy()
        for y in range(h):
            edge = round((w - tilt) * level / count + tilt * (1 - y / (h - 1)))
            edge = w if level == count else edge if level else 0
            image.paste(on.crop((0, y, edge, y + 1)), (0, y))
        yield image


def tracks(bands):
    size = w, height = xy(temperature.WIDTH, temperature.HEIGHT)
    off, on = (temperature.track(bands, active).resize(size, Image.Resampling.LANCZOS) for active in (False, True))
    samples = Image.new("RGB", (w, height*2 + 1), "white")
    samples.paste(off)
    samples.paste(on, (0, height))
    palette = samples.quantize(64)
    off, on = (image.convert("RGB").quantize(palette=palette, dither=Image.Dither.NONE) for image in (off, on))
    yield off
    for value in range(161):
        image = off.copy()
        edge = (w * value + 80) // 160
        image.paste(on.crop((0, 0, edge, height)), (0, 0))
        tip = ((w - 3) * value + 80) // 160
        ImageDraw.Draw(image).rectangle((tip, 0, tip + 2, height - 1), fill=palette.getpixel((0, height*2)))
        yield image


def labels(limits, rpm):
    size = xy(728, 22)
    for limit in limits:
        image = Image.new("RGBA", size, GRAY)
        image.putalpha(scale_labels(limit, rpm, size))
        yield image


class Panel:
    def __init__(self):
        self.tree = ET.parse(Path(__file__).resolve().parents[1] / "page/template.xml")
        self.images = {}

    def add(self, base, images):
        for index, image in enumerate(images, base):
            assert index not in self.images
            self.images[index] = image

    def place(self, model, image, x, y):
        models = self.tree.find(".//models")
        ET.SubElement(models, "imageIdModel", id=str(model), imageId=str(image))
        items = self.tree.find(".//components")
        widget = ET.SubElement(items, "image", id=str(100 + model), model=str(model))
        props = ET.SubElement(widget, "properties")
        w, h = self.images[image].size
        assert 0 <= x <= 1024 - w and 0 <= y <= 374 - h
        for key, value in ((1, "true"), (2, "false"), (3, "true"), (39, 0), (9, w), (10, h), (20, x+4), (21, y+8)):
            ET.SubElement(props, "property", id=str(key), value=str(value))

    def number(self, model, base, right, center, width, height, count):
        x, y = xy(right, center)
        size = w, h = xy(width, height)
        self.add(base, (digit(i, size) for i in range(12)))
        for i in range(count):
            self.place(model + i, base + (10 if i == 0 else 11), x - (i+1)*w, y - h//2)

    def temperatures(self):
        size = w, h = xy(50, 56)
        self.add(55040, (digit(i, size) for i in range(12)))
        for count in range(1, 4):
            unit = Image.new("RGBA", (2*w, h))
            unit.paste(degrees(size), ((count-1)*w//2, 0))
            self.add(55051 + count, [unit])
        for model, top, base, bands in ((43, 0, 55200, temperature.COOLANT), (49, 195, 55400, temperature.OIL)):
            x, y = xy(1000, top + 65)
            for i in range(5):
                self.place(model+i, 55050 if i == 2 else 55051, x - 3*w + i*w//2, y - h//2)
            self.place(model+5, 55052, x - w + xy(12, 0)[0], y - h//2)
            self.add(base, tracks(bands))
            self.place(57 + top//195, base, *xy(temperature.LEFT, top+125))

    def generate(self, target):
        image = background()
        temperature.scale(image, "COOLANT", 0, temperature.COOLANT)
        temperature.scale(image, "OIL", 195, temperature.OIL)
        self.add(55000, [image.resize((1024, 374), Image.Resampling.LANCZOS)])
        self.place(31, 55000, 0, 0)
        self.number(32, 55001, 315, 59, 63, 71, 4)
        self.number(36, 55013, 628, 80, 39, 44, 3)
        self.number(39, 55025, 198, 250, 45, 51, 4)
        self.temperatures()
        self.add(55100, bars(25))
        self.add(55130, bars(20))
        self.place(55, 55100, *xy(8, 115))
        self.place(56, 55130, *xy(8, 307))
        self.add(55160, labels(RPM_LIMITS, True))
        self.add(55164, labels(NM_STEPS, False))
        self.place(59, 55162, *xy(0, 159))
        self.place(60, 55165, *xy(0, 356))
        xml = ET.tostring(self.tree.getroot(), encoding="unicode").replace(" />", "/>")
        target.write_bytes(('<?xml version="1.0" encoding="UTF-8"?>\n' + xml + '\n').encode())
        for index, image in self.images.items():
            stream = io.BytesIO()
            image.save(stream, "PNG", optimize=True)
            yield index, stream.getvalue()
