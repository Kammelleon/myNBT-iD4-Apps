# SPDX-License-Identifier: GPL-3.0-only
# adds the languages of platform/languages to the staged apps in build/payload: for every look only what differs from
# its English files. usage: python tools/build/language_packs.py [--app battery] [--language pl]
import argparse
from concurrent.futures import ProcessPoolExecutor, as_completed
import json
import multiprocessing
import os
from pathlib import Path
import shutil
import sys
import tempfile
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

ROOT = Path(__file__).resolve().parents[2]
PAYLOAD = ROOT / "build/payload"
sys.path[:0] = [str(ROOT / "tools/build"), str(ROOT / "platform/sport-page/panel")]
from caption_check import Places, crowded
from idrive_page import LANGUAGES
from language import FOLDER, Language, tags
from phrases import runtime, untranslated
import styles
import wording


# the same bytes in every build, so an installed app does not look out of date
def archive(target, files):
    with ZipFile(target, "w") as result:
        for name, data in files:
            info = ZipInfo(name, (1980, 1, 1, 0, 0, 0))
            info.create_system, info.external_attr = 3, 0o100644 << 16
            result.writestr(info, data, compress_type=ZIP_DEFLATED)


def alike(image, other):
    return other is not None and image.size == other.size and image.tobytes() == other.tobytes()


# English, to learn where its texts touch each other
class Original:
    def __init__(self):
        self.places, self.near = Places(), set()

    def say(self, text):
        return text

    def wordless(self, base):
        return None

    def same(self, index, image):
        return True

    def too_wide(self, text, pixels):
        pass

    def placed(self, image, text, box):
        self.near.update((other, text) for other in self.places.add(image, text, box))


# every phrase another way round: the images that stay the same have no words in them
class Mirror(Original):
    def say(self, text):
        return text[::-1]


# the English description and images of a look, then per language what differs from them; <style>-manual is the look for
# a car with a manual gearbox
class Look:
    def __init__(self, app, style, folder):
        self.app, self.style, self.folder = app, style, folder
        self.name = next(folder.glob("*.manifest")).stem
        self.description = (folder / (self.name + ".xml")).read_bytes()
        if not style:
            return
        sys.path.insert(0, str(ROOT / "apps" / app / "art"))
        original = Original()
        panel, description, _ = self.draw(original)
        if description != self.description:
            raise ValueError(f"{app}/{style}: the staged description is of another build")
        with ZipFile(folder / (self.name + "_ALL_Images.zip")) as staged:
            self.staged = {int(Path(name).stem): staged.read(name) for name in staged.namelist()}
        # a look of its own kind is drawn whole every time
        self.near, self.english, self.wordless = original.near, getattr(panel, "images", {}), {}
        other = self.draw(Mirror())[0].images if self.english else {}
        for base, group in getattr(panel, "groups", {}).items():
            if all(alike(self.english[index], other.get(index)) for index in group):
                self.wordless[base] = [self.english[index] for index in group]

    def draw(self, language):
        wording.language = language
        style, _, manual = self.style.partition("-")
        panel, _ = styles.panel(ROOT / "apps" / self.app, style, bool(manual))
        with tempfile.TemporaryDirectory() as temp:
            target = Path(temp) / "description.xml"
            images = list(panel.generate(target))
            return panel, target.read_bytes(), images

    # the images and the description that differ; notes where a caption touches another one or a number
    def drawn(self, language):
        places = Places()

        def placed(image, text, box):
            language.touching.update(f"{other!r} touches {text!r}" for other in places.add(image, text, box)
                                     if (other, text) not in self.near)
        language.placed, language.wordless = placed, self.wordless.get
        language.same = lambda index, image: alike(image, self.english.get(index))
        panel, description, images = self.draw(language)
        images = [(index, data) for index, data in images if self.staged[index] != data]
        if self.english:
            found = crowded((self.description, self.english), (description, panel.images), {index for index, _ in images})
            language.touching.update(f"{name}: a caption enters the number at {place}" for name, place in found)
        return images, description if description != self.description else None

    # the numbers and the English of the menu texts; the first is the app's name
    def labels(self):
        with ZipFile(self.folder / (self.name + "_ALL_Texts.zip")) as english:
            return [line.partition("=")[::2] for line in english.read("en-UK.txt").decode().splitlines()[1:]]

    def texts(self, language):
        own = ""
        for number, text in self.labels():
            bare = text.lstrip("\xa0")  # the margin of a title is not part of the phrase to translate
            own += f"{number}={text[:len(text) - len(bare)]}{language.say(bare)}\n"
        return [(member + ".txt", f"100000={member}\n{own}".encode()) for member in LANGUAGES]

    def pack(self, language):
        target = self.folder / "languages" / language.tag
        shutil.rmtree(target, ignore_errors=True)
        target.mkdir(parents=True)
        images, description = self.drawn(language) if self.style else ([], None)
        if images:
            archive(target / (self.name + "_ALL_Images.zip"), [(f"{index}.png", data) for index, data in images])
        if description:
            (target / (self.name + ".xml")).write_bytes(description)
        archive(target / (self.name + "_ALL_Texts.zip"), self.texts(language))
        # The page looks its phrases up as it has them, with iDrive's Latin-1 signs. The Apps Manager recognizes the app
        # by its name in the menu.
        phrases = dict.fromkeys([self.labels()[0][1], *runtime(self.app)])
        lines = [phrase.encode("latin-1") + b"\t" + language.say(phrase).encode() + b"\n"
                 for phrase in phrases if language.say(phrase) != phrase]
        (target / "language").write_bytes(language.tag.encode() + b"\n" + b"".join(lines))


def make(app, style, folder, wanted):
    look = Look(app, style, folder)
    problems = [f"{app}: no translation of {text!r}" for text in untranslated(app)]
    for tag in wanted:
        language = Language(tag, app)
        look.pack(language)
        place = f"{tag} {app}{'/' + style if style else ''}"
        problems += [f"{place}: no translation of {text!r}" for text in sorted(language.missing)]
        problems += [f"{place}: {text!r} is {pixels} pixels too wide" for text, pixels in sorted(language.wide.items())]
        problems += [f"{place}: {text}" for text in sorted(language.touching)]
    return problems


def looks(only):
    for info in sorted((ROOT / "apps").glob("*/app.json")):
        app, folder = info.parent.name, PAYLOAD / info.parent.name
        if only not in (None, app) or not folder.is_dir():
            continue
        settings = json.loads(info.read_text(encoding="utf-8"))
        names = [entry["id"] for entry in settings.get("styles", [])]
        yield app, names[0] if names else settings.get("drawn"), folder
        for name in names[1:] + [name + "-manual" for name in names if settings.get("manualGearbox")]:
            yield app, name, folder / name


def main():
    parser = argparse.ArgumentParser(description="Add the languages to the staged apps.")
    parser.add_argument("--app")
    parser.add_argument("--language", choices=tags())
    args = parser.parse_args()
    wanted = [args.language] if args.language else tags()
    # a process for each look, as every look has a module called layout
    with ProcessPoolExecutor(max(1, os.cpu_count() - 1), multiprocessing.get_context("spawn"), max_tasks_per_child=1) as pool:
        jobs = [pool.submit(make, *look, wanted) for look in looks(args.app)]
        problems = 0
        for job in as_completed(jobs):
            problems += len(job.result())
            for problem in job.result():
                print(problem, flush=True)
    names = [{"id": tag, "name": json.loads((FOLDER / f"{tag}.json").read_text(encoding="utf-8"))["name"]} for tag in tags()]
    (PAYLOAD / "languages.json").write_text(json.dumps(names, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(f"{len(jobs)} looks in {len(wanted)} languages, {problems} problems")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
