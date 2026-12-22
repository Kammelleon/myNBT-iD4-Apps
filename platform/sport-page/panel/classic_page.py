# SPDX-License-Identifier: GPL-3.0-only
# a page that looks built in: the knob beside it instead of a toolbar, and every word drawn by iDrive in its own font.
# iDrive gives a page's text one size, 36 pixels, in white, in grey when it is disabled, or in its highlight orange.
import math
import xml.etree.ElementTree as ET

from PIL import Image

from classic_gauge import CENTER, SECTORS, START, STEPS, SWEEP, Gauge
import split_screen
from sport_panel import Panel

LEFT, MIDDLE, RIGHT = 3, 4, 5  # alignment, centred between top and bottom
LINE = 50  # the height iDrive gives a line of text
MARGIN = 16  # and what it leaves free left of it
RULE = 63533, 353, 8  # the thin line between the entries of the main menu, a picture of the head unit
AWAY = (split_screen.HIDDEN, 0)
WIDE = "3"  # property 24 of a page: over the whole width, without the menu it came from


def element(parent, tag, **attrs):
    return ET.SubElement(parent, tag, {key: str(value) for key, value in attrs.items()})


class ClassicPage(Panel):
    def __init__(self, template):
        super().__init__(template)
        state = self.tree.find(".//toolbarHmiState")
        if state is None:
            state = self.tree.find(".//hmiState")
        else:
            state.tag = "hmiState"
            state.remove(state.find("toolbarComponents"))
        state.find("properties/property[@id='24']").set("value", WIDE)
        self.words = []

    # the images of a gauge: its scale at base, then the states classic.hpp chooses from
    def add_gauge(self, base, scale):
        self.base, self.scale, self.shape = base, scale, Gauge(scale)
        self.add(base, [self.shape.scale(), *self.shape.states(), self.shape.resting()])

    # spots: the middle of the gauge in full and beside the split screen
    def gauge(self, model, sectors, spots):
        for self.split, (x, y) in enumerate(spots):
            left, top = (round(at - CENTER * self.scale) for at in (x, y))
            self.place(model, self.base, left, top)
            for sector in range(SECTORS):
                dx, dy, _, _ = self.shape.box(sector)
                self.place(sectors + sector, self.base + 1 + sector * (STEPS + 2), left + dx, top + dy)
        self.split = False

    # five numbers along the scale, the reading in the middle and its unit below
    def readings(self, numbers, value, unit, spots, below=60, width=100):
        for i in range(5):
            angle, radius = math.radians(START - SWEEP * i / 4), (63, 69, 72, 69, 63)[i]
            self.word(numbers + i, *((x + round(radius * math.cos(angle)), y - round(radius * math.sin(angle)))
                                     for x, y in spots), MIDDLE, 90, colour="grey")
        self.word(value, *spots, MIDDLE, 120)
        self.word(unit, *((x, y + below) for x, y in spots), MIDDLE, width, colour="grey")

    # one word: its middle line y and, by alignment, the left end, the middle or the right end of it, in full and beside
    # the split screen; None keeps it off that layout. colour: white, grey or orange
    def word(self, model, full, split, align=LEFT, width=200, colour="white"):
        def corner(spot):
            if spot is None:
                return AWAY
            x, y = spot
            return x - MARGIN - {LEFT: 0, MIDDLE: width // 2, RIGHT: width}[align], y - LINE // 2
        self.words.append((model, corner(full), corner(split), align, width + MARGIN, colour))

    def rule(self, model, full, split):
        image, width, height = RULE
        self.images[image] = Image.new("RGBA", (width, height))
        for self.split, spot in ((False, full), (True, split)):
            if spot:
                self.place(model, image, *spot)
        self.split = False
        del self.images[image]
        self.tree.find(f".//imageIdModel[@id='{model}']").set("preinst", "true")

    # the words come after the images, so they lie on them
    def widgets(self):
        super().widgets()
        models = self.tree.find(".//models")
        for model, full, split, align, width, colour in self.words:
            element(models, "raDataModel", id=model, **({"modelType": "Highlight"} if colour == "orange" else {}))
            props = element(element(self.items, "label", id=100 + model, model=model, text=""), "properties")
            for key, value in ((1, str(colour != "grey").lower()), (2, "false"), (9, width), (10, LINE), (17, align)):
                element(props, "property", id=key, value=value)
            split_screen.position(props, 20, full[0] + 4, split[0] + 4)
            split_screen.position(props, 21, full[1] + 8, split[1] + 8)
