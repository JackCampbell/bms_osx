#!/usr/bin/env python3
"""Count translation units by architecture, project and first Clang error."""

import argparse
from collections import Counter
import json
from pathlib import Path

from trial_compile import ROOT


def bucket(first_error):
    message = first_error.lower()
    if "'malloc.h' file not found" in message or "'alloca.h' file not found" in message:
        return "Darwin allocator header"
    if "file not found" in message:
        return "missing include or SDK"
    if "pointer to smaller type" in message or "integer to pointer" in message:
        return "pointer width"
    if any(word in message for word in (
        "xmmintrin", "emmintrin", "mm_malloc", "__builtin_ia32", "invalid output constraint",
        "invalid input constraint", "arm_neon", "ssemath.h:", "sse2neon.h:",
        "unknown architecture",
    )):
        return "SIMD or x86 assembly"
    if any(word in message for word in (
        "loadlittledword", "storelittledword", "lint64", "ulint64",
        "threadinterlocked", "createsimplethread", "sizeof(int) == sizeof(long)",
    )):
        return "LP64 word or thread API"
    if any(word in message for word in (
        "narrowing", "cannot be narrowed", "static assertion", "array is too large",
    )):
        return "narrowing or layout assertion"
    if any(word in message for word in (
        "undeclared identifier", "unknown type name", "no member named",
    )):
        return "missing declaration or member"
    if any(word in message for word in (
        "cannot initialize", "cannot convert", "incompatible", "no matching", "ambiguous",
    )):
        return "type or overload"
    if "error:" not in message:
        return "compiler failed without a parsed diagnostic"
    return "other clang diagnostic"


def owned_path(error):
    return "/game/" in error.replace("\\", "/")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("results", type=Path)
    args = parser.parse_args()
    groups = Counter()
    sites = Counter()
    affected = Counter()
    owned = Counter()
    foreign = Counter()
    with args.results.open() as results:
        for line in results:
            arch, project, source, returncode, errors = json.loads(line)
            first = errors[0].replace(f"{ROOT}/", "") if errors else ""
            groups[arch, project, bucket(first) if returncode else "passed"] += 1
            if returncode:
                sites[arch, first] += 1
                if owned_path(first) or source.startswith("game/"):
                    owned[arch, first] += 1
                else:
                    foreign[arch, first] += 1
                categories = {bucket(error.replace(f"{ROOT}/", "")) for error in errors
                              if "too many errors emitted" not in error}
                for category in categories:
                    affected[arch, project, category] += 1

    print("arch\tproject\tfirst_error_bucket\ttranslation_units")
    for key, count in sorted(groups.items()):
        print(*key, count, sep="\t")
    print("\narch\tproject\tany_error_bucket\ttranslation_units")
    for key, count in sorted(affected.items()):
        print(*key, count, sep="\t")
    print("\narch\ttranslation_units\tfirst_error")
    for key, count in sites.most_common():
        print(key[0], count, key[1], sep="\t")
    print("\nowned first errors")
    for key, count in owned.most_common():
        print(key[0], count, key[1], sep="\t")
    print("\nforeign first errors")
    for key, count in foreign.most_common():
        print(key[0], count, key[1], sep="\t")


if __name__ == "__main__":
    main()
