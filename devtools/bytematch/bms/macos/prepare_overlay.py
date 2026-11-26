#!/usr/bin/env python3
"""Prepare trial-only LP64 and SIMD header substitutions for Clang."""

import argparse
import json

from trial_compile import REFERENCE, ROOT, WORK

REFERENCE_HEADERS = (
    "public/tier0/platform.h",
    "public/tier0/memdbgon.h",
    "common/sse2neon.h",
)
SSE_INCLUDE = (
    '#if defined(__aarch64__)\n#include "sse2neon.h"\n'
    '#else\n#include <xmmintrin.h>\n#endif'
)
TRIAL_EDITS = {
    "public/mathlib/vector.h": (("#include <xmmintrin.h>", SSE_INCLUDE),),
    "public/mathlib/vector4d.h": (("#include <xmmintrin.h>", SSE_INCLUDE),),
    "public/mathlib/ssemath.h": (("#include <xmmintrin.h>", SSE_INCLUDE),),
    "public/mathlib/mathlib.h": (
        ("#elif defined( POSIX )\n\tdouble __cosr",
         "#elif defined(__aarch64__)\n\t*sine = sinf(radians);\n\t*cosine = cosf(radians);"
         "\n#elif defined( POSIX )\n\tdouble __cosr"),
        ("#if defined( PLATFORM_WINDOWS_PC64 )\n\tuint nRet",
         "#if defined(OSX)\n\treturn (uint32)llrintf(f);"
         "\n#elif defined( PLATFORM_WINDOWS_PC64 )\n\tuint nRet"),
    ),
    "public/tier1/convar.h": (
        ("(uint32)this", "(uint32)(uintptr_t)this"),
        ("(int)this", "(int)(uintptr_t)this"),
    ),
    "public/networkvar.h": (("(int)&((type*)0)->var", "(int)(size_t)&((type*)0)->var"),),
    "public/tier1/mempool.h": (
        ("return ((unsigned)*ppLeft) - ((unsigned)*ppRight);",
         "return ((uintptr_t)*ppLeft > (uintptr_t)*ppRight) - "
         "((uintptr_t)*ppLeft < (uintptr_t)*ppRight);"),
    ),
    "public/tier1/bitbuf.h": (("unsigned long", "uint32"), ("sizeof(long)", "sizeof(uint32)")),
}
DEEPER_EDITS = {
    "public/mathlib/mathlib.h": TRIAL_EDITS["public/mathlib/mathlib.h"] + (
        ("|| defined(__x86_64__)\n\treturn _mm_cvtss_si32",
         "|| defined(__x86_64__) || defined(__aarch64__)\n\treturn _mm_cvtss_si32"),
    ),
    "public/tier1/utlhash.h": (
        ("typedef int UtlHashFixedHandle_t;", "typedef intptr_t UtlHashFixedHandle_t;"),
    ),
}


def edit_scratch_copy(path, replacements, output, donor):
    source = donor.read_text(encoding="latin-1")
    for old, new in replacements:
        if old not in source:
            raise SystemExit(f"Trial substitution missing from {path}: {old}")
        source = source.replace(old, new)
    target = output / path
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text(source, encoding="latin-1")
    return target


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--deeper", action="store_true",
                        help="Also bypass the hash-handle, rounding and interlocked errors")
    parser.add_argument("--pch-ready", action="store_true",
                        help="Use the deeper overlay and adapt the refcount header to its API")
    args = parser.parse_args()
    name = "header-probe"
    if args.pch_ready:
        name += "-pch"
    elif args.deeper:
        name += "-deeper"
    output = WORK / name
    output.mkdir(exist_ok=False)
    donors = {path: REFERENCE / path for path in REFERENCE_HEADERS}
    platform = "public/tier0/platform.h"
    donors[platform] = edit_scratch_copy(platform, (), output, donors[platform])
    with donors[platform].open("a") as handle:
        handle.write("\n#ifndef IsPlatformOSX\n#define IsPlatformOSX() IsOSX()\n#endif\n")
    edits = dict(TRIAL_EDITS)
    if args.deeper or args.pch_ready:
        header = "public/tier0/threadtools.h"
        donors[header] = REFERENCE / header
        edits.update(DEEPER_EDITS)
    if args.pch_ready:
        edits["public/tier1/refcount.h"] = (
            ("ThreadInterlockedIncrement( (long *)p )", "ThreadInterlockedIncrement( p )"),
            ("ThreadInterlockedDecrement( (long *)p )", "ThreadInterlockedDecrement( p )"),
        )
    for path, replacements in edits.items():
        donors[path] = edit_scratch_copy(path, replacements, output, ROOT / path)
    entries = [{"type": "file", "name": str(ROOT / path), "external-contents": str(donor)}
               for path, donor in donors.items()]
    overlay = output / "overlay.json"
    overlay.write_text(json.dumps({"version": 0, "use-external-names": False,
                                   "roots": entries}, indent=2) + "\n")
    print(overlay)


if __name__ == "__main__":
    main()
