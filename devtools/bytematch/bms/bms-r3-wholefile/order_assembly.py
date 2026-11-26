#!/usr/bin/env python3
"""Restore scout i386 object layout before assembling GCC output."""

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


def panel_constructor_bounds(assembly, variant):
    name = "_ZN4vgui5Panel" + variant + "EPS0_PKcm"
    start = re.search(
        r"^[ \t]+\.align 2\n[ \t]+\.p2align 4,,15\n[ \t]+\.globl[ \t]+" + name + "\n",
        assembly,
        re.M,
    )
    stop = re.search(r"^[ \t]+\.size[ \t]+" + name + r",[^\n]*\n", assembly, re.M)
    if not start or not stop or start.start() >= stop.end():
        raise ValueError("missing GCC Panel constructor boundary for " + name)
    return start.start(), stop.end()


def order_panel(assembly):
    first, end_first = panel_constructor_bounds(assembly, "C1")
    second, end_second = panel_constructor_bounds(assembly, "C2")
    if not first < end_first <= second < end_second:
        raise ValueError("unexpected Panel constructor order")
    assembly = (
        assembly[:first]
        + assembly[second:end_second]
        + assembly[end_first:second]
        + assembly[first:end_first]
        + assembly[end_second:]
    )

    # The first moved constructor can refer to debug file numbers that GCC
    # introduced later in the original assembly.
    numbered_files = re.compile(r"^[ \t]*\.file[ \t]+(\d+)[ \t]+[^\n]+\n", re.M)
    declarations = {}
    for match in numbered_files.finditer(assembly):
        number = int(match.group(1))
        previous = declarations.setdefault(number, match.group())
        if previous != match.group():
            raise ValueError("conflicting GCC debug file declarations")
    assembly = numbered_files.sub("", assembly)
    start = assembly.index("\n") + 1
    return (
        assembly[:start]
        + "".join(declarations[number] for number in sorted(declarations))
        + assembly[start:]
    )


def main():
    reorder = {
        "jobthread": order_jobthread,
        "panel": order_panel,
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
