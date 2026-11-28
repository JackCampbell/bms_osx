#!/usr/bin/env python3
"""Carry the recorded MSL corpus over the rewriter change of 789d646c5 (vertex colours saturated at output):
apply exactly that substitution to each vertex shader's MSL, re-hash it (FNV-1a 64, as tometal), rename.
usage: corpus_saturate.py <old corpus> <new corpus>"""
import os, shutil, sys
from pathlib import Path
OLD = "\ttogl_out.gl_FrontColor = gl_FrontColor;\n\ttogl_out.gl_FrontSecondaryColor = gl_FrontSecondaryColor;\n"
NEW = "\ttogl_out.gl_FrontColor = saturate( gl_FrontColor );\n\ttogl_out.gl_FrontSecondaryColor = saturate( gl_FrontSecondaryColor );\n"
def fnv(b):
    h = 1469598103934665603
    for x in b:
        h = ((h ^ x) * 1099511628211) & 0xFFFFFFFFFFFFFFFF
    return h
src, dst = Path(sys.argv[1]), Path(sys.argv[2])
dst.mkdir(parents=True, exist_ok=True)
changed = same = 0
for f in sorted(src.glob("*_??.metal")):
    raw = f.read_bytes(); nl = raw.index(b"\n"); head, msl = raw[:nl + 1], raw[nl + 1:]
    assert f"{fnv(msl):016x}" == f.name.split("_")[0], f.name
    text = msl.decode()
    if f.name.endswith("_vs.metal") and OLD in text:
        assert text.count(OLD) == 1, f.name
        new = text.replace(OLD, NEW).encode()
        (dst / f"{fnv(new):016x}_vs.metal").write_bytes(head + new); changed += 1
    else:
        shutil.copyfile(f, dst / f.name); same += 1
print(f"{changed} vertex shaders rewritten, {same} unchanged -> {dst}")
