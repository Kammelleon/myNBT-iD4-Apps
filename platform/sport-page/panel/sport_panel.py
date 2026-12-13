# SPDX-License-Identifier: GPL-3.0-only
# an installed image database and the matching Classic model positions of a Sport page
import io
import xml.etree.ElementTree as ET

from draw import captions, glyphs


class Panel:
    def __init__(self, template):
        self.tree = ET.parse(template)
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

    # writes the description to target and yields each installed image as PNG bytes
    def save(self, target):
        xml = ET.tostring(self.tree.getroot(), encoding="unicode").replace(" />", "/>")
        target.write_bytes(('<?xml version="1.0" encoding="UTF-8"?>\n' + xml + '\n').encode())
        for index, image in self.images.items():
            stream = io.BytesIO()
            image.save(stream, "PNG", optimize=True)
            yield index, stream.getvalue()
