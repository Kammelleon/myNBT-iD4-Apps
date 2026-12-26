# SPDX-License-Identifier: GPL-3.0-only
# build platform/ecu-profiles/profiles.json from the SG_FUNKTIONEN tables of the diagnostic descriptions
# usage: python tools/profiles/make_profiles.py <folder with <TABLE>.md files>
import argparse
import json
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[2]
PROFILES = ROOT / "platform/ecu-profiles"
WIDTHS = {"char": 1, "int": 2, "integer": 2, "long": 4}
UNITS = {"gradc": "c", "degc": "c", "°c": "c", "1/min": "rpm", "u/min": "rpm"}
# what one unit of the table is worth in the unit an app asks for
FACTORS = {("bar", "mpa"): 0.1, ("hpa", "mpa"): 0.0001, ("kpa", "hpa"): 10}


def rows(text):
    """the SG_FUNKTIONEN rows as dictionaries keyed by the table's own column names"""
    start = text.find("### SG_FUNKTIONEN")
    if start < 0:
        return []
    lines = []
    for line in text[start:].split("\n")[1:]:
        if line.startswith("### "):
            break
        if line.startswith("|"):
            lines.append(line)
    if len(lines) < 2:
        return []
    names = [cell.strip() for cell in lines[0].strip("|").split("|")]
    return [dict(zip(names, (cell.strip() for cell in line.strip("|").split("|")))) for line in lines[2:]]


def number(text):
    text = text.replace(",", ".")
    return float(text) if re.fullmatch(r"-?\d+(\.\d+)?([eE]-?\d+)?", text) else None


def unit(text):
    key = text.lower().replace(" ", "")
    return UNITS.get(key, key)


def encoding(row):
    """width, signedness and the scale of a row, or None for types a reader cannot decode"""
    kind = row.get("DATENTYP", "").lower().split()
    if not kind or kind[-1] not in WIDTHS:
        return None
    signed = kind[0] != "unsigned"
    # an empty DIV or ADD cell means 1 and 0, an empty MUL of a status word 1
    fields = [row.get(key, "-") for key in ("MUL", "DIV", "ADD")]
    empty = (1.0 if unit(row.get("EINHEIT", "")) == "hex" else None, 1.0, 0.0)
    mul, div, add = (number(field) if field not in ("-", "") else default for field, default in zip(fields, empty))
    if mul is None or div in (None, 0.0) or add is None:
        return None
    return {"bytes": WIDTHS[kind[-1]], "signed": signed, "mul": mul, "div": div, "add": add}


def signal(row):
    """the control unit's own name of a reading; newer tables add _msg to it"""
    return row.get("LABEL", "").removesuffix("_msg")


def candidates(table_rows, value):
    """the rows of a value, by the unit's own signal names or, where a table has none, by its result names"""
    for column, names in ((signal, value.get("signals", [])), (lambda row: row.get("RESULTNAME"), value.get("results", []))):
        for name in names:
            for row in table_rows:
                if column(row) == name and re.fullmatch(r"0x[0-9A-Fa-f]{4}", row.get("ID", "")):
                    yield row


def read_value(table, key, value, table_rows, did):
    """the first row of a value; a row that cannot be decoded is an error and never skipped for the next one"""
    row = next((row for row in candidates(table_rows, value) if did in (None, row["ID"][2:].upper())), None)
    if row is None:
        return None
    coded, found, wanted = encoding(row), unit(row.get("EINHEIT", "").strip("-")), value.get("unit", "")
    factor = 1 if found == wanted else FACTORS.get((found, wanted))
    if not coded or factor is None:
        raise SystemExit(f"{table} {key}: {row['ID']} has unit {found!r} and type {row.get('DATENTYP')!r}")
    if factor != 1:
        coded["mul"] = float(f"{coded['mul'] * factor:.12g}")
    source = signal(row).strip("-") or row["RESULTNAME"]
    return {"did": row["ID"][2:].upper(), **coded, "unit": wanted, "source": source}


def inside_job(table, key, value, text):
    """a percentage that is one byte of the reply of a job; the byte is counted from 0"""
    start = text.find(f"### {value['job']}\n")
    if start < 0:
        return None
    section = text[start:].split("\n### ")[0]
    did = re.search(r"^0x22([0-9A-Fa-f]{4}) ", section, re.M)
    row = re.search(rf"^\| {re.escape(value['result'])} \|.*$", section, re.M)
    place = row and re.search(r"(\w+\[(\d+)\]) 1BYTE_in_0bis255prozent ", row[0])
    if not did or not place or value.get("unit") != "%":
        raise SystemExit(f"{table} {key}: cannot read {value['result']} of {value['job']}")
    return {"did": did[1].upper(), "bytes": 1, "signed": False, "mul": 1.0, "div": 1.0, "add": 0.0, "unit": "%",
            "source": place[1], "at": int(place[2])}


def profile(table, text, values, ecu, absent, chosen, has):
    table_rows = rows(text)
    found = {}
    for key, value in values.items():
        if value["ecu"] != ecu or key in absent or value.get("needs", has) != has:
            continue
        reading = (inside_job(table, key, value, text) if "job" in value else
                   read_value(table, key, value, table_rows, chosen.get(key)))
        if reading:
            found[key] = reading
        elif not value.get("optional"):
            raise SystemExit(f"{table} {key}: no such reading; add it to values.json or give the reason in tables.json")
    return {"ecu": ecu, "values": found}


def main():
    parser = argparse.ArgumentParser(description="Generate DID profiles from diagnostic table descriptions")
    parser.add_argument("folder", type=Path)
    args = parser.parse_args()
    values = json.loads((PROFILES / "values.json").read_text(encoding="utf-8"))["values"]
    listed = json.loads((PROFILES / "tables.json").read_text(encoding="utf-8"))
    result = {}
    for name, ecu in sorted(listed["tables"].items()):
        text = (args.folder / (name.lower() + ".md")).read_text(encoding="utf-8")
        result[name] = profile(name, text, values, ecu, listed["absent"].get(name, {}),
                               listed["chosen"].get(name, {}), "filter" if name in listed["filter"] else None)
        if name in listed["indirect"]:
            result[name]["direct"] = False
    out = {"comment": "Generated by tools/profiles/make_profiles.py from the tables listed in tables.json.",
           "profiles": result}
    (PROFILES / "profiles.json").write_text(json.dumps(out, indent=1, ensure_ascii=False) + "\n", encoding="utf-8")
    for name, entry in result.items():
        print(f"{name}: {len(entry['values'])} values")


if __name__ == "__main__":
    main()
