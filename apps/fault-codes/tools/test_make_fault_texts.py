# SPDX-License-Identifier: GPL-3.0-only
# verify which titles the text file keeps and how it words them
from pathlib import Path
import sqlite3
import sys

sys.path.insert(0, str(Path(__file__).parent))
import make_fault_texts as texts

ROWS = [
    (0x12, 0x2FCF, "DME: Ambient-pressure sensor, plausibility"),
    (0x12, 0x2FCF, "DDE: Ambient-pressure sensor,  plausibility"),
    (0x12, 0x0001, "DME: Driver / fuel-pump relay"),
    (0x12, 0x0001, "DME: Activation, ignition, cylinder 2"),
    (0x18, 0x5016, "EGS: Sensor supply voltage"),
    (0x29, 0x480B77, "DSC control unit: Vehicle does not match the coding"),
    (0x29, 0x5F15, "DSC: Temperature 85\u00b0C \u2013 too high\u00a0now"),
    (0x40, 0x1234, "BDC: not one of the three units"),
]


def main():
    db = sqlite3.connect(":memory:")
    db.execute("create table fault_code (address integer, code integer, title text)")
    db.executemany("insert into fault_code values (?, ?, ?)", ROWS)
    kept, dropped = texts.table(db)
    assert kept[0x12, 0x2FCF] == "Ambient-pressure sensor, plausibility"
    assert (0x12, 0x0001) not in kept and dropped[0x12] == 1
    assert kept[0x18, 0x5016] == "Sensor supply voltage"
    assert kept[0x29, 0x480B77] == "Vehicle does not match the coding"
    assert kept[0x29, 0x5F15] == "Temperature 85 degC - too high now"
    assert not any(ecu == 0x40 for ecu, _ in kept)
    assert texts.lines(kept)[0] == "12 002FCF Ambient-pressure sensor, plausibility\n"
    assert all(line.isascii() for line in texts.lines(kept))
    long = texts.lines({(0x12, 1): "x" * 600})[0]
    assert len(long) == 10 + texts.MAX_TITLE + 1 and len(long) <= 512
    print("fault texts verified")


if __name__ == "__main__":
    main()
