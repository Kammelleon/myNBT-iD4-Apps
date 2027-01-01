# SPDX-License-Identifier: GPL-3.0-only
# the two ways the drawn styles write and light a bar: upright in Basic, slanted in the M styles
from PIL import Image, ImageDraw

from band import Band
from draw import BLUE, GRAY, LIGHT, RED, WHITE, drawn_width, label, track
from numbers_row import Glyphs, Upright
from slanted import RED as HOT, FINE, cool, flat, m_color, text_width, write

STEPS, MARK_STEPS = 36, 100
RED_RPM = 27  # of the steps, 6000 rpm
BRIGHT = "#2f8ae0"
SHADES = 7  # of an edge


# one colour and few shades, which keep a set of hundreds of images small
def stencil(image, color):
    cover = image.getchannel("A").point(lambda a: round(round(a * SHADES / 255) * 255 / SHADES))
    image = Image.new("RGBA", image.size, color)
    image.putalpha(cover)
    return image


# lit blades in clean colours: their shape in white, and for each the corners of its place with the gap beside it
def tinted(shape, places):
    image = stencil(shape, WHITE)
    cover, draw = image.getchannel("A"), ImageDraw.Draw(image)
    for corners, color in places:
        draw.polygon([(x / FINE, y / FINE) for x, y in corners], color)
    image.putalpha(cover)
    return image


class Basic:
    glyphs = Upright
    soft, signal = LIGHT, RED

    @staticmethod
    def text(image, text, x, baseline, size, anchor="l", color=GRAY, spacing=2):
        x -= drawn_width(text, size, spacing=spacing) * {"l": 0, "m": .5, "r": 1}[anchor]
        label(image, text, x, baseline, size, spacing, color)

    @staticmethod
    def width(text, size):
        return drawn_width(text, size, spacing=2)

    # the unlit bar, which is part of every lit one as well
    @staticmethod
    def track(width, height, red=None):
        return next(track([BLUE] * STEPS, width, height, 5, 2, red))

    @staticmethod
    def lit(width, height, colors, red=None):
        return (flat(image, 16) for image in track(colors, width, height, 5, 2, red))

    def compared(self, width, height):
        return self.lit(width, height, [BLUE] * 18 + [BRIGHT] * 18)

    def rpm(self, width, height):
        return self.lit(width, height, [WHITE] * 18 + [LIGHT] * 9 + [RED] * 9, RED_RPM)

    torque = compared  # with its own images, as the engine speed has a red zone

    # dark blue up to the working temperature, light blue above it, and one image in red
    def heat(self, width, height):
        cold, warm, hot = (list(self.lit(width, height, [color] * STEPS)) for color in (BLUE, LIGHT, RED))
        return cold[:STEPS // 2 + 1] + warm[STEPS // 2 + 1:] + hot[-1:]


class Slanted:
    glyphs = Glyphs
    soft, signal = LIGHT, HOT

    @staticmethod
    def text(image, text, x, baseline, size, anchor="l", color=GRAY, spacing=1.4):
        write(image, text, x, baseline, size, color, spacing=spacing, anchor=anchor)

    @staticmethod
    def width(text, size):
        return text_width(text, size, spacing=1.4)

    @staticmethod
    def track(width, height, red=None):
        return Band(width, height, red, STEPS // 6).track()

    # the blades without the track, which the backdrop has; neighbours in threes share a colour
    @staticmethod
    def lit(width, height, color):
        band = Band(width, height, None, STEPS // 6)
        places = [(band.blade(i)[:1] + band.blade(i + 1)[:1] + band.blade(i + 1)[3:] + band.blade(i)[3:],
                   color((i // 3 * 3 + 1) / (STEPS - 1))) for i in range(STEPS)]
        for count in range(STEPS + 1):
            yield tinted(band.drawn((i, WHITE) for i in range(count)), places)

    def compared(self, width, height):
        return self.lit(width, height, cool)

    def rpm(self, width, height):
        return self.lit(width, height, m_color)

    torque = None  # the images of the engine speed

    def heat(self, width, height):
        return [*self.compared(width, height), list(self.lit(width, height, lambda _: HOT))[-1]]


# the target as a white line across the bar: none, then its places from the low end to the high one
def marks(width, height, lean):
    for step in range(-1, MARK_STEPS + 1):
        image = Image.new("RGBA", ((width + 12) * FINE, (height + 10) * FINE))
        if step >= 0:
            x, foot = 6 + (width - lean) * step / MARK_STEPS, height + 10
            points = ((x + lean, 0), (x + lean + 3, 0), (x + 1, foot), (x - 2, foot))
            ImageDraw.Draw(image).polygon([(u * FINE, v * FINE) for u, v in points], WHITE)
        yield stencil(image.resize((width + 12, height + 10), Image.Resampling.LANCZOS), WHITE)
