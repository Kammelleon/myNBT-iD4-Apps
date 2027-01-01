# SPDX-License-Identifier: GPL-3.0-only
# four rows of a name and its value with a line between them, in the same place in both layouts, and the QR code that the
# page draws itself; the split screen has no room for it
from pathlib import Path

from PIL import Image, ImageDraw

from classic_page import LEFT, ClassicPage, element
import split_screen

ROWS, NAME, VALUE = (72, 140, 208, 276), 40, 230
LINES = 620, 138
CODE, CODE_SIDE, CODE_SPOT = 32, 296, (704, 26)


# as bright in the middle and fading at both ends as the lines of iDrive's lists
def lines():
    image = Image.new("RGBA", LINES)
    draw = ImageDraw.Draw(image)
    for x in range(LINES[0]):
        shine = min(1, 5 * min(x + 1, LINES[0] - x) / LINES[0])
        for y in range(0, LINES[1], ROWS[1] - ROWS[0]):
            draw.point((x, y), (255, 255, 255, round(96 * shine)))
            draw.point((x, y + 1), (255, 255, 255, round(36 * shine)))
    return image


class Panel(ClassicPage):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def generate(self, target):
        self.add(55000, [lines()])
        for self.split in (False, True):
            self.place(31, 55000, NAME, (ROWS[0] + ROWS[1]) // 2)
        self.split = False
        for i, y in enumerate(ROWS):
            self.word(33 + i, (NAME, y), (NAME, y), LEFT, 180, "grey")
            self.word(37 + i, (VALUE, y), (VALUE, y), LEFT, 440)
        return self.save(target)

    # after the installed images and before the words
    def code(self):
        element(self.tree.find(".//models"), "raImageModel", id=CODE)
        props = element(element(self.items, "image", id=100 + CODE, model=CODE), "properties")
        for key, value in ((1, "true"), (2, "false"), (3, "true"), (39, 0), (9, CODE_SIDE), (10, CODE_SIDE)):
            element(props, "property", id=key, value=value)
        split_screen.position(props, 20, CODE_SPOT[0] + 4, split_screen.HIDDEN)
        split_screen.position(props, 21, CODE_SPOT[1] + 8, CODE_SPOT[1] + 8)

    def widgets(self):
        words, self.words = self.words, []
        images = self.spots
        super().widgets()
        self.code()
        self.words, self.spots = words, {}
        super().widgets()
        self.spots = images
