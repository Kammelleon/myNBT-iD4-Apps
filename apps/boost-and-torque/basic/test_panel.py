# SPDX-License-Identifier: GPL-3.0-only
# check the ring frames and the native iDrive labels for both display widths
import io
from pathlib import Path
import sys
import xml.etree.ElementTree as ET
from zipfile import ZipFile

from PIL import Image

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from split_screen import HIDDEN
from layout_check import position

PAYLOAD = ROOT / "build/boost-and-torque/page/payload"


def main():
    tree = ET.parse(PAYLOAD / "BoostAndTorque.xml")
    page = tree.find(".//hmiState[@id='10']")
    assert page.get("text") == "Boost and Torque" and len(tree.findall(".//radiobutton")) == 3
    labels = {int(n.get("model")) for n in page.findall("components/label")}
    assert labels == {32, 34, *range(40, 52)}
    assert labels <= {int(n.get("id")) for n in tree.findall(".//raDataModel")}
    models = {int(m.get("id")): int(m.get("imageId")) for m in tree.findall(".//imageIdModel")}
    assert models == {31: 55000, 33: 55000, 35: 55100, 36: 55100}
    nodes = {int(n.get("model")): n for n in page.findall("components/image")}
    for model, left, size in ((31, 156, 316), (33, 576, 316), (35, 7, 262), (36, 265, 262)):
        node = nodes[model]
        full = model < 35
        assert position(node, "20", "0") == (left if full else HIDDEN)
        assert position(node, "20", "1") == (HIDDEN if full else left)
        for key in ("9", "10"):
            assert position(node, key, "0") == size
    with ZipFile(PAYLOAD / "BoostAndTorque_ALL_Images.zip") as db:
        assert len(db.namelist()) == 82
        for base, size in ((55000, 316), (55100, 262)):
            frames = {db.read(f"{base+i}.png") for i in range(41)}
            assert len(frames) == 41
            for data in frames:
                with Image.open(io.BytesIO(data)) as frame:
                    assert frame.mode == "P" and frame.size == (size, size)
                    assert frame.info["transparency"] == 0 and frame.getextrema()[1] < 64
    print("Both ring layouts passed")


if __name__ == "__main__":
    main()
