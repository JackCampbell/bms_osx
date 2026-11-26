#!/usr/bin/env python3
"""Compare PE sections and reproduce byte identity when only link metadata differs."""

import argparse
import json
from pathlib import Path

import pefile


def distance(left, right):
    if left == right:
        return 0
    return sum(a != b for a, b in zip(left, right)) + abs(len(left) - len(right))


def range_of(structure, field, size=4):
    return structure.get_field_absolute_offset(field), size


def link_fields(pe):
    fields = {"COFF timestamp": range_of(pe.FILE_HEADER, "TimeDateStamp")}
    directories = pe.OPTIONAL_HEADER.DATA_DIRECTORY
    if len(directories) > 6:
        pe.parse_data_directories(directories=[0, 6])
    exports = getattr(pe, "DIRECTORY_ENTRY_EXPORT", None)
    if exports:
        fields["export timestamp"] = range_of(exports.struct, "TimeDateStamp")
    for index, entry in enumerate(getattr(pe, "DIRECTORY_ENTRY_DEBUG", [])):
        structure = entry.struct
        fields[f"debug timestamp {index}"] = range_of(structure, "TimeDateStamp")
        codeview = getattr(entry, "entry", None)
        if (structure.Type == 2 and structure.SizeOfData >= 24
                and getattr(codeview, "CvSignature", None) == b"RSDS"):
            # Skip the signature. Leave the embedded PDB path to the linker.
            fields[f"PDB GUID and age {index}"] = structure.PointerToRawData + 4, 20
    return fields


def security(pe):
    directories = pe.OPTIONAL_HEADER.DATA_DIRECTORY
    if len(directories) <= 4:
        return None, 0, 0
    directory = directories[4]
    return range_of(directory, "VirtualAddress", 8), directory.VirtualAddress, directory.Size


def normalize(ours, retail, left, right):
    """Try a fixed list of metadata fields, leaving sections and layout in place."""
    candidate = bytearray(left)
    changes = {}

    def copy(label, before, after):
        start, size = before
        offset, length = after
        if size != length or start + size > len(candidate) or offset + size > len(right):
            return
        value = right[offset:offset + length]
        count = distance(candidate[start:start + size], value)
        if count:
            candidate[start:start + size] = value
            changes[label] = count

    retail_fields = link_fields(retail)
    for label, location in link_fields(ours).items():
        if label in retail_fields:
            copy(label, location, retail_fields[label])

    ours_rich = ours.parse_rich_header()
    retail_rich = retail.parse_rich_header()
    if ours_rich and retail_rich and ours_rich["values"] == retail_rich["values"]:
        start = 0x80
        copy("Rich encoding", (start, len(ours_rich["raw_data"]) + 8),
             (start, len(retail_rich["raw_data"]) + 8))

    ours_dir, ours_cert, ours_size = security(ours)
    retail_dir, retail_cert, retail_size = security(retail)
    ours_checksum = range_of(ours.OPTIONAL_HEADER, "CheckSum")
    retail_checksum = range_of(retail.OPTIONAL_HEADER, "CheckSum")

    # A retail certificate belongs to the exact retail image. Require the image
    # bytes to agree before taking its terminal certificate and alignment bytes.
    if (ours_dir and retail_dir and not ours_cert and not ours_size and retail_size
            and retail_cert + retail_size == len(right) and len(left) <= retail_cert
            and not any(right[len(left):retail_cert])):
        end = len(left)
        copy("security directory", ours_dir, retail_dir)
        copy("PE checksum", ours_checksum, retail_checksum)
        if candidate == right[:end]:
            changes["certificate and alignment"] = len(right) - end
            candidate.extend(right[end:])
        else:
            start, size = ours_dir
            candidate[start:start + size] = left[start:start + size]
            changes.pop("security directory", None)
    else:
        copy("PE checksum", ours_checksum, retail_checksum)
    return bytes(candidate), changes


def compare(left, right):
    ours = pefile.PE(data=left, fast_load=True)
    retail = pefile.PE(data=right, fast_load=True)
    patched, changes = normalize(ours, retail, left, right)

    def regions(pe, data):
        sections = {
            section.Name.rstrip(b"\0").decode(): (
                section.PointerToRawData,
                section.SizeOfRawData,
                section.VirtualAddress,
                section.Misc_VirtualSize,
            )
            for section in pe.sections
        }
        _, offset, size = security(pe)
        overlay = pe.get_overlay_data_start_offset() or len(data)
        end = offset if size else len(data)
        sections["(headers)"] = (0, pe.OPTIONAL_HEADER.SizeOfHeaders, None, None)
        sections["(overlay)"] = (overlay, max(0, end - overlay), None, None)
        sections["(certificate)"] = (offset, size, None, None)
        return sections

    ours_regions = regions(ours, left)
    retail_regions = regions(retail, right)
    patched_regions = regions(pefile.PE(data=patched, fast_load=True), patched)
    empty = (0, 0, None, None)

    def payload(data, region):
        offset, size, _, _ = region
        return data[offset:offset + size]

    rows = {}
    for name in dict.fromkeys((*ours_regions, *retail_regions)):
        a = ours_regions.get(name, empty)
        b = retail_regions.get(name, empty)
        c = patched_regions.get(name, empty)
        expected = payload(right, b)
        rows[name] = {
            "ours": a, "retail": b,
            "different": distance(payload(left, a), expected),
            "after_patch": distance(payload(patched, c), expected),
        }
    ours_rich = ours.parse_rich_header() or {}
    retail_rich = retail.parse_rich_header() or {}
    result = {
        "status": "identical" if left == right else
                  "identical after patch" if patched == right else "remaining",
        "file_bytes": [len(left), len(right)],
        "section_diff": rows,
        "metadata_changes": changes,
        "rich_records_equal": ours_rich.get("values") == retail_rich.get("values"),
    }
    return result, patched


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("ours", type=Path)
    parser.add_argument("retail", type=Path)
    parser.add_argument("-o", "--output", type=Path, help="write an exact result to a new file")
    args = parser.parse_args()
    result, candidate = compare(args.ours.read_bytes(), args.retail.read_bytes())
    print(json.dumps(result, indent=2))
    if result["status"] == "remaining":
        return 1
    if args.output:
        with args.output.open("xb") as output:
            output.write(candidate)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
