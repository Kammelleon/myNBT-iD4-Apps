# SPDX-License-Identifier: GPL-3.0-only
# build the installed image database and matching Classic model positions
import io
import xml.etree.ElementTree as ET
from pathlib import Path

import bars
import timer
from art import background, captions, glyphs, NM_STEPS, RPM_LIMITS, scale_labels


class Panel:
    def __init__(self):
        self.tree = ET.parse(Path(__file__).resolve().parents[1] / "page/template.xml")
        self.images = {}
        self.items = self.tree.find(".//components")

    def add(self, base, images):
        for index, image in enumerate(images, base):
            assert index not in self.images
            self.images[index] = image

    def place(self, model, image, x, y):
        models = self.tree.find(".//models")
        ET.SubElement(models, "imageIdModel", id=str(model), imageId=str(image))
        widget = ET.SubElement(self.items, "image", id=str(100 + model), model=str(model))
        props = ET.SubElement(widget, "properties")
        w, h = self.images[image].size
        assert 0 <= x <= 1024 - w and 0 <= y <= 374 - h
        for key, value in ((1, "true"), (2, "false"), (3, "true"), (39, 0), (9, w), (10, h), (20, x+4), (21, y+8)):
            ET.SubElement(props, "property", id=str(key), value=str(value))

    def number(self, model, base, left, baseline, width, size, caption=None):
        self.add(base, glyphs(width, size))
        for i in range(4 if caption else 3):
            x = left + (i if caption else 2-i)*width
            self.place(model+i, base + (10 if i == 0 else 11), x, baseline-size+4)
        if caption:
            unit, text = caption
            self.add(base+12, captions(text, width))
            self.place(unit, base+12, left+width, baseline-21)

    def generate(self, target):
        self.add(55000, [background()])
        self.place(31, 55000, 0, 0)
        self.number(32, 55001, 18, 114, 56, 118, (49, "RPM"))
        self.number(36, 55017, 548, 117, 30, 64)
        self.number(39, 55029, 18, 280, 36, 76, (50, "NM"))
        self.number(43, 55045, 917, 73, 28, 60)
        for i in range(3):
            self.place(46+i, 55055 if i == 0 else 55056, 973-i*28, 203)
        self.add(55100, bars.rpm())
        self.add(55300, bars.torque())
        self.add(55200, bars.temperatures())
        self.place(51, 55100, 14, 136)
        self.place(52, 55300, 15, 302)
        self.place(53, 55200, 763, 90)
        self.place(54, 55200, 763, 276)
        self.add(55160, (scale_labels(limit, True) for limit in RPM_LIMITS))
        self.add(55164, (scale_labels(limit, False) for limit in NM_STEPS))
        self.place(55, 55162, 18, 177)
        self.place(56, 55165, 18, 331)
        self.items = self.tree.findall(".//components")[1]
        timer.generate(self)
        xml = ET.tostring(self.tree.getroot(), encoding="unicode").replace(" />", "/>")
        target.write_bytes(('<?xml version="1.0" encoding="UTF-8"?>\n' + xml + '\n').encode())
        for index, image in self.images.items():
            stream = io.BytesIO()
            image.save(stream, "PNG", optimize=True)
            yield index, stream.getvalue()
