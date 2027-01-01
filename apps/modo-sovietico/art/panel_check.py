# SPDX-License-Identifier: GPL-3.0-only
# for the panels' tests: Basic, M Gauges and M Bars have the same models and sets of numbers; only their artwork differs
import io
from pathlib import Path
import sys
import xml.etree.ElementTree as ET
from zipfile import ZipFile

from PIL import Image

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from drawn_panel import (BARS, CEILINGS, COLUMNS, EXTREMES, HEAT, LARGE, MARKS, NOW, PANELS, RPM, SMALL, SMALL_RED,
                         STRIPS, TORQUE, VERDICTS)
from installed import sectors
from layout_check import check_places, position

BUILD, NAME = ROOT / "build/modo-sovietico", "ModoSovietico"
MINUS = "\u2212"
SIGNS = {"": (100, 123, 126, 156), MINUS: (110, 124, 136, 146), "+": (187, 197, 198, 208)}
FULL_ONLY = {32, *range(72, 81)}
SHARED = ((PANELS, 2), (COLUMNS, 2), (STRIPS, 4), (NOW, 49), (EXTREMES, 49), (LARGE, 247), (SMALL, 218),
          (SMALL_RED, 218), (BARS, 37), (MARKS, 102), (HEAT, 38), (RPM, 37), (VERDICTS, 3), (CEILINGS, 2))


# the same choice as ../drawn/compact.hpp makes
def number(model, base, text):
    if text in (MINUS, "n/a"):
        last, before = (121, 123) if text == MINUS else (122, 125)
    else:
        body = text.lstrip("+" + MINUS)
        single, sign, point, lead = SIGNS[text[:len(text) - len(body)]]
        whole, _, rest = body.partition(".")
        value = int(whole)
        if rest:
            last, before = int(rest), point + value
        elif value < 10:
            last, before = single + value, 123
        else:
            last, before = value % 100, lead + value // 100 if value > 99 else sign
    return {model: base + last, model + 1: base + before}


def pressure(model, base, text):
    whole, _, tenth = text.partition(".")
    if text == MINUS:
        last, before = 10, 11
    elif tenth:
        last, before = int(tenth), 12 + int(whole)
    else:
        last, before = int(whole) % 10, 27 + int(whole) // 10 if int(whole) > 9 else 11
    return {model: base + last, model + 1: base + before}


class Scene:
    def __init__(self, levels, torque):
        self.levels, self.torque = levels, torque

    # texts of the pressures, the comparisons, the temperatures and the performance values; lit steps in the same order
    def images(self, oil=(MINUS,) * 3, rows=((MINUS,) * 3,) * 3, heat=(MINUS,) * 3, power=(MINUS,) * 3, lit=0,
               bars=((0, 0),) * 3, warm=(0, 0, 0), speed=(0, 0), imperial=False, verdict=0, most=0, bad=()):
        shown = {31: PANELS + imperial, 32: COLUMNS + imperial, 33: STRIPS + 3 * imperial}
        shown |= sectors(34, self.levels, 8, lit)
        for i in range(3):
            model = 48 + 8 * i
            shown |= pressure(42 + 2 * i, EXTREMES if i else NOW, oil[i])
            for j, (base, text) in enumerate(zip((LARGE, SMALL, SMALL_RED if i in bad else SMALL), rows[i])):
                shown |= number(model + 2 * j, base, text)
            shown |= {model + 6: BARS + bars[i][0], model + 7: MARKS + bars[i][1]}
            shown |= number(72 + 3 * i, LARGE, heat[i]) | {74 + 3 * i: HEAT + warm[i]}
        for model, text in zip((81, 84, 86), power):
            shown |= number(model, LARGE, text)
        return shown | {83: RPM + speed[0], 88: self.torque + speed[1], 89: VERDICTS + verdict, 90: CEILINGS + most}


class PanelCheck(Scene):
    def __init__(self, folder, levels, torque=RPM):
        super().__init__(levels, torque)
        payload = BUILD / folder / "payload"
        archive = payload / (NAME + "_ALL_Images.zip")
        assert archive.stat().st_size < 900000
        with ZipFile(archive) as db:
            assert db.testzip() is None
            self.pictures = {int(Path(n).stem): Image.open(io.BytesIO(db.read(n))) for n in db.namelist()}
        sets = SHARED + ((levels, 64),) + (((TORQUE, 37),) if torque == TORQUE else ())
        assert set(self.pictures) == {base + i for base, count in sets for i in range(count)}
        assert all(picture.mode == "RGBA" for picture in self.pictures.values())
        self.check_description(ET.parse(payload / (NAME + ".xml")))
        self.check_sets()

    # an empty page is what the description installs; the temperatures make room for the split screen
    def check_description(self, tree):
        ids = [node.get("id") for node in tree.findall(".//*[@id]") if node.tag != "property"]
        assert len(set(ids)) == len(ids)
        models = {int(m.get("id")): int(m.get("imageId")) for m in tree.findall(".//imageIdModel")}
        assert models.pop(30) == 56892
        assert models == self.images() and len(models) == 60
        assert check_places(tree, models, self.pictures) == set(models) - FULL_ONLY
        self.nodes = tree.findall(".//image")
        assert [int(node.get("model")) for node in self.nodes[:3]] == [31, 32, 33]

    def check_sets(self):
        for base in (NOW, EXTREMES, LARGE, SMALL, SMALL_RED):
            blank = {11} if base in (NOW, EXTREMES) else {120, 123}
            group = [self.pictures[base + i] for i in range(dict(SHARED)[base])]
            assert {i for i, image in enumerate(group) if not image.getbbox()} == blank, base
            assert len({(image.size, image.tobytes()) for image in group}) == len(group), base
        for base in (PANELS, COLUMNS, STRIPS, BARS, MARKS, HEAT, self.torque, VERDICTS, CEILINGS):
            group = [self.pictures[base + i] for i in range(dict(SHARED).get(base, 37))]
            assert len({image.size for image in group}) == 1 and len({image.tobytes() for image in group}) == len(group)

    def preview(self, name, **scene):
        shown = self.images(**scene)
        for layout, label, width in (("0", "full", 1024), ("1", "split", 690)):
            page = Image.new("RGBA", (1024, 374), "black")
            for node in self.nodes:
                x, y = position(node, "20", layout), position(node, "21", layout)
                if x < 2000:
                    page.alpha_composite(self.pictures[shown[int(node.get("model"))]], (x - 4, y - 8))
            page.crop((0, 0, width, 374)).save(BUILD / f"{name}-{label}.png")

    def previews(self, name):
        self.preview(name, oil=("3.6", "1.8", "4.4"), lit=22,
                     rows=(("1.21", "1.25", MINUS + "0.04"), ("181", "190", MINUS + "9"), ("0.84", "0.83", "+0.01")),
                     bars=((22, 64), (33, 96), (11, 30)), heat=("42", "108", "96"), warm=(20, 23, 22),
                     power=("4600", "118", "480"), speed=(21, 25), verdict=1)
        self.preview(name + "-imperial", oil=("104", "36", "110"), lit=42, imperial=True, bad=(0, 2), verdict=2, most=1,
                     rows=(("18", "23", MINUS + "4.79"), ("7", "1180", "n/a"), ("1.13", "1.00", "+0.13")),
                     bars=((22, 79), (1, 101), (24, 51)), heat=("140", "392", MINUS + "4"), warm=(37, 37, 0),
                     power=("850", "249", MINUS + "737"), speed=(4, 0))
        print(len(self.pictures), "installed images verified")
