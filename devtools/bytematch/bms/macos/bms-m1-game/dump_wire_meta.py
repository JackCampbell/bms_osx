#!/usr/bin/env python3
"""Dump CRC-relevant SendTable and datamap metadata.

Native in-memory offsets are dropped. The comparison is names, types, flags,
bit counts, ranges, array counts and (for datamaps) the declared field size
used as a proxy width. That is the surface SendTable_ComputeCRC hashes plus
the save-field kinds.

usage:
  dump_wire_meta.py extract <compat.json> <out.json>
  dump_wire_meta.py compare <i386.json> <other.json>
  dump_wire_meta.py scan-source <game-root> <out.json>
"""

import argparse
import json
import re
import sys
from collections import OrderedDict
from pathlib import Path


SENDPROP_RE = re.compile(
    r'\b(SendProp\w+|RecvProp\w+)\s*\(\s*([^)]*)\)',
    re.S,
)
DEFINE_FIELD_RE = re.compile(
    r'\b(DEFINE_(?:FIELD|KEYFIELD|ARRAY|AUTO_ARRAY|GLOBAL_FIELD|CUSTOM_FIELD|'
    r'INPUT|OUTPUT|FUNCTION|EMBEDDED))\s*\(\s*([^)]*)\)',
    re.S,
)


def send_prop_record(prop):
    return OrderedDict([
        ("name", prop.get("name")),
        ("type", prop.get("type")),
        ("bits", prop.get("bits")),
        ("low", prop.get("low")),
        ("high", prop.get("high")),
        ("flags", prop.get("flags")),
        ("elements", prop.get("elements")),
        ("table", prop.get("table")),
    ])


def datamap_field_record(field):
    return OrderedDict([
        ("name", field.get("name")),
        ("type", field.get("type")),
        ("count", field.get("count")),
        ("flags", field.get("flags")),
        ("size", field.get("size")),
        ("external", field.get("externalName") or field.get("external")),
    ])


def extract_compat(path):
    data = json.loads(path.read_text())
    sendtables = []
    for table in data.get("sendtables") or data.get("recvtables") or []:
        sendtables.append(OrderedDict([
            ("name", table.get("name")),
            ("nprops", table.get("nprops") or len(table.get("props") or [])),
            ("props", [send_prop_record(p) for p in table.get("props") or []]),
        ]))
    datamaps = []
    for dm in data.get("datamaps") or []:
        datamaps.append(OrderedDict([
            ("cls", dm.get("cls") or dm.get("name")),
            ("base", dm.get("base")),
            ("fields", [datamap_field_record(f) for f in dm.get("fields") or []]),
        ]))
    sendtables.sort(key=lambda t: t["name"] or "")
    datamaps.sort(key=lambda t: t["cls"] or "")
    return OrderedDict([
        ("source", str(path)),
        ("sendtables", sendtables),
        ("datamaps", datamaps),
    ])


def compare_lists(old, new, key):
    old_map = {row[key]: row for row in old if row.get(key)}
    new_map = {row[key]: row for row in new if row.get(key)}
    missing = sorted(set(old_map) - set(new_map))
    extra = sorted(set(new_map) - set(old_map))
    changed = []
    for name in sorted(set(old_map) & set(new_map)):
        if old_map[name] != new_map[name]:
            changed.append(name)
    return missing, extra, changed


def compare(i386, other):
    st_m, st_e, st_c = compare_lists(i386["sendtables"], other["sendtables"], "name")
    dm_m, dm_e, dm_c = compare_lists(i386["datamaps"], other["datamaps"], "cls")
    return OrderedDict([
        ("sendtables_missing", st_m),
        ("sendtables_extra", st_e),
        ("sendtables_changed", st_c),
        ("datamaps_missing", dm_m),
        ("datamaps_extra", dm_e),
        ("datamaps_changed", dm_c),
    ])


def scan_source(root):
    root = Path(root)
    send = []
    fields = []
    for path in sorted(root.rglob("*")):
        if path.suffix not in {".cpp", ".h"}:
            continue
        try:
            text = path.read_text(encoding="latin-1")
        except OSError:
            continue
        rel = str(path.relative_to(root))
        for match in SENDPROP_RE.finditer(text):
            send.append(OrderedDict([
                ("file", rel),
                ("kind", match.group(1)),
                ("args", re.sub(r"\s+", " ", match.group(2).strip())[:240]),
            ]))
        for match in DEFINE_FIELD_RE.finditer(text):
            fields.append(OrderedDict([
                ("file", rel),
                ("kind", match.group(1)),
                ("args", re.sub(r"\s+", " ", match.group(2).strip())[:240]),
            ]))
    return OrderedDict([
        ("source", str(root)),
        ("sendprop_sites", send),
        ("datamap_sites", fields),
    ])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="cmd", required=True)
    ex = sub.add_parser("extract")
    ex.add_argument("compat_json", type=Path)
    ex.add_argument("out_json", type=Path)
    cmp_ = sub.add_parser("compare")
    cmp_.add_argument("i386_json", type=Path)
    cmp_.add_argument("other_json", type=Path)
    scan = sub.add_parser("scan-source")
    scan.add_argument("game_root", type=Path)
    scan.add_argument("out_json", type=Path)
    args = parser.parse_args()
    if args.cmd == "extract":
        data = extract_compat(args.compat_json)
        args.out_json.write_text(json.dumps(data, indent=2) + "\n")
        print("sendtables", len(data["sendtables"]), "datamaps", len(data["datamaps"]))
    elif args.cmd == "compare":
        left = json.loads(args.i386_json.read_text())
        right = json.loads(args.other_json.read_text())
        diff = compare(left, right)
        json.dump(diff, sys.stdout, indent=2)
        sys.stdout.write("\n")
        bad = any(diff[k] for k in diff)
        sys.exit(1 if bad else 0)
    else:
        data = scan_source(args.game_root)
        args.out_json.write_text(json.dumps(data, indent=2) + "\n")
        print("sendprop_sites", len(data["sendprop_sites"]),
              "datamap_sites", len(data["datamap_sites"]))


if __name__ == "__main__":
    main()
