# SPDX-License-Identifier: GPL-3.0-only
# verify both layouts and compose a preview from installed PNGs and sample bytes
import io
from pathlib import Path
import sys
import xml.etree.ElementTree as ET
from zipfile import ZipFile

from PIL import Image, ImageChops

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from layout_check import check_places, position
import split_screen

sys.path.insert(0, str(Path(__file__).resolve().parent))
from layout import CAR, CARS, TEXTS
import popups

PAYLOAD = ROOT / "build/xdrive/page/payload"


def check():
    archive = PAYLOAD / "XDrive_ALL_Images.zip"
    assert archive.stat().st_size < 2000000
    with ZipFile(archive) as db:
        assert len(db.namelist()) == 3 * len(CARS) and db.testzip() is None
        images = {int(Path(n).stem): Image.open(io.BytesIO(db.read(n))).convert("RGBA") for n in db.namelist()}
    assert set(images) == set(range(55000, 55000 + 3 * len(CARS)))
    assert all(images[55000 + i].size == (554, CARS[i // 3]["height"]) for i in range(3 * len(CARS)))
    assert images[55000].getbbox() is None
    # the front light adds to the rear one
    rear, both = (images[i].getchannel("A") for i in (55001, 55002))
    assert rear.getbbox() and both.histogram() != rear.histogram() and ImageChops.subtract(rear, both).getbbox() is None
    tree = ET.parse(PAYLOAD / "XDrive.xml")
    nodes = tree.findall(".//*[@id]")
    ids = [node.get("id") for node in nodes if node.tag != "property"]
    assert len(ids) == len(set(ids))
    models = {int(m.get("id")): int(m.get("imageId")) for m in tree.findall(".//imageIdModel")}
    assert models.pop(240) == 58876 and models == {200: 55000}
    # the car comes from the head unit, so it is the one model looked up outside the page's images
    assert [m.get("id") for m in tree.findall(".//imageIdModel[@preinst='true']")] == ["240"]
    images[58876] = Image.new("RGBA", (554, 312))
    assert check_places(tree, {200: 55000, 240: 58876}, images) == {200, 240}
    order = [int(node.get("model")) for node in tree.findall(".//image")]
    assert order == [240, 200]
    components = tree.find(".//hmiState[@id='10']/components")
    native = [(c.tag, c.get("model")) for c in components if c.tag != "image"]
    # xDrive over iDrive's own separator with On and Off on top, the drive below in grey
    assert native == [("label", "250"), ("separator", None), ("radiobutton", "230"), ("radiobutton", "231"),
                      ("label", "220"), ("label", "221"), ("label", "222")]
    assert {m.get("id") for m in tree.findall(".//raDataModel")} >= {"220", "221", "222"}
    assert {m.get("id") for m in tree.findall(".//raBoolModel")} >= {"230", "231"}
    texts = {m.get("id"): m.get("textId") for m in tree.findall(".//textIdModel")}
    assert [texts[str(250 + i)] for i in range(3)] == ["3", "4", "5"]
    for node in components:
        if node.tag != "image":
            props = {p.get("id"): p.get("value") for p in node.find("properties").findall("property")}
            assert props["1"] == str(node.get("model") not in ("220", "221")).lower() and props["10"] in ("2", "50")
            assert props["2"] == str(node.tag == "radiobutton").lower() and props["3"] == "true"
            # the two grey labels show only in the full layout, the short word only beside the split screen
            places = [position(node, "20", layout) - 4 for layout in "01"]
            away = [i == ("0" if node.get("model") == "222" else "1") for i in "01"] if node.tag == "label" else []
            assert [x == split_screen.HIDDEN for x in places] == (away if node.get("model") != "250" and away else [False] * 2)
            for layout, right in (("0", 1024), ("1", split_screen.WIDTH)):
                if places[int(layout)] == split_screen.HIDDEN:
                    continue
                assert 4 <= position(node, "20", layout) <= right + 4 - position(node, "9", layout)
    # a state with a toolbar would keep the knob away from the buttons
    assert not tree.findall(".//toolbarHmiState")
    # On and Off reach the page, each through its own action
    pressed = [r.get("action") for r in components.findall("radiobutton")]
    assert pressed == ["40", "41"] and {a.get("id") for a in tree.findall(".//raAction")} >= set(pressed)
    check_popups(tree, texts)
    return tree, images


# the question, the wait and the reason: grey lines, then the buttons, and the knob on Cancel first
def check_popups(tree, texts):
    text = {str(250 + i): TEXTS[int(texts[str(250 + i)]) - 3] for i in range(len(TEXTS))}
    states = tree.findall(".//popupHmiState")[:3]
    assert [s.get("id") for s in states] == ["53", "54", "55"]
    assert [(e.get("id"), e.get("target")) for e in tree.findall(".//popupEvent")][:3] == [
        ("50", "53"), ("51", "54"), ("52", "55")]
    shown = [[text.get(c.get("model"), c.get("model")) for c in s.find("components")] for s in states]
    assert shown == [["Stability control may be", "reduced and a warning", "may appear.", "Cancel", "Switch off"],
                     ["Please wait."], ["225", "OK"]]
    assert [text.get(s.get("textModel"), s.get("textModel")) for s in states] == ["Switch xDrive off?", "223", "224"]
    for label in (c for s in states for c in s.find("components") if c.tag == "label"):
        assert {p.get("id"): p.get("value") for p in label.iter("property")} == {"1": "false", "2": "false"}
    buttons = [(c.get("action"), c.get("id")) for s in states for c in s.find("components") if c.tag == "button"]
    assert [action for action, _ in buttons] == ["42", "43", "44"]
    assert tree.find(".//focusEvent[@id='56']").get("target") == buttons[0][1]
    # a longer line is cut beside the split screen
    assert all(len(line) <= 27 for line in popups.TEXTS)


# the page's own light only: the car and the texts come from the head unit
def preview(images, light, split=False):
    screen = Image.new("RGBA", (split_screen.WIDTH if split else 1024, 374), "#070b10")
    screen.alpha_composite(images[light], CAR[split])
    return screen.convert("RGB")


if __name__ == "__main__":
    tree, images = check()
    if "--preview" in sys.argv:
        preview(images, 55002).save(ROOT / "docs/images/xdrive.png")
        preview(images, 55001, True).save(ROOT / "build/xdrive/split.png")
    print("xDrive full and split layouts, native controls and 3 installed images verified")
