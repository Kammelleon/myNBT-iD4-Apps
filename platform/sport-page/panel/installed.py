# SPDX-License-Identifier: GPL-3.0-only
# for the tests of drawn panels: a built package, what an empty page shows and the page as it looks with given images
import io
from pathlib import Path
import xml.etree.ElementTree as ET
from zipfile import ZipFile

from PIL import Image

from layout_check import check_places, position

KINDS = {"0": 11, ".": 13, ":": 13, ">": 11}  # the blank of each kind of cell
GLYPHS = "0123456789- . :>"
TENTHS, CLOCK = "0.000", "00:00>"


# the images of an empty row of cells from the right, a value's with a dash in the first
def empty_row(model, base, kinds="0000", dash=True):
    images = {model + i: base + KINDS[kind] for i, kind in enumerate(kinds)}
    return images | ({model: base + 10} if dash else {})


# a text in the row, whose last character stands in the first model
def row(model, base, text, kinds="0000"):
    shown = empty_row(model, base, kinds, False)
    return shown | {model + i: base + GLYPHS.index(char) for i, char in enumerate(reversed(text))}


def sectors(model, base, count, lit=0, steps=6):
    return {model + i: base + (steps + 2) * i + min(max(lit - steps * i, 0), steps + 1) for i in range(count)}


class Installed:
    # empty: the image of each model on an empty page; ids: all installed; beside: the models beside the split screen
    def __init__(self, build, name, folder, empty, ids, beside):
        self.build, payload = build, build / folder / "payload"
        archive = payload / (name + "_ALL_Images.zip")
        assert archive.stat().st_size < 900000
        with ZipFile(archive) as db:
            assert db.testzip() is None
            self.images = {int(Path(n).stem): Image.open(io.BytesIO(db.read(n))) for n in db.namelist()}
        tree = ET.parse(payload / (name + ".xml"))
        nodes = [node.get("id") for node in tree.findall(".//*[@id]") if node.tag != "property"]
        assert len(set(nodes)) == len(nodes)
        models = {int(m.get("id")): int(m.get("imageId")) for m in tree.findall(".//imageIdModel")}
        assert models.pop(30) == 56892
        # the icons of further toolbar buttons are installed but are no part of the page
        for button in tree.findall(".//toolbarComponents/button"):
            if button.get("imageModel") != "30":
                ids = set(ids) | {models.pop(int(button.get("imageModel")))}
        assert set(self.images) == set(ids) and all(image.mode == "RGBA" for image in self.images.values())
        assert models == empty and len(models) <= 58
        assert check_places(tree, models, self.images) == beside
        self.nodes, self.empty = tree.findall(".//image"), empty

    # every image that a model may show has the size of the one it starts with
    def same_size(self, model, ids):
        assert len({self.images[index].size for index in [self.empty[model], *ids]}) == 1, model

    # each set of glyphs is complete, every glyph differs and both blanks are empty
    def check_glyphs(self, bases):
        for base in bases:
            digits = [self.images[base + i] for i in range(16)]
            assert len({(image.size, image.tobytes()) for image in digits}) == 16
            assert not digits[11].getbbox() and not digits[13].getbbox()
            assert len({image.size for image in [*digits[:12], digits[15]]}) == 1
            assert len({image.size for image in digits[12:15]}) == 1

    def preview(self, shown, name):
        for layout, label, width in (("0", "full", 1024), ("1", "split", 690)):
            page = Image.new("RGBA", (1024, 374), "black")
            for node in self.nodes:
                model = int(node.get("model"))
                image = self.images[(self.empty | shown)[model]]
                assert image.size == self.images[self.empty[model]].size, model
                x, y = position(node, "20", layout), position(node, "21", layout)
                if x < 2000:
                    page.alpha_composite(image, (x-4, y-8))
            page.crop((0, 0, width, 374)).save(self.build / f"{name}-{label}.png")
