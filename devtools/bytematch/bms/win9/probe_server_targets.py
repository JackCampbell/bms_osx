"""Check server's retained integration 12 wrong_target records without changing any scores."""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path

import pefile

from probe_layout import Text, hit, winmatch


def target_status(row, dest, build, retail):
    """Compare the destination body even when the survey disagrees about its name."""
    if not row or not row["found"]:
        return "unknown"
    n = row["size"]
    if not winmatch.compare(winmatch.pe_fields(build, row["va"], n),
                            winmatch.pe_fields(retail, dest, n)):
        return "different"
    if hit(row) != dest:
        return "other_masked"
    return "recorded_strict" if row["status"] == "exact" else "recorded_other"


def conflicts(rows, build, retail):
    by_va = {row["va"]: row for row in rows}
    fields, callers = Counter(), Counter()
    for row in rows:
        if row["status"] != "wrong_target":
            continue
        n = row["size"]
        left = winmatch.pe_fields(build, row["va"], n)
        right = winmatch.pe_fields(retail, row["retail"], n)
        if not winmatch.compare(left, right):
            raise ValueError(f"Caller body changed at {row['va']:#x}")
        # winmatch retains up to four diagnostics, each starting with +0x...
        offsets = {int(msg.split()[0], 0) for msg in row["targets"]}
        if not offsets or len(offsets) != len(row["targets"]):
            raise ValueError("Missing or duplicate target offsets")
        statuses = set()
        for (off, _, kind, src), (_, _, other_kind, dest) in zip(left[1], right[1]):
            if off not in offsets:
                continue
            if kind != other_kind:
                raise ValueError("Different operand kinds")
            offsets.remove(off)
            status = target_status(by_va.get(src), dest, build, retail)
            fields[kind + "_" + status] += 1
            statuses.add(status)
        if offsets:
            raise ValueError(f"Missing target fields at {row['va']:#x}")
        callers[",".join(sorted(statuses))] += 1
    return dict(fields=fields, callers=callers)


def string_at(pe, va):
    # Require a terminated string in the raw read-only data section.
    rva = va - pe.OPTIONAL_HEADER.ImageBase
    section = pe.get_section_by_rva(rva)
    if section is None or section.Name.rstrip(b"\0") != b".rdata":
        raise ValueError(f"Expected .rdata at {va:#x}")
    data = section.get_data(rva, 4096)
    return data[:data.index(0)]


def registration(img, pe, va):
    # VC12 ConCommand initializer. The destructor thunk uses the object
    # passed to the constructor and tail-jumps to the destructor.
    body, fields = winmatch.pe_fields(img, va, 44)
    if (body[7:27:5] != b"\x68\x68\x68\xb9" or body[27:38:5] != b"\xe8\x68\xe8"
            or body[-2:] != b"\x59\xc3" or [(off, size, kind) for off, size, kind, _ in fields] != [
                (i, 4, "rel" if i in (28, 38) else "abs") for i in (8, 13, 18, 23, 28, 33, 38)]):
        raise ValueError(f"Unexpected initializer at {va:#x}")
    help_va, callback, name, obj, ctor, thunk, exit_fn = [f[3] for f in fields]
    code, targets = winmatch.pe_fields(img, thunk, 10)
    if (code != b"\xb9" + bytes(4) + b"\xe9" + bytes(4)
            or len(targets) != 2 or targets[0] != (1, 4, "abs", obj) or targets[1][:3] != (6, 4, "rel")):
        raise ValueError(f"Unexpected destructor thunk at {thunk:#x}")
    return (body, string_at(pe, name), string_at(pe, help_va)), (callback, ctor, targets[1][3], exit_fn)


def check_commands(rows, build, retail, left, right):
    strict = {r["va"]: r["retail"] for r in rows if r["status"] == "exact"}
    counts = Counter()
    for row in rows:
        if row["status"] != "wrong_target" or row["tu"] != "ai_concommands.obj":
            continue
        va = row["retail"]
        # Test only the following 16-byte aligned slot, never search by name.
        candidate = (va + row["size"] + 15) & ~15
        old, _ = registration(retail, right, va)
        ours, src = registration(build, left, row["va"])
        other, dst = registration(retail, right, candidate)
        counts["checked"] += 1
        counts["old_name_disagrees"] += old[1] != ours[1]
        counts["next_body_and_strings"] += other == ours
        for name, x, y in zip(("callback", "constructor", "destructor", "atexit"), src, dst):
            counts[name + "_strict_destination"] += strict.get(x) == y
        # Observed lengths through RET. Neither span proves the identity of
        # the vtable written by the destructor or the helper called by atexit.
        for name, i, size in (("destructor", 2, 7), ("atexit", 3, 21)):
            a = winmatch.pe_fields(build, src[i], size)
            b = winmatch.pe_fields(retail, dst[i], size)
            counts[name + "_masked_span"] += a[0].endswith(b"\xc3") and winmatch.compare(a, b)
    return counts


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("measurement", type=Path)
    parser.add_argument("build", type=Path)
    parser.add_argument("--retail", type=Path)
    args = parser.parse_args()
    record = json.loads(args.measurement.read_bytes())
    rows = record["functions"]
    left = args.build.read_bytes()
    right = (args.retail or Path(record["retail"])).read_bytes()
    if (hashlib.sha256(left).hexdigest() != "12c54f086ca3ba5d6241804addc1e71aa34a7a87e79ea05c8acf10cba1870af1"
            or hashlib.sha256(right).hexdigest() != "f0943fb4f8d0d30899f629633a860d9017805eb0ea358802940a5beec717c04b"):
        raise ValueError("Expected integration 12 and retail 26713286 server.dll")
    if any(record["summary"].get(k) != v for k, v in winmatch.summarize(rows).items()):
        raise ValueError("Stored totals disagree with procedure records")
    build, retail = Text(left), Text(right)
    result = conflicts(rows, build, retail)
    with pefile.PE(data=left, fast_load=True) as a, pefile.PE(data=right, fast_load=True) as b:
        result["commands"] = check_commands(rows, build, retail, a, b)
    print(json.dumps(result, indent=2))


if __name__ == "__main__":
    main()
