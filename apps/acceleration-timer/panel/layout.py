# SPDX-License-Identifier: GPL-3.0-only
# the Acceleration images and their model positions
from pathlib import Path

from PIL import Image, ImageDraw

from draw import frame, font, glyphs, label, spread, track, OFF, WHITE, GRAY, SCALE, LIGHT, RED
from sport_panel import Panel as SportPanel

INTERVALS = ("0–100", "100–200", "80–120")
STATUS = (("WAITING", GRAY), ("READY", GRAY), ("RUNNING", LIGHT),
          ("DONE", WHITE), ("DONE · NEW BEST", WHITE), ("ABORTED", RED))


def backdrop():
    image = frame()
    label(image, "KM/H", 646, 117, 20, 2)
    label(image, "SPEED TRACE", 18, 228, 15, 3)
    label(image, "LAST", 878, 38, 16, 3)
    label(image, "BEST", 971, 38, 16, 3)
    label(image, "KM/H · SECONDS", 763, 362, 14, 2, SCALE)
    draw = ImageDraw.Draw(image)
    for y in range(52, 341, 96):
        draw.line((763, y, 1020, y), (255, 255, 255, 36))
    draw.line((18, 334, 693, 334), (255, 255, 255, 36))
    return image


def caption(text, color, width, spacing=3, right=False):
    image = Image.new("RGBA", (width, 26))
    x = width - font(20).getlength(text) - spacing*len(text) if right else 0
    label(image, text, x, 21, 20, spacing, color)
    return image


def fractions():
    for digit in "0123456789 ":
        image = Image.new("RGBA", (115, 118))
        if digit != " ":
            ImageDraw.Draw(image).text((0, 114), "."+digit, WHITE, font=font(118, "Bold"), anchor="ls")
            label(image, "S", 91, 114, 22, 2)
        yield image


def axis(texts):
    image = Image.new("RGBA", (676, 22))
    spread(image, texts, 0, 676, 16, 15, 1, False)
    return image


def columns():
    for color in (OFF, "#2f8ae0", LIGHT):
        for height in ([3] if color == OFF else range(6, 97, 6)):
            image = Image.new("RGBA", (21, 96))
            ImageDraw.Draw(image).rectangle((0, 96-height, 20, 95), color)
            yield image


def seconds(color):
    face = font(46, "Bold")
    for value in range(122):
        image = Image.new("RGBA", (66, 46))
        if value < 121:
            ImageDraw.Draw(image).text((65, 42), str(value), color, font=face, anchor="rs")
        yield image.resize((55, 46))
    for value in range(11):
        image = Image.new("RGBA", (36, 46))
        if value < 10:
            ImageDraw.Draw(image).text((0, 42), f".{value}", color, font=face, anchor="ls")
        else:
            ImageDraw.Draw(image).text((35, 42), "\u2212", color, font=face, anchor="rs")
        yield image.resize((30, 46))


def results(panel):
    panel.add(55705, (caption(t, c, 76, 1) for t in INTERVALS for c in (GRAY, WHITE)))
    panel.add(55711, seconds(WHITE))
    panel.add(55844, seconds(LIGHT))
    for i in range(3):
        y = 114 + 96*i
        panel.place(243+i, 55705+2*i+int(i == 0), 763, y-21)
        for j, base in enumerate((55711, 55844)):
            model = 246+4*i+2*j
            panel.place(model, base+121, 844+90*j, y-42)
            panel.place(model+1, base+132, 899+90*j, y-42)


def generate(panel):
    # the whole-second digits and the speed digits match the Boost page
    panel.add(55001, glyphs(56, 118))
    panel.add(55017, glyphs(30, 64))
    panel.add(55600, [backdrop()])
    panel.place(200, 55600, 0, 0)
    panel.add(55602, (caption(t+" KM/H", GRAY, 200) for t in INTERVALS))
    panel.place(201, 55602, 142, 0)
    panel.add(55605, (caption(t, c, 230, right=True) for t, c in STATUS))
    panel.place(202, 55605, 464, 0)
    panel.add(55611, fractions())
    for i in range(3):
        panel.place(203+i, 55012 if i else 55001, 18+i*56, 0)
        panel.place(206+i, 55621 if i else 55611, 74+i*56, 0)
        panel.place(209+i, 55028 if i else 55027, 608-i*30, 57)
    panel.add(55622, track([WHITE]*34+[LIGHT]*6, 683, 34, 8, 3))
    panel.place(212, 55622, 14, 136)
    panel.add(55663, (axis([str(start+i*step) for i in range(4)]+[f"{start+4*step} KM/H"])
                      for start, step in ((0, 25), (100, 25), (80, 10))))
    panel.place(213, 55663, 18, 177)
    panel.add(55666, (axis(["0", f"{s/2:g}", f"{s} S"]) for s in (5, 10, 20, 30, 60, 120)))
    panel.place(214, 55666, 18, 340)
    panel.add(55672, columns())
    for i in range(28):
        panel.place(215+i, 55672, 18+round(i*655/27), 238)
    results(panel)


class Panel(SportPanel):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def generate(self, target):
        generate(self)
        return self.save(target)
