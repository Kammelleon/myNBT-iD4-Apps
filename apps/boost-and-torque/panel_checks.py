# SPDX-License-Identifier: GPL-3.0-only
# verify the installed image models in both layouts of the M styles
import io
from pathlib import Path
import xml.etree.ElementTree as ET
from zipfile import ZipFile

from PIL import Image
from layout_check import check_places, position
from split_screen import HIDDEN


def page_models(build, empty, full, split):
    folder = Path(__file__).resolve().parents[2] / "build/boost-and-torque" / build
    payload = folder / "payload"
    archive = payload / "BoostAndTorque_ALL_Images.zip"
    assert archive.stat().st_size < 900000
    with ZipFile(archive) as db:
        assert db.testzip() is None
        images = {int(Path(n).stem): Image.open(io.BytesIO(db.read(n))) for n in db.namelist()}
        assert len(images) == len(db.namelist()) and all(im.mode == "RGBA" for im in images.values())
    tree = ET.parse(payload / "BoostAndTorque.xml")
    ids = [node.get("id") for node in tree.findall(".//*[@id]") if node.tag != "property"]
    assert len(set(ids)) == len(ids)
    assert len(tree.findall(".//radiobutton")) == 3
    page = tree.find(".//hmiState[@id='10']")
    assert page.get("text") == "Boost and Torque" and not page.findall("components/label")
    assert [b.get("action") for b in page.findall("optionComponents/button")] == ["901"]
    nodes = {int(n.get("model")): n for n in page.findall("components/image")}
    assert len(nodes) == len(empty) <= 60 and list(nodes)[:2] == [31, 32]
    models = {int(m.get("id")): int(m.get("imageId")) for m in tree.findall(".//imageIdModel")}
    assert models == empty and check_places(tree, models, images) == split
    for model, node in nodes.items():
        assert (position(node, "20", "0") != HIDDEN) == (model in full)
        x = position(node, "20", "1")
        assert x == HIDDEN or x + images[models[model]].width <= 520
    return folder, nodes, images
