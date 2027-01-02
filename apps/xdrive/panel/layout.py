# SPDX-License-Identifier: GPL-3.0-only
# the NBT's own F10 render with the driven axles lit, beside iDrive's own label and radio buttons
from pathlib import Path
import xml.etree.ElementTree as ET

from PIL import Image

from driveline import CARS, SIZE, lights
import question_popups
import split_screen
from sport_panel import Panel as SportPanel

RENDER = 58876  # F10 saloon x-ray render in the head unit's images-vehicle.db, shown from there
# texts after the menu entry and title; the units settings start at 90
# the question, its lines and buttons, the wait and the reason's button
POPUP_TEXTS = ("Switch xDrive off?", "Stability control may be", "reduced and a warning", "may appear.",
               "Cancel", "Switch off", "Please wait.", "OK")
TEXTS = ("xDrive", "On", "Off", *POPUP_TEXTS)
# models the page fills: the wait's title, the reason's title and the reason
FILLED = 223, 224, 225
COLUMN, LINE = (400, 200), (800, 580)
# in full and in split screen
CAR = (420, 31), (20, 50)
AWAY = (split_screen.HIDDEN, 16)
# tag, model, fixed text, whether it stands out, its full and split screen spot and width;
# the drive and the line at the bottom are disabled labels, which iDrive draws grey. Beside the split screen a short
# word next to the title takes their place, clear of the car
NATIVE = (("label", 250, "xDrive", True, (24, 16), (0, 16), COLUMN),
          ("separator", 260, None, True, (24, 62), (0, 62), COLUMN),
          ("radiobutton", 230, "On", True, (24, 70), (0, 70), COLUMN),
          ("radiobutton", 231, "Off", True, (24, 120), (0, 120), COLUMN),
          ("label", 220, None, False, (24, 196), AWAY, COLUMN),
          ("label", 221, None, False, (24, 316), AWAY, LINE),
          ("label", 222, None, True, AWAY, (130, 16), (240, 240)))
# the page's handlers for a press on each radio button
PRESSES, HEIGHT = {230: 40, 231: 41}, 50


def element(parent, tag, **attrs):
    return ET.SubElement(parent, tag, {key: str(value) for key, value in attrs.items()})


class Panel(SportPanel):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    # an image of the head unit itself: shown from its own database, never packed with the page
    def native(self, model, image, places):
        self.images[image] = Image.new("RGBA", SIZE)
        layout = self.split
        for self.split, (x, y) in zip((False, True), places):
            self.place(model, image, x, y)
        self.split = layout
        del self.images[image]
        self.tree.find(f".//imageIdModel[@id='{model}']").set("preinst", "true")

    # iDrive draws these in its own font; the knob moves between the two radio buttons, as in its own menus
    def controls(self):
        models = self.tree.find(".//models")
        for i, text in enumerate(TEXTS):
            element(models, "textIdModel", id=250 + i, textId=3 + i, preinst="false")
        actions = self.tree.find(".//actions")
        for action in PRESSES.values():
            element(actions, "raAction", id=action)
        for tag, model, text, bright, full, split, width in NATIVE:
            if tag == "separator":
                widget = element(self.items, tag, id=model + 300)
            else:
                if text is None:
                    element(models, "raDataModel", id=model)
                elif tag == "radiobutton":
                    element(models, "raBoolModel", id=model)
                attrs = {"text": text or ""}
                if model in PRESSES:
                    attrs = {"action": PRESSES[model], "textModel": 250 + TEXTS.index(text), "text": text}
                widget = element(self.items, tag, id=model + 300, model=model, **attrs)
            props = element(widget, "properties")
            height = 2 if tag == "separator" else HEIGHT
            pressable = str(model in PRESSES).lower()
            for key, value in ((1, str(bright).lower()), (2, pressable), (3, "true"), (10, height)):
                element(props, "property", id=key, value=value)
            split_screen.position(props, 9, *width)
            split_screen.position(props, 20, full[0] + 4, split[0] + 4)
            split_screen.position(props, 21, full[1] + 8, split[1] + 8)

    def generate(self, target):
        for index, car in enumerate(CARS):
            self.add(55000 + 3 * index, lights(car))
        # the render first so the light lies over it
        self.native(240, RENDER, CAR)
        self.place(200, 55000, *CAR[0])
        self.split = True
        self.place(200, 55000, *CAR[1])
        self.split = False
        return self.save(target)

    def widgets(self):
        super().widgets()
        self.controls()
        question_popups.add_popups(self.tree, [250 + TEXTS.index(text) for text in POPUP_TEXTS], FILLED)
