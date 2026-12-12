#!/usr/bin/env python3
"""Compare every inventoried Win32 file with depot build 26713286. Exit 1 on any gap."""
import argparse
import csv
import hashlib
from pathlib import Path
import sys

import pefile

TARGETS = Path(__file__).with_name("win32-targets.tsv")
LEGACY = {"stdshader_dx6.dll", "stdshader_dx7.dll", "stdshader_dx8.dll"}
FIELDS = ("group", "filename", "status", "retail_sha256", "build_sha256", "retail_size",
          "build_size", "different_bytes", "text_differences", "rdata_differences",
          "retail_certificate_bytes",
          "differences_or_missing_input", "section_status")


def difference(a, b):
    if a == b:
        return 0
    return abs(len(a) - len(b)) + sum(x != y for x, y in zip(a, b))


def section_status(ref, data):
    """Classify section differences independently of the whole-file digest."""
    def layout(image):
        with pefile.PE(data=image, fast_load=True) as pe:
            sections = [(s.Name, s.VirtualAddress, s.Misc_VirtualSize, s.PointerToRawData,
                         s.SizeOfRawData, s.Characteristics) for s in pe.sections]
            pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_DEBUG"]])
            fields = set()
            for entry in getattr(pe, "DIRECTORY_ENTRY_DEBUG", []):
                debug = entry.struct
                fields.add((debug.get_field_absolute_offset("TimeDateStamp"), 4))
                pos = debug.PointerToRawData
                if debug.Type == 2 and debug.SizeOfData >= 24 and image[pos:pos + 4] == b"RSDS":
                    fields.add((pos + 4, 20))  # CodeView GUID and age, excluding the path.
            export = pe.OPTIONAL_HEADER.DATA_DIRECTORY[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_EXPORT"]]
            if export.VirtualAddress and export.Size >= 40:
                fields.add((pe.get_offset_from_rva(export.VirtualAddress) + 4, 4))
            return sections, fields

    sections, fields = layout(ref)
    other, other_fields = layout(data)
    if sections != other:
        return "different"
    allowed = sorted(fields & other_fields)
    status = "identical"
    for _, _, _, start, size, _ in sections:
        end = start + size
        if ref[start:end] == data[start:end]:
            continue
        for pos, length in allowed:
            if start <= pos and pos + length <= end:
                if ref[start:pos] != data[start:pos]:
                    return "different"
                start = pos + length
        if ref[start:end] != data[start:end]:
            return "different"
        status = "metadata-only"
    return status


def describe(data):
    with pefile.PE(data=data, fast_load=True) as pe:
        pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_DEBUG"]])
        cv = next((d.entry for d in getattr(pe, "DIRECTORY_ENTRY_DEBUG", [])
                   if d.struct.Type == 2 and getattr(d, "entry", None)), None)
        records = {
            "COFF time": pe.FILE_HEADER.TimeDateStamp,
            "Rich inputs": (pe.parse_rich_header() or {}).get("values"),
            "PDB ID": tuple(getattr(cv, f"Signature_Data{i}", None) for i in range(1, 7)),
            "PE flags": (pe.FILE_HEADER.Characteristics, pe.OPTIONAL_HEADER.DllCharacteristics),
            "stack": (pe.OPTIONAL_HEADER.SizeOfStackReserve, pe.OPTIONAL_HEADER.SizeOfStackCommit),
            "linker": (pe.OPTIONAL_HEADER.MajorLinkerVersion, pe.OPTIONAL_HEADER.MinorLinkerVersion),
            "PDB age": getattr(cv, "Age", None),
            "PDB path": getattr(cv, "PdbFileName", None),
            "checksum": pe.OPTIONAL_HEADER.CheckSum,
            "certificate table": pe.OPTIONAL_HEADER.DATA_DIRECTORY[4].Size,
        }
        sections = {s.Name.rstrip(b"\0").decode("ascii", "replace"): s.get_data() for s in pe.sections}
        return records, sections


def compare(row, retail, build):
    ref = retail.read_bytes()
    refhash = hashlib.sha256(ref).hexdigest()
    before, sections = describe(ref)
    result = dict(group=row["group"], filename=row["filename"], retail_sha256=refhash,
                  retail_size=len(ref), retail_certificate_bytes=before["certificate table"])
    if not build.is_file():
        reason = row["missing_input"]
        return dict(result, status="missing", section_status="unavailable", differences_or_missing_input=(
            reason if reason != "-" else "No linked image in the build directory"))
    if retail.samefile(build):
        raise ValueError(f"Build resolves to the retail file: {build}")
    data = build.read_bytes()
    digest = hashlib.sha256(data).hexdigest()
    result.update(build_sha256=digest, build_size=len(data), different_bytes=difference(ref, data))
    try:
        after, rebuilt = describe(data)
    except pefile.PEFormatError as exc:
        return dict(result, status="invalid", section_status="unavailable", differences_or_missing_input=str(exc))
    issues = [k for k in before if before[k] != after[k]]
    for name in sorted(sections.keys() | rebuilt.keys()):
        if sections.get(name) != rebuilt.get(name):
            issues.append(name)
    # No excluded field belongs to executable code in the Win32 inventory.
    classification = ("different" if sections.get(".text") != rebuilt.get(".text")
                      else section_status(ref, data))
    return dict(result, status="exact" if digest == refhash else "different",
                section_status=classification,
                rdata_differences=difference(sections.get(".rdata", b""), rebuilt.get(".rdata", b"")),
                text_differences=difference(sections.get(".text", b""), rebuilt.get(".text", b"")),
                differences_or_missing_input=", ".join(issues) or ("other PE bytes" if data != ref else ""))


def scan(depots, out, legacy_out):
    seen = set()
    with TARGETS.open() as f:
        for row in csv.DictReader(f, delimiter="\t"):
            path = Path(row["filename"])
            if path in seen:
                raise ValueError(f"Duplicate inventory entry: {path}")
            seen.add(path)
            depot = "362891" if row["group"] == "platform" else "362894"
            root = legacy_out if path.name in LEGACY else out
            build = (root / path if row["project"] == "-" else
                     root / "Release" / row["project"] / path.name)
            yield compare(row, depots / depot / "26713286" / path, build)


def unlisted(depots, rows, stream):
    """Account for vendor DLLs and any other files outside the project manifest."""
    known = {row["filename"] for row in rows}
    writer = csv.writer(stream, delimiter="\t", lineterminator="\n")
    writer.writerow(["depot", "filename", "machine", "retail_sha256"])
    for depot in ("362894", "362891"):
        root = depots / depot / "26713286"
        folder = root / "platform" if depot == "362891" else root
        for path in sorted(folder.rglob("*")):
            if path.suffix.lower() not in {".dll", ".exe"} or not path.is_file():
                continue
            rel = str(path.relative_to(root))
            if rel in known:
                continue
            data = path.read_bytes()
            with pefile.PE(data=data, fast_load=True) as pe:
                writer.writerow([depot, rel, hex(pe.FILE_HEADER.Machine), hashlib.sha256(data).hexdigest()])


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--depots", type=Path, default=Path("/Volumes/Expansion/mac-ports/blackmesa-depot/depots"))
    p.add_argument("--out", type=Path, required=True)
    p.add_argument("--legacy-out", type=Path, required=True)
    p.add_argument("--unlisted", type=Path, help="also inventory redistributables outside the comparison")
    args = p.parse_args()
    writer = csv.DictWriter(sys.stdout, fieldnames=FIELDS, delimiter="\t", lineterminator="\n")
    writer.writeheader()
    rows = []
    for row in scan(args.depots, args.out, args.legacy_out):
        writer.writerow(row)
        rows.append(row)
    if args.unlisted:
        with args.unlisted.open("w") as stream:
            unlisted(args.depots, rows, stream)
    for group in ["survey", "other", "platform", "all"]:
        subset = [r for r in rows if group == "all" or r["group"] == group]
        exact = sum(r["status"] == "exact" for r in subset)
        linked = sum(r["status"] in {"exact", "different"} for r in subset)
        close = sum(r.get("section_status") == "metadata-only" for r in subset)
        print(f"{group} {exact}/{len(subset)} exact, {linked} linked, "
              f"{close} with only metadata differences in sections", file=sys.stderr)
    return int(not rows or any(r["status"] != "exact" for r in rows))


if __name__ == "__main__":
    sys.exit(main())
