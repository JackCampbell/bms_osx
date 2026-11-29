#!/usr/bin/env python3
"""tometal's shipped pipeline archive: the recorded pipelines compiled ahead of time for every Apple GPU family.

usage: pipeline_archive.py <tometal_pipelines.bin> <air dir> <out dir> <work dir>
                           [--archs a,b,...] [--min-macos 11.0]

A Metal pipeline (shaders plus vertex layout, targets and blend) is compiled from AIR to GPU code when the game
first needs it: 20-150 ms each, hundreds on a first launch. Xcode's metal-tt does that compile offline from a
pipeline script (.mtlp-json) for named GPU architectures and writes a binary archive, which tometal hands to
Metal at runtime (bin/tometal_pipelines.metalarchive; MTLPipelineOptionFailOnBinaryArchiveMiss tells a hit from
a miss, and a miss falls back to the local archive and a background compile).

1. Each recipe shader gets a library of its own, linked from the AIR build_metallib.py compiled for the shipped
   libraries (<air dir>/<hash>.air, the same bitcode): metal-tt embeds every library a script names in every
   architecture's slice, and the 16 shipped libraries are 150 MB.
2. One render pipeline per recipe, written as tometal's DescriptorFromRecipe (mtlshaders.mm) builds it at
   runtime; the pixel shader specialised with its alpha-test function constant (index 0), as FragmentFunction
   does.
3. metal-tt for each architecture, grouped by the oldest macOS that has it (13.0 for M1/M2, later for newer
   families), one file per architecture: <out dir>/<arch>.metalarchive (about 20 MB each). tometal opens only
   the one named by its device's architecture (one fat file of all of them is 300 MB, and Metal reads the
   whole file when it opens an archive: 30 s from a USB hard disk). --archs limits the architectures (tests).

Must match DescriptorFromRecipe: vertex attributes and layouts (step function Constant for the default-attribute
buffer), colour formats, write masks, blend factors (MtlBlendFactor with its no-alpha-target rules), depth and
stencil formats, sample count and alpha to coverage. A difference only costs hits, never correctness: Metal
then reports a miss and the pipeline is compiled on the Mac.
"""
import argparse
import concurrent.futures
import json
import re
import shutil
import struct
import subprocess
import sys
from pathlib import Path

RECIPE = struct.Struct("<QQ4I2I16I16H16B8H8B4B4B6BBB")
SDK_HEADERS = Path("/Applications/Xcode.app/Contents/Developer/Platforms/MacOSX.platform/Developer/SDKs/"
                   "MacOSX.sdk/System/Library/Frameworks/Metal.framework/Versions/A/Headers")
MACOS_STEPS = ["13.0", "14.0", "15.0", "26.0"]

# D3DBLEND -> MTLBlendFactor (MtlBlendFactor in mtldevice.mm).
D3DBLEND = {1: "Zero", 2: "One", 3: "SourceColor", 4: "OneMinusSourceColor", 5: "SourceAlpha",
            6: "OneMinusSourceAlpha", 7: "DestinationAlpha", 8: "OneMinusDestinationAlpha", 9: "DestinationColor",
            10: "OneMinusDestinationColor", 11: "SourceAlphaSaturated"}
D3DBLEND_RGBONLY = {7: "One", 8: "Zero", 11: "Zero"}
D3DBLENDOP = {1: "Add", 2: "Subtract", 3: "ReverseSubtract", 4: "Min", 5: "Max"}


FORMAT_BYTES = {"Float": 4, "Float2": 8, "Float3": 12, "Float4": 16, "UChar4": 4, "UChar4Normalized": 4, "Short2": 4,
                "Char4": 4, "Char4Normalized": 4, "Short4": 8, "Half2": 4, "Half4": 8}


def enum_names(header, prefix):
    text = (SDK_HEADERS / header).read_text()
    # Some are declared with an availability macro before the value: MTLPixelFormatDepth32Float_Stencil8 API_AVAILABLE(...) = 260.
    return {int(v): n for n, v in re.findall(r"\b" + prefix + r"([A-Za-z0-9_]+)[^=\n;]*?=\s*(\d+)", text)}


def read_recipes(path):
    data = Path(path).read_bytes()
    magic, version, size = struct.unpack_from("<III", data)
    if (magic, version, size) != (0x504C544D, 1, RECIPE.size):
        sys.exit(f"{path}: not a version 1 pipeline list of {RECIPE.size}-byte records")
    return [RECIPE.unpack_from(data, 12 + i * size) for i in range((len(data) - 12) // size)]


def blend_factor(f, rgb_only):
    return (D3DBLEND_RGBONLY.get(f) if rgb_only else None) or D3DBLEND.get(f, "One")


def pipeline(r, pix, vtx, specialised):
    vs, ps = r[0], r[1]
    color, depth, stencil = r[2:6], r[6], r[7]
    afmt, aoff, abuf = r[8:24], r[24:40], r[40:56]
    lstride, lstep = r[56:64], r[64:72]
    wmask = r[72:76]
    alpha_test, samples, a2c, blend = r[76:80]
    src_rgb, dst_rgb, op_rgb, src_a, dst_a, op_a = r[80:86]
    rgb_only = r[86]
    attrs = []
    for a in range(31):
        if a < 16 and afmt[a]:
            attrs.append({"format": vtx[afmt[a]], "offset": aoff[a], "buffer_index": abuf[a]})
        else:
            attrs.append({"format": "Invalid", "offset": 0, "buffer_index": 0})
    # DescriptorFromRecipe: a stream whose attributes do not fit in its stride (shaderapi's all-zero flex stream)
    # is read as a constant, its stride covering the attributes.
    ends = [0] * 8
    for a in range(16):
        if afmt[a] and abuf[a] < 8:
            ends[abuf[a]] = max(ends[abuf[a]], aoff[a] + FORMAT_BYTES.get(vtx[afmt[a]], 16))
    layouts = []
    for b in range(31):
        step = lstep[b] if b < 8 else 0
        if step:
            constant = step == 2 or (lstride[b] and ends[b] > lstride[b])
            stride = (ends[b] + 3) & ~3 if constant and step != 2 else lstride[b]
            layouts.append({"step_function": "Constant" if constant else "PerVertex", "step_rate": 0 if constant else 1,
                            "stride": stride})
        else:
            layouts.append({"step_function": "PerVertex", "step_rate": 1, "stride": 0})
    cas = []
    for i in range(8):
        ca = {"pixel_format": "Invalid", "write_mask": "All", "blending_enabled": False,
              "alpha_blend_operation": "Add", "rgb_blend_operation": "Add",
              "destination_alpha_blend_factor": "Zero", "destination_rgb_blend_factor": "Zero",
              "source_alpha_blend_factor": "One", "source_rgb_blend_factor": "One"}
        if i < 4 and color[i]:
            m = wmask[i]
            mask = (8 if m & 1 else 0) | (4 if m & 2 else 0) | (2 if m & 4 else 0) | (1 if m & 8 else 0)
            ca["pixel_format"] = pix[color[i]]
            ca["write_mask"] = "All" if mask == 15 else mask
            if blend:
                ro = (rgb_only >> i) & 1
                ca.update({"blending_enabled": True, "source_rgb_blend_factor": blend_factor(src_rgb, ro),
                           "destination_rgb_blend_factor": blend_factor(dst_rgb, ro), "rgb_blend_operation": D3DBLENDOP.get(op_rgb, "Add"),
                           "source_alpha_blend_factor": blend_factor(src_a, ro), "destination_alpha_blend_factor": blend_factor(dst_a, ro),
                           "alpha_blend_operation": D3DBLENDOP.get(op_a, "Add")})
        cas.append(ca)
    label = f"s{ps:016x}{1 if alpha_test else 0}"
    specialised[label] = (ps, 1 if alpha_test else 0)
    return {"vertex_function": f"alias:r#togl_{vs:016x}", "fragment_function": f"alias:{label}#togl_{ps:016x}",
            "vertex_descriptor": {"attributes": attrs, "layouts": layouts},
            "rasterization_enabled": True, "alpha_to_coverage_enabled": bool(a2c), "alpha_to_one_enabled": False,
            "raster_sample_count": max(1, samples), "color_attachments": cas,
            "depth_attachment_pixel_format": pix[depth] if depth else "Invalid",
            "stencil_attachment_pixel_format": pix[stencil] if stencil else "Invalid"}


def layout_valid(p):
    # metal-tt checks what the Metal runtime does not: every attribute inside its buffer's stride. A recorded
    # stream with a smaller stride than its declaration (seen in the int27 list) is left to the runtime.
    lay = p["vertex_descriptor"]["layouts"]
    for at in p["vertex_descriptor"]["attributes"]:
        if at["format"] == "Invalid":
            continue
        stride = lay[at["buffer_index"]]["stride"]
        if stride and at["offset"] + FORMAT_BYTES.get(at["format"], 16) > stride:
            return False
    return True


def fragment_writes_colour(p):
    # tometal's ArchiveSafe: a pipeline that writes no colour has no fragment stage in an archive.
    return any(ca["pixel_format"] != "Invalid" and ca["write_mask"] != 0 for ca in p["color_attachments"])


def available_archs(version):
    out = subprocess.run(["xcrun", "applegpu-nt", "-available-archs", "macos", version], capture_output=True, text=True).stdout
    return [a for a in out.split() if a.startswith("applegpu_")]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("recipes")
    ap.add_argument("air", type=Path)
    ap.add_argument("out", type=Path, help="directory for <arch>.metalarchive")
    ap.add_argument("work", type=Path)
    ap.add_argument("--archs", help="comma-separated architectures (default: every Apple GPU macOS has)")
    ap.add_argument("--min-macos", default="11.0", help="the AIR's deployment target (the shipped libraries')")
    a = ap.parse_args()
    work = a.work.resolve()
    shutil.rmtree(work, ignore_errors=True)
    work.mkdir(parents=True)
    pix = enum_names("MTLPixelFormat.h", "MTLPixelFormat")
    vtx = enum_names("MTLVertexDescriptor.h", "MTLVertexFormat")
    recipes = read_recipes(a.recipes)
    specialised, pipes, skipped, invalid = {}, [], 0, 0
    for r in recipes:
        p = pipeline(r, pix, vtx, specialised)
        if not fragment_writes_colour(p):
            skipped += 1
            continue
        if not layout_valid(p):
            invalid += 1
            continue
        pipes.append(p)
    hashes = sorted({r[0] for r in recipes} | {r[1] for r in recipes})
    missing = [h for h in hashes if not (a.air / f"{h:016x}.air").exists()]
    if missing:
        sys.exit(f"{len(missing)} of {len(hashes)} recipe shaders have no AIR in {a.air} (e.g. {missing[0]:016x})")
    # One small library per shader: metal-tt reports "cannot find private metadata" for some pixel shaders of
    # a library linked from many of them (the shipped libraries work, as do single-function ones).
    libs = work / "libs"
    libs.mkdir()

    def link(h):
        out = libs / f"{h:016x}.metallib"
        subprocess.run(["xcrun", "-sdk", "macosx", "metallib", "-o", str(out), str(a.air / f"{h:016x}.air")], check=True)
        return out
    with concurrent.futures.ThreadPoolExecutor(8) as ex:
        list(ex.map(link, hashes))
    for p in pipes:
        vs = p["vertex_function"].split("#")[1]
        p["vertex_function"] = f"alias:l{vs[5:]}#{vs}"
    used = {p["fragment_function"].split("#")[0][6:] for p in pipes}
    vs_used = {p["vertex_function"].split("#")[1][5:] for p in pipes}
    ps_used = {specialised[l][0] for l in used}
    script = {"libraries": {"paths": [{"label": f"l{h}", "path": str(libs / f"{h}.metallib")}
                                      for h in sorted(vs_used | {f"{x:016x}" for x in ps_used})],
                            "specialized_functions": [
                                {"label": label, "function": f"alias:l{ps:016x}#togl_{ps:016x}", "specialized_name": f"togl_{ps:016x}",
                                 "constant_values": [{"id_type": "FunctionConstantIndex", "id": {"data": 0},
                                                      "value_type": "ConstantBool", "value": {"data": bool(at)}}]}
                                for label, (ps, at) in sorted(specialised.items()) if label in used]},
              "pipelines": {"render_pipelines": pipes}}
    script_path = work / "tometal_pipelines.mtlp-json"
    script_path.write_text(json.dumps(script, indent=1))
    want = a.archs.split(",") if a.archs else None
    groups, seen = {}, set()
    for v in MACOS_STEPS:
        for arch in available_archs(v):
            if arch in seen or (want and arch not in want):
                continue
            seen.add(arch)
            groups.setdefault(v, []).append(arch)
    if not groups:
        sys.exit("metal-tt offers none of the requested architectures")
    a.out.mkdir(parents=True, exist_ok=True)
    for old in a.out.glob("*.metalarchive"):
        old.unlink()
    total = 0
    for v, archs in groups.items():
        part = work / f"part-{v}.metallib"
        cmd = ["xcrun", "metal-tt"] + [x for arch in archs for x in ("-arch", arch)] + ["-macos-version-min", v, str(script_path), "-o", str(part)]
        r = subprocess.run(cmd, capture_output=True, text=True)
        if r.returncode:
            sys.exit(f"metal-tt failed for {','.join(archs)} (macOS {v}):\n{r.stderr[-3000:]}")
        for arch in archs:
            dest = a.out / f"{arch}.metalarchive"
            if len(archs) == 1:
                shutil.copyfile(part, dest)
            else:
                subprocess.run(["xcrun", "metal-lipo", str(part), "-thin", arch, "-output", str(dest)], check=True)
            total += dest.stat().st_size
    archs = sorted(seen)
    print(f"{a.out}: {len(pipes)} pipelines ({skipped} without a colour write and {invalid} with an attribute past its "
          f"stride left out) for {len(archs)} GPU architectures ({', '.join(archs)}), {total / 1048576:.1f} MB")


if __name__ == "__main__":
    main()
