# SPDX-License-Identifier: GPL-3.0-only
# the NBT's own F11 render with the driven axles lit, the xDrive function and front axle torque
from pathlib import Path

from PIL import Image, ImageDraw

from draw import font, label, WHITE, GRAY, LIGHT
from driveline import SIZE, lights
from sport_panel import Panel as SportPanel

RENDER = 59414  # F11 Touring x-ray render in the head unit's images-vehicle.db, shown from there
DIM = "#6f7883"
HEADLINES = ("No xDrive data.", "All-wheel drive.", "Rear-wheel drive.", "Not supported in this car.")
COLUMN = 226  # beside the car in split screen


def column(unit):
    image = Image.new("RGBA", (COLUMN, 340))
    label(image, "XDRIVE", 0, 96, 20, 2, GRAY)
    label(image, "FRONT AXLE TORQUE", 0, 246, 20, 2, GRAY)
    label(image, unit, 178, 318, 30 if unit == "Nm" else 26, 0, LIGHT)
    return image


def headlines():
    face = font(36)
    for text in HEADLINES:
        image = Image.new("RGBA", (420, 48))
        assert face.getlength(text) < 420
        ImageDraw.Draw(image).text((0, 38), text, WHITE, font=face, anchor="ls")
        yield image


def row(text, chosen):
    image = Image.new("RGBA", (COLUMN, 48))
    draw = ImageDraw.Draw(image)
    draw.ellipse((2, 13, 24, 35), outline=WHITE if chosen else DIM, width=2)
    if chosen:
        draw.ellipse((8, 19, 18, 29), LIGHT)
    draw.text((40, 36), text, WHITE if chosen else DIM, font=font(32), anchor="ls")
    return image


def digits():
    face = font(64, "Bold")
    for char in "0123456789− ":
        image = Image.new("RGBA", (34, 64))
        ImageDraw.Draw(image).text((17, 60), char, WHITE, font=face, anchor="ms")
        yield image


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

    def generate(self, target):
        self.add(55000, [column("Nm"), column("lb-ft")])
        self.add(55002, headlines())
        self.add(55006, [row("On", False), row("On", True), row("Off", False), row("Off", True)])
        self.add(55010, lights())
        self.add(55013, digits())
        # full layout first, then split screen; the render first so the light lies over it
        for self.split, left, car in ((False, 40, 450), (True, 10, 136)):
            if not self.split:
                self.native(240, RENDER, ((car, 31), (136, 31)))
            self.place(200, 55000, left, 20)
            self.place(201, 55002, left, 20)
            self.place(202, 55006, left, 128)
            self.place(203, 55008, left, 180)
            self.place(204, 55010, car, 31)
            # dashes until the first reading, as the page draws them
            for i in range(5):
                self.place(205+i, 55024 if i < 2 else 55023, left + i*34, 278)
        self.split = False
        return self.save(target)
