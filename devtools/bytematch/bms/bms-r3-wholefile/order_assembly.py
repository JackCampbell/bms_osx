#!/usr/bin/env python3
"""Restore two scout i386 object layouts before assembling GCC output."""

import argparse
import re


def order_jobthread(assembly):
    # GNU as creates sections in first-use order. The thread destructor is
    # already in its own COMDAT section, so only its first use needs to move.
    global_dtor = re.search(r"^\s*\.section\s+\.text\._ZN17CGlobalThreadPoolD0Ev,.*$", assembly, re.M)
    job_dtor = re.search(r"^\s*\.section\s+\.text\._ZN10CJobThreadD2Ev,.*$", assembly, re.M)
    if not global_dtor or not job_dtor:
        raise ValueError("expected scout job-thread destructor sections")
    if job_dtor.start() < global_dtor.start():
        return assembly

    directive = job_dtor.group().replace(".section", ".pushsection", 1)
    start = global_dtor.start()
    return assembly[:start] + directive + "\n\t.popsection\n" + assembly[start:]


TEXTURE_CLASS = "_ZN18CTextureDictionary"
TEXTURE_METHODS = (
    "18GetShareableHandleEi",
    "24LoadShareableTextureLockEi",
    "35CompareExchangeShareableTextureLockEijj",
    "19SetSubTextureRGBAExEiiiPKhii11ImageFormat",
    "20UpdateSubTextureRGBAEiiiPKhii11ImageFormat",
)


def order_texture_dictionary(assembly):
    # Move each complete body with its alignment and unwind directives.
    names = [TEXTURE_CLASS + method for method in TEXTURE_METHODS]
    anchors = ["_ZNK18CTextureDictionary9IsValidIdEi"] + names
    boundaries = []
    for name in anchors:
        match = re.search(r"^\s*\.size\s+" + name + r",[^\n]*\n", assembly, re.M)
        if not match:
            raise ValueError("missing GCC function boundary for " + name)
        boundaries.append(match.end())
    if boundaries != sorted(boundaries):
        raise ValueError("unexpected texture dictionary function order")

    bodies = []
    for begin, end, name in zip(boundaries, boundaries[1:], names):
        body = assembly[begin:end]
        definitions = re.findall(r"^\s*\.type\s+(\S+),\s*@function\s*$", body, re.M)
        if definitions != [name]:
            raise ValueError("unexpected assembly between texture dictionary functions")
        bodies.append(body)

    return (
        assembly[:boundaries[0]]
        + "".join(bodies[index] for index in (2, 1, 0, 4, 3))
        + assembly[boundaries[-1]:]
    )


def main():
    reorder = {
        "jobthread": order_jobthread,
        "texture-dictionary": order_texture_dictionary,
    }
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("object", choices=sorted(reorder))
    parser.add_argument("input", help="assembly produced by GCC 4.8.4 with -S")
    parser.add_argument("output", help="assembly to assemble with the scout assembler")
    args = parser.parse_args()
    with open(args.input, encoding="utf-8") as stream:
        assembly = stream.read()
    try:
        result = reorder[args.object](assembly)
    except ValueError as error:
        parser.error(str(error))
    with open(args.output, "w", encoding="utf-8") as stream:
        stream.write(result)


if __name__ == "__main__":
    main()
