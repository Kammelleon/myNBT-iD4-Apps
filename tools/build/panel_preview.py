# SPDX-License-Identifier: GPL-3.0-only
# compose the full and split pages from the installed images and model selections
from PIL import Image

from layout_check import position


def blades(shown, first, base, count, lit):
    for i in range(count):
        shown[first+i] = base + 8*i + min(7, max(0, lit-6*i))


def previews(folder, nodes, images, shown):
    assert set(nodes) == set(shown)
    for layout, name, width in (("0", "full", 1024), ("1", "split", 690)):
        page = Image.new("RGBA", (width, 374), "black")
        for model, node in nodes.items():
            x, y = position(node, "20", layout), position(node, "21", layout)
            if x < 2000:
                image = images[shown[model]]
                assert 4 <= x <= width+4-image.width and 8 <= y <= 382-image.height
                page.alpha_composite(image, (x-4, y-8))
        page.save(folder / f"preview-{name}.png")
