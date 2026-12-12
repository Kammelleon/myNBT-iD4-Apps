# SPDX-License-Identifier: GPL-3.0-only
# draw app previews with the checked-in DejaVu Sans glyphs
import re
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
SIZE = (1280, 480)


def font():
    header = (ROOT / 'runtime/decoder/nbt_panel_font.h').read_text(encoding='ascii')
    height = int(re.search(r'#define PANEL_FONT_HEIGHT (\d+)', header)[1])
    metrics = [tuple(map(int, row)) for row in re.findall(r'\{(-?\d+), (-?\d+), (\d+), (\d+)\}', header)]
    bits = re.search(r'panel_bits\[\d+\] = \{([^}]+)\}', header)[1]
    coverage = bytes(map(int, re.findall(r'\d+', bits)))
    return height, metrics, coverage


def label(text, height, metrics, coverage):
    letters = [metrics[ord(char) - 32] for char in text]
    mask = Image.new('L', (sum(advance for advance, _, _, _ in letters), height))
    x = 0
    for advance, left, width, offset in letters:
        glyph = Image.frombytes('L', (width, height), coverage[offset:offset + width * height])
        mask.paste(glyph, (x + left, 0), glyph)
        x += advance
    mask = mask.crop(mask.getbbox())
    return mask.resize((mask.width * 4, mask.height * 4), Image.Resampling.BICUBIC)


def main():
    glyphs = font()
    for identifier, name in [('carplay', 'CarPlay'), ('android-auto', 'Android Auto')]:
        card = Image.new('RGB', SIZE, '#101216')
        text = label(name, *glyphs)
        offset = ((card.width - text.width) // 2, (card.height - text.height) // 2)
        card.paste('#f2f4f8', (*offset, offset[0] + text.width, offset[1] + text.height), text)
        card.save(ROOT / 'docs/images' / (identifier + '.png'))


if __name__ == '__main__':
    main()
