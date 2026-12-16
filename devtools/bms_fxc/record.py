#!/usr/bin/env python3
"""Add or update fully verified shaders in recovered.tsv: record.py [--equiv] [--d3dx D3DX] NAME FXC [NAME FXC ...]
(FXC relative to materialsystem/stdshaders). The level is exact, or equivalent with --equiv; --d3dx names the
compiler the match holds with when it is not retail's (see fxcclient.D3DX)."""
import sys
from pathlib import Path

TSV = Path(__file__).resolve().parent / "recovered.tsv"
lines = TSV.read_text().splitlines()
header = [l for l in lines if l.startswith("#")]
rows = {l.split("\t")[0]: l for l in lines if l.strip() and not l.startswith("#")}
args = sys.argv[1:]
level, d3dx = "exact", ""
if args[:1] == ["--equiv"]:
    level, args = "equivalent", args[1:]
if args[:1] == ["--d3dx"]:
    d3dx, args = "\t" + args[1], args[2:]
for name, fxc in zip(args[::2], args[1::2]):
    rows[name] = f"{name}\tmaterialsystem/stdshaders/{fxc}\t{level}{d3dx}"
TSV.write_text("\n".join(header + [rows[k] for k in sorted(rows)]) + "\n")
