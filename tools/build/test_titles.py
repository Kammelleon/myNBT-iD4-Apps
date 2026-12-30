# SPDX-License-Identifier: GPL-3.0-only
# every title of a page with a toolbar has its margin, in every look and language of build/payload
# usage, after the build: python tools/build/test_titles.py
from pathlib import Path
import sys
import unittest
from zipfile import ZipFile

sys.path.insert(0, str(Path(__file__).resolve().parent))
from idrive_page import REPOSITORY, TOOLBAR_TITLE_MARGIN, toolbar_titles
from language import tags


class Titles(unittest.TestCase):
    def test_built_titles(self):
        looks = list((REPOSITORY / "build/payload").glob("**/*_ALL_Texts.zip"))
        looks = [path for path in looks if "languages" not in path.parts]
        self.assertTrue(looks, "build the payload first")
        toolbar_looks = 0
        for english in looks:
            name = english.name.removesuffix("_ALL_Texts.zip")
            titles = toolbar_titles(english.with_name(name + ".xml"))
            toolbar_looks += bool(titles)
            translated = [english.parent / "languages" / tag / english.name for tag in tags()]
            self.assertTrue(all(path.exists() for path in translated), english)
            for path in [english, *translated]:
                with ZipFile(path) as texts:
                    for member in texts.namelist():
                        lines = texts.read(member).decode().splitlines()[1:]
                        for number, _, text in (line.partition("=") for line in lines):
                            padded = text.startswith(TOOLBAR_TITLE_MARGIN)
                            self.assertEqual(padded, int(number) in titles, (path, member, number, text))
        self.assertGreater(toolbar_looks, 0)


if __name__ == "__main__":
    unittest.main()
