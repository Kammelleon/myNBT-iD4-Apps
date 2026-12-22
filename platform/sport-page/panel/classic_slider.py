# SPDX-License-Identifier: GPL-3.0-only
# a silver bar in a thin frame and a separate target tick above and below it
from PIL import Image, ImageDraw

STEPS = 110
HEIGHT = 26
TOP, BOTTOM = 7, 7 + HEIGHT


def fill(width, step):
    image = Image.new("RGBA", (width + 2, HEIGHT + 1), (3, 3, 3))
    draw = ImageDraw.Draw(image)
    for y in range(image.height):
        shade = 99 - round(47 * y / HEIGHT)
        draw.point((0, y), (shade,) * 3)
        draw.point((width + 1, y), (shade,) * 3)
    draw.line((0, 0, width + 1, 0), (99,) * 3)
    draw.line((0, HEIGHT, width + 1, HEIGHT), (52,) * 3)
    end = round(width * step / STEPS)
    if end:
        for y in range(3, HEIGHT - 2):
            shade = 108 + (y - 3) * 6
            draw.line((1, y, end, y), (shade,) * 3)
        draw.rectangle((1, 3, end, HEIGHT - 3), outline=(214,) * 3)
    return image


def tick(width, step):
    image = Image.new("RGBA", (width + 2, BOTTOM + 6))
    if step is not None:
        draw = ImageDraw.Draw(image)
        x = round(width * step / STEPS)
        for start, end in ((0, TOP - 1), (BOTTOM + 1, BOTTOM + 5)):
            draw.rectangle((x, start, x + 1, end), (252,) * 3)
    return image


class Slider:
    def __init__(self, page, base, width):
        self.page, self.base = page, base
        page.add(base, (fill(width, i) for i in range(STEPS + 1)))
        page.add(base + STEPS + 1, [tick(width, None), *(tick(width, i) for i in range(STEPS + 1))])

    # each spot gives the left edge and middle line
    def place(self, model, full, split):
        page = self.page
        for page.split, spot in enumerate((full, split)):
            if spot:
                x, y = spot
                page.place(model, self.base, x, y - HEIGHT // 2)
                page.place(model + 1, self.base + STEPS + 1, x, y - HEIGHT // 2 - TOP)
        page.split = False
