# SPDX-License-Identifier: GPL-3.0-only
# native status tiles and small hexadecimal glyphs for full and split screen
from pathlib import Path

from PIL import Image, ImageDraw

from draw import font, label, WHITE, LIGHT, GRAY, RED
from driveline import driveline
from sport_panel import Panel as SportPanel

AMBER = "#ffb65b"
TILES = (
    ("Reading", "Waiting for control units", GRAY),
    ("No data", "Missing or stale readings", GRAY),
    ("Unknown", "Unrecognized control units", AMBER),
    ("ON", "Torque control requested", LIGHT),
    ("OFF", "Front torque unverified", AMBER),
    ("OFF", "E8   /   Axle state unknown", AMBER),
    ("Standby", "No torque request", GRAY),
    ("Fallback", "Backup control reported", RED),
    ("Unknown", "Check status bytes", AMBER),
)
FIELDS = ((522, 91, 6), (522, 164, 6), (522, 237, 6), (62, 262, 2), (159, 262, 2), (256, 262, 2))


def tile(title, message, color):
    image = Image.new("RGBA", (672, 374))
    draw = ImageDraw.Draw(image)
    draw.line((334, 21, 334, 346), "#34404b")
    label(image, "xDrive CONTROL", 20, 54, 22, 3, WHITE)
    label(image, "CONTROL UNITS", 367, 54, 22, 3, WHITE)
    draw.line((20, 72, 299, 72), color, 2)
    draw.line((367, 72, 651, 72), "#596573")
    face = font(98 if title in ("ON", "OFF") else 64, "Bold")
    draw.text((18, 175), title, color, font=face, anchor="ls")
    label(image, message, 20, 211, 24, 0, WHITE)
    draw.line((20, 244, 299, 244), "#34404b")
    for x, name in ((20, "DSC"), (117, "LMV"), (214, "ECU")):
        label(image, name, x, 293, 20, 1, GRAY)
    for i, (name, detail) in enumerate((("DSC", "Stability"), ("LMV", "Transfer case"), ("EGS", "Transmission"))):
        y = 114 + 73*i
        label(image, name, 367, y, 24, 2, WHITE)
        label(image, detail, 367, y+24, 18, 1, GRAY)
        draw.line((367, y+36, 651, y+36), "#2c3640")
    label(image, "STATUS BYTES", 20, 339, 17, 2)
    label(image, "READ ONLY", 367, 339, 17, 2, LIGHT)
    return image


def digits():
    for char in "0123456789ABCDEF-":
        image = Image.new("RGBA", (21, 40))
        color = WHITE if char != "-" else GRAY
        ImageDraw.Draw(image).text((10, 32), char, color, font=font(36, "Bold"), anchor="ms")
        yield image


class Panel(SportPanel):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def generate(self, target):
        self.add(55000, [driveline()])
        self.place(200, 55000, 0, 0)
        self.add(55001, (tile(*args) for args in TILES))
        self.place(201, 55001, 340, 0)
        self.add(55010, digits())
        model = 202
        for x, y, count in FIELDS:
            for i in range(count):
                self.place(model, 55026, 340+x+21*i, y)
                model += 1
        self.split = True
        self.move(range(201, model), -331, 0)
        return self.save(target)
