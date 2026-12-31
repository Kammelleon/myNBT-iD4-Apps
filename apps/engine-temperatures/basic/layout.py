# SPDX-License-Identifier: GPL-3.0-only
# installed images and positions for Temperatures
from pathlib import Path

from art import HIGHER, LOWER, ROWS, STATES, backdrop, caption, fan_label, names, split_backdrop, symbols
from PIL import Image

from draw import RED, WHITE, drawn_width, glyphs, track
from sport_panel import Panel as SportPanel


def digits(panel, model, base, right, y, width, count=3):
    for i in range(count):
        panel.place(model+i, base+(11 if i else 10), right-(i+1)*width, y)


def segments(red):
    return ["#2f8ae0" if c < 79 else WHITE if c < red else RED for c in range(40, 160, 3)]


# the colors of a row's bar; a manual car has charge air in the third one
def row_colors(panel, i):
    return [WHITE]*29 + [RED]*11 if panel.manual and i == 2 else segments(ROWS[i][1])


def rows(panel):
    for i, name in enumerate(names(panel.manual)):
        y = 66 + 111*i
        model, base = 201+5*i, 55045+41*i
        state = max((131, 76, 147 if panel.manual else 133)[i], 18 + round(drawn_width(name, 20, spacing=3)) + 13)
        digits(panel, model, 55001, 669, y-60, 30)
        panel.place(model+3, 55037, state, y-20)
        colors = row_colors(panel, i)
        panel.add(base, track(colors, 682, 22, 6, 3, colors.index(RED)))
        panel.place(model+4, base, 15, y+13)


def clock(panel, model, y):
    panel.add(55199, symbols("0123456789− :", 22, 46))
    digits(panel, model, 55199, 983, y, 22, 5)


# the fan's percent in the digits of the clock; its label is an image of its own, blank in a car without the value
def fan(panel, model, baseline):
    panel.add(55355, [fan_label(), Image.new("RGBA", (257, 24))])
    digits(panel, model, 55199, 983, baseline-42, 22)
    panel.place(model+3, 55355, 763, baseline-20)


def trend(panel):
    panel.add(55212, symbols("0123456789− +.", 10, 19))
    panel.add(55226, (caption(t, WHITE) for t in ("°C/MIN", "")))
    for i in range(5):
        panel.place(226+i, 55223, 229+i*10, 273)
    panel.place(231, 55227, 286, 268)


def beside_split_screen(panel, bars, backdrop_image):
    panel.split = True
    panel.place(bars+3, backdrop_image, 0, 0)
    for i in range(len(ROWS)):
        panel.move(range(201+5*i, 204+5*i), -35, 8-21*i)
        panel.move([204+5*i], 0, 8-21*i)
        colors = row_colors(panel, i)
        panel.add(55229+41*i, track(colors, 650, 22, 6, 3, colors.index(RED)))
        panel.place(bars+i, 55229+41*i, 15, 83+90*i)


# the same page in Fahrenheit: backdrops with Fahrenheit scales and the trend unit
def fahrenheit(panel):
    panel.add(55352, [backdrop("°F"), split_backdrop("°F")])
    panel.add(55354, [caption("°F/MIN", WHITE)])


# the warm-up time, the oil trend and the fan have no room beside the split screen
def automatic(panel):
    panel.add(55000, [backdrop()])
    panel.place(200, 55000, 0, 0)
    panel.add(55013, glyphs(28, 60))
    panel.add(55025, symbols("0123456789− ", 28, 60, RED))
    rows(panel)
    digits(panel, 216, 55013, 998, 133, 28)
    panel.add(55168, track([WHITE]*22+[RED]*8, 257, 16, 4, 3, 22))
    panel.place(219, 55168, 763, 204)
    panel.place(220, 55041, 763, 288)
    clock(panel, 221, 31)
    trend(panel)
    fan(panel, 236, 129)
    panel.add(55228, [split_backdrop()])
    beside_split_screen(panel, 232, 55228)
    panel.move(range(216, 219), -748, 171)
    panel.move([220], -330, 28)
    fahrenheit(panel)


# only the warm-up time, the fan and the engine stand beside the rows
def manual(panel):
    units = "°C", "°F"
    panel.add(55500, [*(backdrop(u, True) for u in units), *(split_backdrop(u, True) for u in units)])
    panel.place(200, 55500, 0, 0)
    rows(panel)
    panel.place(216, 55041, 763, 288-HIGHER)
    clock(panel, 217, 31+LOWER)
    fan(panel, 226, 188)
    beside_split_screen(panel, 222, 55502)
    panel.move([216], -330, 28+HIGHER)
    panel.move(range(217, 222), -745, 287-LOWER)


class Panel(SportPanel):
    def __init__(self, manual=False):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")
        self.manual = manual

    def generate(self, target):
        self.add(55001, glyphs(30, 64))
        self.add(55037, (caption(t, c) for t, c in STATES))
        self.add(55041, (caption(t, WHITE if t == "READY" else c, True) for t, c in STATES))
        (manual if self.manual else automatic)(self)
        return self.save(target)
