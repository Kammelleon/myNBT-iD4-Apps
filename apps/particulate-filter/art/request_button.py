# SPDX-License-Identifier: GPL-3.0-only
# the button that asks for a regeneration, in the toolbar or in the Classic list, and its popups
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

import question_popups
from question_popups import element
import split_screen

# the button's raAction and its image, blue and then orange; BASE moves the popups' ids past the Classic page's words
BUTTON, ICON = 741, 55400
BASE = 700
FONT = Path(__file__).resolve().parents[3] / "platform/sport-page/panel/fonts/SairaCondensed-Bold.ttf"
BUTTON_TEXT = "Request regeneration"
POPUP_TEXTS = ("Request regeneration?", "The exhaust gets very hot.", "No garage or dry grass.",
               "Then drive for 30 minutes.", "Cancel", "Request", "Please wait.", "OK")
TEXTS = (BUTTON_TEXT, *POPUP_TEXTS)
FIRST_TEXT = 710  # the textIdModels, in the order of TEXTS
FILLED = 700, 701, 702  # the wait's title, the reason's title and the reason
SPOT = (104, 310), 380  # the Classic row: left edge, middle line and width


# a switch that says REGEN over a lamp: blue, and orange while the filter burns, drawn large and scaled down for smooth edges
def icon(edge=(30, 100, 210, 255), lamp=(127, 196, 245, 255), size=64, scale=8):
    image = Image.new("RGBA", (64 * scale, 64 * scale))
    draw = ImageDraw.Draw(image)
    box = lambda *edges: [v * scale for v in edges]
    draw.rounded_rectangle(box(1, 11, 63, 53), 8 * scale, (40, 42, 50, 255), edge, 3 * scale)
    draw.text(box(32, 28), "REGEN", (240, 240, 245, 255), ImageFont.truetype(str(FONT), 21 * scale), "mm")
    draw.rounded_rectangle(box(18, 42, 46, 46), 2 * scale, lamp)
    return image.resize((size, size), Image.LANCZOS)


def add_popups(tree):
    models = tree.find("pluginApp").find("models")
    for i in range(len(TEXTS)):
        element(models, "textIdModel", id=FIRST_TEXT + i, textId=3 + i, preinst="false")
    element(tree.find("pluginApp").find("actions"), "raAction", id=BUTTON)
    question_popups.add_popups(tree, [FIRST_TEXT + TEXTS.index(text) for text in POPUP_TEXTS], FILLED, BASE)


# the toolbar's second button, on the left of the dashboards
def add_toolbar(panel):
    panel.add(ICON, [icon(), icon((255, 112, 20, 255), (255, 160, 60, 255))])
    models = panel.tree.find("pluginApp").find("models")
    # the page updates it with its own models, so it follows the last of them
    model = 1 + max(int(m.get("id")) for m in models.findall("imageIdModel") if 200 <= int(m.get("id")) < BASE)
    element(models, "imageIdModel", id=model, imageId=ICON, preinst="false")
    element(panel.tree.find(".//toolbarComponents"), "button", action=BUTTON, id=102, imageModel=model)
    add_popups(panel.tree)


# iDrive draws the Classic button itself, below the list
def add_row(panel):
    (left, middle), width = SPOT
    button = element(panel.items, "button", id=102, action=BUTTON, textModel=FIRST_TEXT, text=BUTTON_TEXT)
    props = element(button, "properties")
    for key, value in ((1, "true"), (2, "true"), (3, "true"), (9, width), (10, 50)):
        element(props, "property", id=key, value=value)
    split_screen.position(props, 20, left + 4, left + 4)
    split_screen.position(props, 21, middle - 25 + 8, middle - 25 + 8)
    add_popups(panel.tree)
