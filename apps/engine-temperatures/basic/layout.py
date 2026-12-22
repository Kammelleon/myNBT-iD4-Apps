# SPDX-License-Identifier: GPL-3.0-only
# installed images and positions for Temperatures
from pathlib import Path

from art import ROWS, STATES, backdrop, caption, split_backdrop, symbols
from draw import RED, WHITE, glyphs, track
from sport_panel import Panel as SportPanel


def digits(panel, model, base, right, y, width, count=3):
    for i in range(count):
        panel.place(model+i, base+(11 if i else 10), right-(i+1)*width, y)


def segments(red):
    return ["#2f8ae0" if c < 79 else WHITE if c < red else RED for c in range(40, 160, 3)]


def rows(panel):
    for i, (_, red) in enumerate(ROWS):
        y = 66 + 111*i
        model, base = 201+5*i, 55045+41*i
        digits(panel, model, 55001, 669, y-60, 30)
        panel.place(model+3, 55037, (131, 76, 133)[i], y-20)
        colors = segments(red)
        panel.add(base, track(colors, 682, 22, 6, 3, colors.index(RED)))
        panel.place(model+4, base, 15, y+13)


def details(panel):
    panel.add(55199, symbols("0123456789− :", 22, 46))
    digits(panel, 221, 55199, 983, 31, 22, 5)
    panel.add(55212, symbols("0123456789− +.", 10, 19))
    panel.add(55226, (caption(t, WHITE) for t in ("°C/MIN", "")))
    for i in range(5):
        panel.place(226+i, 55223, 229+i*10, 273)
    panel.place(231, 55227, 286, 268)


# the warm-up time and the oil trend have no room there
def beside_split_screen(panel):
    panel.split = True
    panel.add(55228, [split_backdrop()])
    panel.place(235, 55228, 0, 0)
    for i, (_, red) in enumerate(ROWS):
        panel.move(range(201+5*i, 204+5*i), -35, 8-21*i)
        panel.move([204+5*i], 0, 8-21*i)
        panel.add(55229+41*i, track(segments(red), 650, 22, 6, 3, segments(red).index(RED)))
        panel.place(232+i, 55229+41*i, 15, 83+90*i)
    panel.move(range(216, 219), -748, 171)
    panel.move([220], -330, 28)


# the same page in Fahrenheit: backdrops with Fahrenheit scales and the trend unit
def fahrenheit(panel):
    panel.add(55352, [backdrop("°F"), split_backdrop("°F")])
    panel.add(55354, [caption("°F/MIN", WHITE)])


class Panel(SportPanel):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def generate(self, target):
        self.add(55000, [backdrop()])
        self.place(200, 55000, 0, 0)
        self.add(55001, glyphs(30, 64))
        self.add(55013, glyphs(28, 60))
        self.add(55025, symbols("0123456789− ", 28, 60, RED))
        self.add(55037, (caption(t, c) for t, c in STATES))
        self.add(55041, (caption(t, WHITE if t == "READY" else c, True) for t, c in STATES))
        rows(self)
        digits(self, 216, 55013, 998, 133, 28)
        self.add(55168, track([WHITE]*22+[RED]*8, 257, 16, 4, 3, 22))
        self.place(219, 55168, 763, 204)
        self.place(220, 55041, 763, 288)
        details(self)
        beside_split_screen(self)
        fahrenheit(self)
        return self.save(target)
