# SPDX-License-Identifier: GPL-3.0-only
# verify installed images, blade states and positions against the page's blank and sample models
import io
from pathlib import Path
import sys
import xml.etree.ElementTree as ET
from zipfile import ZipFile

from PIL import Image

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from band import Band
from dial import BLADES
from layout_check import check_places, position
from slanted import FINE, m_color

BUILD = ROOT / "build/acceleration-timer"
PAYLOAD = BUILD / "page-bars/payload"
STATES = BLADES + 2
FIRST = 200
SPLIT = {201, 202, 204, *range(213, 228)}
EMPTY = (
    55600, 55601, 55604, 55610, 55616, 55622, 55630, 55638, 55646, 55654, 55662, 55670, 55678,
    55686, 55694, 55702, 55710, 55718, 55726, 55734, 55742, 55750, 55761, 55762, 55772, 55783, 55784, 55784,
    55796, 55796, 55796, 55807, 55819, 55819, 55819, 55830,
    55796, 55796, 55796, 55807, 55819, 55819, 55819, 55830,
    55796, 55796, 55796, 55807, 55819, 55819, 55819, 55830)
SAMPLE = (
    55600, 55601, 55605, 55611, 55617, 55629, 55637, 55645, 55653, 55661, 55669, 55677, 55684,
    55693, 55701, 55709, 55717, 55725, 55733, 55741, 55748, 55751, 55750, 55772, 55762, 55773, 55773, 55775,
    55790, 55796, 55796, 55797, 55813, 55819, 55819, 55820,
    55785, 55786, 55796, 55797, 55808, 55809, 55819, 55820,
    55788, 55796, 55796, 55797, 55811, 55819, 55819, 55820)


def check_bar(images, nodes, bar, model, base, left, top, layouts):
    for sector in range(bar.sectors):
        x0 = bar.box(sector)[0]
        for layout in layouts:
            assert position(nodes[model+sector], "20", layout) == left + x0 + 4
            assert position(nodes[model+sector], "21", layout) == top + 8
        frames = [images[base + sector*STATES + i] for i in range(STATES)]
        assert len({im.size for im in frames}) == 1 and frames[0].getbbox() is None
        for state, frame in enumerate(frames):
            for i in range(BLADES):
                index = sector*BLADES+i
                x = round(sum(p[0] for p in bar.blade(index)) / (4*FINE)) - x0
                r, g, b, a = frame.getpixel((x, bar.height//2))
                if i >= state:
                    assert a == 0
                elif i+1 == state:
                    assert min(r, g, b) > 225 and a > 240
                else:
                    color = m_color(index / (bar.count-1))
                    assert a > 240 and max(abs(p-q) for p, q in zip((r, g, b), color)) < 48


def preview(images, nodes, layout, width):
    page = Image.new("RGBA", (width, 374), "black")
    for model, node in nodes.items():
        x, y = position(node, "20", layout), position(node, "21", layout)
        image = images[SAMPLE[model-FIRST]]
        assert image.size == images[EMPTY[model-FIRST]].size
        if x < 2000:
            page.alpha_composite(image, (x-4, y-8))
    return page


def main():
    archive = PAYLOAD / "AccelerationTimer_ALL_Images.zip"
    assert archive.stat().st_size < 900000
    with ZipFile(archive) as db:
        assert db.testzip() is None
        images = {int(Path(n).stem): Image.open(io.BytesIO(db.read(n))) for n in db.namelist()}
    assert all(im.mode == "RGBA" for im in images.values())
    tree = ET.parse(PAYLOAD / "AccelerationTimer.xml")
    ids = [node.get("id") for node in tree.findall(".//*[@id]") if node.tag != "property"]
    assert len(set(ids)) == len(ids)
    models = {int(m.get("id")): int(m.get("imageId")) for m in tree.findall(".//imageIdModel")}
    assert models.pop(30) == 56892 and models == dict(enumerate(EMPTY, FIRST))
    assert len(models) == len(SAMPLE) < 58
    assert check_places(tree, models, images) == SPLIT
    nodes = {int(node.get("model")): node for node in tree.findall(".//image")}
    assert list(nodes)[:2] == [FIRST, FIRST+1]
    check_bar(images, nodes, Band(1010, 34), 205, 55622, 4, 252, "0")
    check_bar(images, nodes, Band(676, 34), 213, 55686, 4, 252, "1")
    for start in (55604, 55610, 55616):
        group = [images[start+i] for i in range(6)]
        assert len({im.size for im in group}) == 1 and len({im.tobytes() for im in group}) == 6
    for i in range(2):
        assert images[55600+i].size == images[55602+i].size
    preview(images, nodes, "0", 1024).save(BUILD / "bars-full.png")
    preview(images, nodes, "1", 690).save(BUILD / "bars-split.png")
    print(len(images), "installed images verified for", len(models), "components")


if __name__ == "__main__":
    main()
