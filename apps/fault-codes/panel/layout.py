# SPDX-License-Identifier: GPL-3.0-only
# Fault codes image database and Classic component positions
from pathlib import Path
import re

from PIL import Image, ImageDraw

from draw import font, glyphs, label, WHITE
from sport_panel import Panel as SportPanel

WIDTH, SIZE = 30, 44
BASE, DASH, BLANK = 55001, 10, 11
LIT = "#81c4ff"
NAMES, NAME_WIDTH = BASE + 18, 150
SMALL, SMALL_WIDTH, SMALL_SIZE = 55030, 16, 28
# the overview is what the page starts with; the backdrops of a fault follow at 55127 and 56001
OVERVIEW, DETAIL = 55000, 55127
OVERVIEW_SPLIT, DETAIL_SPLIT = 56000, 56001
STATUS_IMAGES, STATUS_WIDTH, MAX_FAULTS = 55130, 330, 64
FULL_BACKDROP = 31
# one toolbar button per unit, in the order of page/units.hpp, with models 28 to 30
TOOLBAR, TOOLBAR_SIZE = 56010, 48
INDEX, TOTAL, UNIT, CODE, STATUS, TEXT, TEXT_CELLS = 32, 34, 36, 37, 43, 45, 36
ROW_NAMES, ROW_STATUS, SPLIT_BACKDROP = TEXT + TEXT_CELLS, TEXT + TEXT_CELLS + 3, TEXT + TEXT_CELLS + 6
HEADER_TOP, CODE_TOP, TEXT_TOP = 24, 140, 236
ROW_TOP, ROW_STEP, ROW_STATUS_LEFT = 60, 52, 200
TEXT_LEFT = 18


def unit_names():
    source = Path(__file__).resolve().parents[1] / "page/units.hpp"
    return re.findall(r'\{0x[0-9A-F]+, "([A-Z]+)"\}', source.read_text())


def stripes(image):
    draw = ImageDraw.Draw(image)
    for x, color in zip((18, 56, 94), ("#81c4ff", "#16588e", "#e7222e")):
        draw.polygon([(x+2, 6), (x+35, 6), (x+33, 11), (x, 11)], color)
    label(image, "FAULT CODES", 146, 16, 20, 3)


def detail_backdrop(split):
    image = Image.new("RGBA", (690 if split else 1024, 374))
    stripes(image)
    for text, x in (("FAULT", 18), ("OF", 215)):
        label(image, text, x, HEADER_TOP+SIZE-4, 20, 3)
    for text, x in (("UNIT", 18), ("CODE", 190), ("STATUS", 470)):
        label(image, text, x, CODE_TOP-12, 18, 3)
    label(image, "DESCRIPTION", 18, TEXT_TOP-12, 18, 3)
    label(image, "PRESS: NEXT FAULT    TURN: OTHER UNIT", 18, 352, 18, 3)
    return image


def overview_backdrop(split):
    image = Image.new("RGBA", (690 if split else 1024, 374))
    stripes(image)
    return image


def letters():
    for char in "ABCDEF":
        image = Image.new("RGBA", (WIDTH, SIZE))
        ImageDraw.Draw(image).text((WIDTH//2, SIZE-4), char, WHITE, font=font(SIZE, "Bold"), anchor="ms")
        yield image


# the names, in the order of page/units.hpp, then "ECU" for an address with no name, a blank and the names lit
# in blue and between marks for the unit that is chosen
def names():
    face = font(SIZE, "Bold")
    for text, color in [*((n, WHITE) for n in unit_names()), ("ECU", WHITE), ("", WHITE),
                        *((n, LIT) for n in unit_names())]:
        image = Image.new("RGBA", (NAME_WIDTH, SIZE))
        draw = ImageDraw.Draw(image)
        draw.text((0 if color == WHITE else 22, SIZE-4), text, color, font=face, anchor="ls")
        if color == LIT:
            draw.polygon([(0, 6), (14, SIZE//2), (0, SIZE-6)], color)
        yield image


# the unit's name on its toolbar button
def toolbar_icons():
    face = font(18, "Bold")
    for text in unit_names():
        image = Image.new("RGBA", (TOOLBAR_SIZE, TOOLBAR_SIZE))
        draw = ImageDraw.Draw(image)
        draw.rounded_rectangle((2, 2, TOOLBAR_SIZE-3, TOOLBAR_SIZE-3), 8, outline=WHITE, width=2)
        draw.text((TOOLBAR_SIZE//2, TOOLBAR_SIZE//2), text, WHITE, font=face, anchor="mm")
        yield image


# the words of an overview row: reading, no answer, no faults, a blank, then "1 FAULT" to "64 FAULTS"
def status_words():
    face = font(SIZE, "Bold")
    words = ["READING...", "NO ANSWER", "NO FAULTS", ""]
    words += [f"{n} FAULT" + ("S" if n > 1 else "") for n in range(1, MAX_FAULTS + 1)]
    for text in words:
        image = Image.new("RGBA", (STATUS_WIDTH, SIZE))
        ImageDraw.Draw(image).text((0, SIZE-4), text, WHITE, font=face, anchor="ls")
        yield image


# the printable ASCII characters from the blank, as the page picks them from a title
def small_glyphs():
    face = font(SMALL_SIZE)
    for code in range(0x20, 0x7F):
        image = Image.new("RGBA", (SMALL_WIDTH, SMALL_SIZE))
        ImageDraw.Draw(image).text((SMALL_WIDTH//2, SMALL_SIZE-7), chr(code), WHITE, font=face, anchor="ms")
        yield image


class Panel(SportPanel):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    # the first model of a field is its rightmost cell
    def cells(self, model, count, right, y):
        for i in range(count):
            self.place(model+i, BASE+BLANK, right - WIDTH*(i+1), y)

    def generate(self, target):
        self.add(OVERVIEW, [overview_backdrop(False)])
        self.place(FULL_BACKDROP, OVERVIEW, 0, 0)
        self.add(DETAIL, [detail_backdrop(False)])
        self.add(BASE, glyphs(WIDTH, SIZE))
        self.add(BASE+12, letters())
        self.add(NAMES, names())
        self.add(SMALL, small_glyphs())
        self.add(STATUS_IMAGES, status_words())
        self.add(TOOLBAR, toolbar_icons())
        self.cells(INDEX, 2, 190, HEADER_TOP)
        self.cells(TOTAL, 2, 330, HEADER_TOP)
        self.place(UNIT, NAMES+len(unit_names())+1, 18, CODE_TOP)
        self.cells(CODE, 6, 370, CODE_TOP)
        self.cells(STATUS, 2, 530, CODE_TOP)
        for i in range(TEXT_CELLS):
            self.place(TEXT+i, SMALL, TEXT_LEFT + i*SMALL_WIDTH, TEXT_TOP)
        for i in range(len(unit_names())):
            self.place(ROW_NAMES+i, NAMES+len(unit_names())+1, 18, ROW_TOP + i*ROW_STEP)
            self.place(ROW_STATUS+i, STATUS_IMAGES+3, ROW_STATUS_LEFT, ROW_TOP + i*ROW_STEP)
        self.beside_split_screen()
        return self.save(target)

    # every cell has room beside it
    def beside_split_screen(self):
        self.split = True
        self.add(OVERVIEW_SPLIT, [overview_backdrop(True)])
        self.add(DETAIL_SPLIT, [detail_backdrop(True)])
        self.place(SPLIT_BACKDROP, OVERVIEW_SPLIT, 0, 0)
        self.move(range(INDEX, SPLIT_BACKDROP), 0, 0)
