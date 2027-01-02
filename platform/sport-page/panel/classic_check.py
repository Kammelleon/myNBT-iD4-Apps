# SPDX-License-Identifier: GPL-3.0-only
# verify the package of a Classic page and draw what it will look like. The words can only be drawn with the head unit's
# own font, which is no part of this project: NBT_FONT names a copy of common/font/Frutiger.ttf from a head unit.
import io
import os
from pathlib import Path
import xml.etree.ElementTree as ET
from zipfile import ZipFile

from PIL import Image, ImageDraw, ImageFont

from classic_gauge import SECTORS, STEPS
from classic_page import LEFT, LINE, MARGIN, RIGHT, RULE, WIDE
import split_screen

FIRST = 31  # the first model of a Classic page; its images come before its words
COLOURS = {"white": (252, 252, 252), "grey": (100, 100, 100), "orange": (210, 74, 0)}


# the images of the sectors at a level of a gauge whose scale is image base
def lit(level, base=55000):
    states = STEPS + 2
    return [base + 1 + sector * states + min(max(level - sector * STEPS, 0), states - 1) for sector in range(SECTORS)]


def spot(component, split):
    found = []
    for key in ("20", "21"):
        node = component.find(f"properties/property[@id='{key}']")
        beside = node.find("condition/assignments/assignment[@conditionValue='1']")
        found.append(int((beside if split and beside is not None else node).get("value")))
    return found[0] - 4, found[1] - 8


def size(component):
    return tuple(int(component.find(f"properties/property[@id='{key}']").get("value")) for key in ("9", "10"))


# a car may leave no MARGIN before a left-aligned word: also there it starts clear of the value before it
def check_units(components):
    for split in (False, True):
        labels = [(*spot(item, split), size(item)[0], item.find("properties/property[@id='17']").get("value"))
                  for item in components if item.tag == "label"]
        ends = [(x + width, y) for x, y, width, align in labels if align == str(RIGHT)]
        for x, y, _, align in labels:
            assert align != str(LEFT) or all(y != line or not -MARGIN <= x - end < 8 for end, line in ends), (x, y)


def check(payload, name, images, words):
    """images: the ids the archive must hold; words: how many the page has. Returns the page, its models and pictures"""
    tree = ET.parse(payload / (name + ".xml"))
    page = tree.find(".//hmiState[@id='10']")
    # iDrive draws a button by itself
    components = [c for c in page.find("components") if c.tag != "button"]
    assert page.find("properties/property[@id='24']").get("value") == WIDE and page.find("toolbarComponents") is None
    assert len(components) <= 60, len(components)
    # every word lies above every image
    tags = [component.tag for component in components]
    assert tags == sorted(tags, key=("image", "label").index) and tags.count("label") == words
    models = {node.get("id"): node for node in tree.find(".//models")}
    shown = [component.get("model") for component in components]
    assert sorted(map(int, shown)) == list(range(FIRST, FIRST + len(shown)))
    with ZipFile(payload / (name + "_ALL_Images.zip")) as db:
        pictures = {int(Path(entry).stem): Image.open(io.BytesIO(db.read(entry))) for entry in db.namelist()}
    assert set(pictures) == set(images) and all(picture.mode == "RGBA" for picture in pictures.values())
    for component in components:
        model = models[component.get("model")]
        width, height = size(component)
        if component.tag == "image" and model.get("preinst") != "true":
            assert pictures[int(model.get("imageId"))].size == (width, height)
        for split, limit in ((False, 1024), (True, split_screen.WIDTH)):
            x, y = spot(component, split)
            if x < split_screen.HIDDEN - MARGIN - 4 - width:
                assert -MARGIN <= x <= limit - 1 and -8 <= y <= 382 - height + LINE, (component.attrib, x, y)
    check_units(components)
    return page, models, pictures


# ids and texts: what the models show, from the first image to the last word
def preview(page, models, pictures, ids, texts, split):
    image = Image.new("RGBA", (split_screen.WIDTH if split else 1024, 390), (0, 0, 0, 255))
    draw, path = ImageDraw.Draw(image), os.environ.get("NBT_FONT")
    font = ImageFont.truetype(path, 36) if path else ImageFont.load_default(30)
    shown = [*ids, *texts]
    for component in (c for c in page.find("components") if c.tag != "button"):
        x, y = spot(component, split)
        width, height = size(component)
        number = shown[int(component.get("model")) - FIRST]
        if component.tag == "image":
            if number in pictures:
                image.alpha_composite(pictures[number], (max(0, x), max(0, y))) if x < image.width else None
            elif x < image.width:
                draw.line((x, y + RULE[2] // 2, x + width, y + RULE[2] // 2), (150, 150, 150))
            continue
        enabled = component.find("properties/property[@id='1']").get("value") == "true"
        orange = models[component.get("model")].get("modelType") == "Highlight"
        align = int(component.find("properties/property[@id='17']").get("value")) - 3
        left = x + MARGIN + (width - MARGIN) * align // 2
        draw.text((left, y + height // 2), number, font=font, anchor="lmr"[align] + "m",
                  fill=COLOURS["orange" if orange else "white" if enabled else "grey"])
    return image
