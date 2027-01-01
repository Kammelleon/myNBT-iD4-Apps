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
UNITS = {"gradc": "c", "degc": "c", "°c": "c", "1/min": "rpm", "u/min": "rpm", "mg/hub": "mg/stroke"}
# the cylinders in the order they fire, which the tables count from 0
FIRING = {4: (1, 3, 4, 2), 6: (1, 5, 3, 6, 2, 4), 8: (1, 5, 4, 8, 6, 3, 7, 2)}
# V8 engines with a master and a slave unit (address 13). Taken from the knock and ignition rows of their tables; which
# value is which cylinder is not confirmed in a car: each unit gives its own bank in firing order (1 4 3 2 and 5 8 6 7)
# under the first four places
TWO_UNITS = {"S63TU_R0"}
ROUGHNESS = re.compile(r"(?:\[(\d)\] ?)?Laufunruhe Zylinder (?:logisch \d, physikalisch )?(\d)")
# what one unit of the table is worth in the unit an app asks for
FACTORS = {("bar", "mpa"): 0.1, ("hpa", "mpa"): 0.0001, ("kpa", "hpa"): 10}


def rows(text, table="SG_FUNKTIONEN"):
    """the rows of a table as dictionaries keyed by the table's own column names"""
    start = text.find(f"### {table}\n")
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
    # some tables leave the unit of a reading out
    factor = 1 if found == wanted or (not found and value.get("unstated")) else FACTORS.get((found, wanted))
    if not coded or factor is None:
        raise SystemExit(f"{table} {key}: {row['ID']} has unit {found!r} and type {row.get('DATENTYP')!r}")
    if factor != 1:
        coded["mul"] = float(f"{coded['mul'] * factor:.12g}")
    source = signal(row).strip("-") or row["RESULTNAME"]
    return {"did": row["ID"][2:].upper(), **coded, "unit": wanted, "source": source}


def cylinder(table, key, value, table_rows):
    """how unevenly one cylinder turns the engine; a table without the place in the firing order names no cylinder for sure"""
    found = {}
    for row in table_rows:
        named = ROUGHNESS.fullmatch(row.get("INFO", ""))
        place = named and (named[1] or re.sub(r"ER_CYL\[(\d)\]", r"\1", signal(row)))
        if named and place.isdigit():
            found[int(place)] = int(named[2]), row
    if not found or unit(found[0][1]["EINHEIT"]) != value["unit"]:
        return None
    if [found[i][0] for i in sorted(found)] != list(FIRING.get(len(found), ())):
        raise SystemExit(f"{table} {key}: the cylinders are not in the firing order")
    wanted, unit_of = value["cylinder"], {}
    if table in TWO_UNITS:
        bank = [number for number in FIRING[8] if (number > 4) == (wanted > 4)]
        unit_of = {"ecu": "13"} if wanted > 4 else {}
        row = found[bank.index(wanted)][1]
    else:
        row = next((row for number, row in found.values() if number == wanted), None)
    return row and {**unit_of, "did": row["ID"][2:].upper(), **encoding(row), "unit": value["unit"],
                    "source": signal(row)}


def block(table, key, value, table_rows, text):
    """a value in the long reply of one request; its place follows from the results listed before it"""
    for row in table_rows:
        fields = rows(text, row.get("RES_TABELLE", "").upper()) if row.get("SERVICE") == "22" else []
        at = 0
        for field in fields:
            if field["RESULTNAME"] in value["block"]:
                coded = encoding(field)
                if not coded or unit(field["EINHEIT"]) != value.get("unit", "") or field["L/H"] != "high":
                    raise SystemExit(f"{table} {key}: {field['RESULTNAME']} cannot be decoded")
                return {"did": row["ID"][2:].upper(), "at": at, **coded, "unit": value["unit"], "source": field["RESULTNAME"]}
            width = WIDTHS.get(field["DATENTYP"].split()[-1].lower())
            if not width:
                break
            at += width
    return None


def part(table, key, value, text):
    """a value at a place inside the long reply of a job, once the limits that the job states agree with its scale"""
    inside, wide = value["inside"], 256 ** value["inside"]["bytes"]
    job = text.find(f"\n### {inside['job']}\n")
    found = re.search(re.escape(inside["result"]) + r" \|.*?Min: (\S+) Max: (\S+)", text[job:]) if job >= 0 else None
    raws = (-wide // 2, wide // 2 - 1) if inside["signed"] else (0, wide - 1)
    limits = [raw * inside["mul"] + inside["add"] for raw in raws]
    if f"0x22{inside['did']} {inside['job']}" not in text or not found or any(
            abs(limit - float(stated)) > 0.001 for limit, stated in zip(limits, found.groups())):
        raise SystemExit(f"{table} {key}: {inside['job']} is not the one that values.json describes")
    coded = {name: inside[name] for name in ("did", "at", "bytes", "signed", "mul")}
    return {**coded, "div": 1.0, "add": inside["add"], "unit": value.get("unit", ""), "source": inside["job"]}


def profile(table, text, values, ecu, absent, chosen, has, direct):
    table_rows = rows(text)
    found = {}
    for key, value in values.items():
        if value["ecu"] != ecu or key in absent or value.get("needs", has) != has:
            continue
        # the temporary list takes single values only, so units that need it give their own rows
        reading = part(table, key, value, text) if direct and "inside" in value else \
            read_value(table, key, value, table_rows, chosen.get(key))
        if not reading and "block" in value:
            reading = block(table, key, value, table_rows, text)
        if "cylinder" in value:
            reading = cylinder(table, key, value, table_rows)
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
                               listed["chosen"].get(name, {}), "filter" if name in listed["filter"] else None,
                               name not in listed["indirect"])
        if name in listed["indirect"]:
            result[name]["direct"] = False
    out = {"comment": "Generated by tools/profiles/make_profiles.py from the tables listed in tables.json.",
           "profiles": result}
    (PROFILES / "profiles.json").write_text(json.dumps(out, indent=1, ensure_ascii=False) + "\n", encoding="utf-8")
    for name, entry in result.items():
        print(f"{name}: {len(entry['values'])} values")


if __name__ == "__main__":
    main()
