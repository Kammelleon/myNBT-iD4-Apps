# SPDX-License-Identifier: GPL-3.0-only
# turn a local copy of a fault title database into the text file of the Fault codes app
import argparse
import collections
from pathlib import Path
import re
import sqlite3
import sys

ROOT = Path(__file__).resolve().parents[3]
UNITS = {0x12: "DME", 0x18: "EGS", 0x29: "DSC"}
PREFIX = re.compile(r"^(?:DME|DDE|EGS|DSC)(?: control unit| unit)?\s*:\s*", re.I)
# page/texts.hpp keeps 399 characters of a title and reads 512 bytes of a line
MAX_TITLE = 399
ASCII = {"\u00b0": " deg", "\u00b2": "2", "\u2013": "-", "\u2019": "'", "\u00c4": "Ae", "\u00fc": "ue"}


# the unit is shown beside the code, so its name in front of the title is dropped
def clean(title):
    text = PREFIX.sub("", title.strip())
    text = "".join(ASCII.get(char, char) for char in text)
    return re.sub(r"\s+", " ", re.sub(r"[^\x20-\x7e]", " ", text)).strip()


# a code keeps its title only when every variant of the control unit words it the same, apart from case
def table(db):
    wordings = collections.defaultdict(collections.Counter)
    marks = ",".join("?" * len(UNITS))
    for ecu, code, title in db.execute(f"select address, code, title from fault_code where address in ({marks})",
                                       list(UNITS)):
        text = clean(title)
        if text:
            wordings[ecu, code][text] += 1
    kept, dropped = {}, collections.Counter()
    for key, counter in wordings.items():
        if len({text.lower() for text in counter}) == 1:
            kept[key] = counter.most_common(1)[0][0]
        else:
            dropped[key[0]] += 1
    return kept, dropped


def lines(kept):
    return [f"{ecu:02X} {code:06X} {text[:MAX_TITLE].rstrip()}\n" for (ecu, code), text in sorted(kept.items())]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("database", type=Path, help="SQLite file with fault_code(address, code, title)")
    parser.add_argument("--out", type=Path, default=ROOT / "build/fault-codes/fault_texts.txt")
    args = parser.parse_args()
    if ROOT / "build" not in args.out.resolve().parents:
        parser.error("--out must be under build/ in the repository: the texts are not for git")
    db = sqlite3.connect(f"file:{args.database.resolve()}?mode=ro&immutable=1", uri=True)
    kept, dropped = table(db)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text("".join(lines(kept)), encoding="ascii")
    for ecu, name in UNITS.items():
        count = sum(1 for key in kept if key[0] == ecu)
        print(f"{name} 0x{ecu:02X}: {count} codes kept, {dropped[ecu]} dropped as worded differently per variant")
    print(f"{args.out}: {args.out.stat().st_size:,} bytes")


if __name__ == "__main__":
    sys.dont_write_bytecode = True
    main()
