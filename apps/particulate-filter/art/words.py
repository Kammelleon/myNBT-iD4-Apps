# SPDX-License-Identifier: GPL-3.0-only
# what the control unit says about the regeneration, in the order of View::State
from PIL import Image, ImageDraw

from draw import GRAY, WHITE, font, label
from slanted import RED, flat, write

FIRE = (255, 112, 20)
STATES = (("", GRAY), ("NO DIESEL SET IN APPS MANAGER", GRAY), ("WAITING FOR THE ENGINE", GRAY),
          ("STATE NOT KNOWN", GRAY), ("NO REGENERATION", GRAY), ("REGENERATING", FIRE), ("REGENERATED", WHITE),
          ("INTERRUPTED", WHITE), ("REGENERATION LOCKED", RED))


def slanted(width, size, small):
    for text, color in STATES:
        image = Image.new("RGBA", (width, size + 8))
        if color == GRAY:
            write(image, text, 2, size, small, color, spacing=1.4)
        else:
            write(image, text, 2, size, size, color, "Bold", .8)
        yield flat(image)


def upright(width, size, small):
    for text, color in STATES:
        image = Image.new("RGBA", (width, size + 8))
        if color == GRAY:
            label(image, text, 0, size, small, 2)
        else:
            ImageDraw.Draw(image).text((0, size), text, color, font=font(size, "Bold"), anchor="ls")
        yield image
