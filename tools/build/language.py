# SPDX-License-Identifier: GPL-3.0-only
# one language of platform/languages: the translation of an English phrase and the font for letters Saira Condensed lacks
from functools import lru_cache
import json
from pathlib import Path
import re

from PIL import ImageFont

ROOT = Path(__file__).resolve().parents[2]
FOLDER = ROOT / "platform/languages"
NUMBER = re.compile(r"\d+")
# the font of a language with other letters, how large it is drawn beside Saira Condensed, and its weights
FONTS = {
    "sofia": (ROOT / "platform/sport-page/panel/fonts/SofiaSansCondensed.ttf", 1.03, {"Medium": 560, "Bold": 780}),
    "noto-sc": (ROOT / "local/fonts/NotoSansSC.ttf", .95, {"Medium": 500, "Bold": 700}),
    "noto-jp": (ROOT / "local/fonts/NotoSansJP.ttf", .95, {"Medium": 500, "Bold": 700}),
    "noto-kr": (ROOT / "local/fonts/NotoSansKR.ttf", .95, {"Medium": 500, "Bold": 700}),
}
UNCHANGED = frozenset(form for text in json.loads((FOLDER / "unchanged.json").read_text(encoding="utf-8"))
                      for form in (text, text.upper()))


def tags():
    return sorted(path.stem for path in FOLDER.glob("*.json") if path.stem != "unchanged")


# "12 of 14" is looked up as "# of #", and the numbers go into the translation in the same order
def pattern(text):
    return NUMBER.sub("#", text)


@lru_cache(None)
def load(name, size, weight):
    path, scale, weights = FONTS[name]
    if not path.exists():
        raise FileNotFoundError(f"{path} is missing. platform/languages/README.md says where it comes from.")
    face = ImageFont.truetype(path, round(size * scale))
    face.set_variation_by_axes([weights[weight]])
    return face


class Language:
    def __init__(self, tag, app):
        data = json.loads((FOLDER / f"{tag}.json").read_text(encoding="utf-8"))
        self.tag, self.name, self.face = tag, data["name"], data.get("font")
        self.words = data["words"] | data.get("apps", {}).get(app, {})
        # Turkish has a dotted capital of its own
        self.capitals = {key.upper(): self.upper(text) for key, text in self.words.items()}
        self.missing, self.wide, self.touching = set(), {}, set()

    def upper(self, text):
        return (text.replace("i", "İ") if self.tag == "tr" else text).upper()

    def find(self, text):
        for key in (text, pattern(text)):
            found = self.words.get(key) or (self.capitals.get(key) if text.isupper() else None)
            if found:
                numbers = iter(NUMBER.findall(text))
                return found if key == text else re.sub("#", lambda _: next(numbers), found)
        return None

    def say(self, text):
        found = self.find(text)
        if found is None and text not in UNCHANGED and pattern(text) not in UNCHANGED and re.search("[A-Za-z]{2}", text):
            self.missing.add(text)
        return text if found is None else found

    def font(self, size, weight):
        return load(self.face, size, weight)

    def too_wide(self, text, pixels):
        self.wide[text] = max(pixels, self.wide.get(text, 0))


# every English phrase that some language translates
@lru_cache(None)
def translated():
    files = [json.loads((FOLDER / f"{tag}.json").read_text(encoding="utf-8")) for tag in tags()]
    words = [part for data in files for part in (data["words"], *data.get("apps", {}).values())]
    return frozenset(key for part in words for key in part)
