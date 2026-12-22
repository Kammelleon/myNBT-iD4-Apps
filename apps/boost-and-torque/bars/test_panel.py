# SPDX-License-Identifier: GPL-3.0-only
# check the installed blade images and compose both layouts with the host test readings
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build"), str(Path(__file__).parents[1])]
from art import BARS
from panel_checks import page_models
from panel_preview import previews

EMPTY = {31: 55000, 32: 55004}
SPLIT = {32}
for start, unit in ((33, 55172), (54, 55180)):
    EMPTY.update({start+i: 55010+8*i for i in range(16)})
    EMPTY.update(zip(range(start+16, start+21), (55150, 55151, 55151, 55151, unit)))
    SPLIT.update(range(start+8, start+21))


def check_bar(images, bar, base):
    for sector in range(bar.sectors):
        left = bar.box(sector)[0]
        states = [images[base+8*sector+i] for i in range(8)]
        assert len({im.size for im in states}) == 1 and not states[0].getbbox()
        for state, image in enumerate(states[1:], 1):
            for i in range(6):
                blade = 6*sector+i
                x = int(sum(p[0] for p in bar.blade(blade))/16) - left
                r, g, b, a = image.getpixel((x, bar.height//2))
                if i >= state:
                    assert not a
                elif i == state-1:
                    assert min(r, g, b, a) > 225
                else:
                    color = bar.color(blade/(bar.count-1))
                    assert a > 225 and max(abs(p-q) for p, q in zip((r, g, b), color)) < 48


def main():
    full = set(EMPTY) - {32, *range(41, 49), *range(62, 70)}
    folder, nodes, images = page_models("page-bars", EMPTY, full, SPLIT)
    assert set(images) == set(range(55000, 55008)) | set(range(55010, 55138)) | set(range(55140, 55188))
    check_bar(images, BARS[0], 55010)
    check_bar(images, BARS[1], 55074)
    for first in (55000, 55004):
        assert len({images[first+i].tobytes() for i in range(4)}) == 4
    shown = EMPTY.copy()
    for model, glyphs in ((33, (55153, 55164, 55170, 55151, 55174)), (54, (55145, 55142, 55140, 55151, 55182))):
        for i in range(16):
            shown[model+i] += min(max(31-6*(i % 8), 0), 7)
        shown.update(zip(range(model+16, model+21), glyphs))
    previews(folder, nodes, images, shown)
    print(len(images), "installed images verified")


if __name__ == "__main__":
    main()
