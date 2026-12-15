#!/usr/bin/env python3
"""Add or update fully verified shaders in recovered.tsv: record.py [--equiv] NAME FXC [NAME FXC ...]
(FXC relative to materialsystem/stdshaders). The level is exact, or equivalent with --equiv."""
import sys
from pathlib import Path

TSV = Path(__file__).resolve().parent / "recovered.tsv"
lines = TSV.read_text().splitlines()
header = [l for l in lines if l.startswith("#")]
rows = {l.split("\t")[0]: l for l in lines if l.strip() and not l.startswith("#")}
args = sys.argv[1:]
level = "exact"
if args[:1] == ["--equiv"]:
    level, args = "equivalent", args[1:]
for name, fxc in zip(args[::2], args[1::2]):
    rows[name] = f"{name}\tmaterialsystem/stdshaders/{fxc}\t{level}"
TSV.write_text("\n".join(header + [rows[k] for k in sorted(rows)]) + "\n")
