#!/usr/bin/env python3
"""Offline map, PCV0 and media checks against the retail content VPKs."""

import argparse
import os
import struct
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "smoke"))
from vpkdir import archive_path, entries  # noqa: E402

IDENT = 0x50534256  # little-endian "VBSP" (IDBSPHEADER)
BSPVERSION = 20
PCV0 = 0x30564350  # 'PCV0' little-endian MAKEID('P','C','V','0')


def read_entry(dirpath, name):
    for full, idx, pre, off, length in entries(dirpath):
        if full == name:
            data = pre
            if length:
                archive_file = archive_path(dirpath, idx)
                if not os.path.isfile(archive_file):
                    raise FileNotFoundError(archive_file)
                with open(archive_file, "rb") as archive:
                    archive.seek(off)
                    data += archive.read(length)
            return data
    raise FileNotFoundError(name)


def first_available(dirpath, rx):
    for full, idx, pre, off, length in entries(dirpath):
        if not rx.search(full):
            continue
        archive_file = archive_path(dirpath, idx)
        if length and not os.path.isfile(archive_file):
            continue
        data = pre
        if length:
            with open(archive_file, "rb") as archive:
                archive.seek(off)
                data += archive.read(length)
        return full, data
    return None


def parse_bsp(blob, label):
    ident, version = struct.unpack_from("<ii", blob, 0)
    print(f"{label}: ident=0x{ident:08x} version={version} bytes={len(blob)}")
    if ident != IDENT:
        raise SystemExit(f"{label}: not VBSP ident {IDENT:#x}")
    if version < 19 or version > BSPVERSION:
        raise SystemExit(f"{label}: unsupported BSP version {version}")
    lumps = []
    offset = 8
    for i in range(64):
        fileofs, filelen, version, four = struct.unpack_from("<iiii", blob, offset)
        lumps.append((i, fileofs, filelen, version))
        offset += 16
    used = [(i, fileofs, filelen, version) for i, fileofs, filelen, version in lumps if filelen]
    print(f"{label}: {len(used)} non-empty lumps, mapRev={struct.unpack_from('<i', blob, offset)[0]}")
    for i, fileofs, filelen, version in used[:8]:
        print(f"  lump {i:2d} ofs={fileofs} len={filelen} ver={version}")
    return used


def parse_pcv(blob, label):
    if len(blob) < 8:
        raise SystemExit(f"{label}: too short")
    n_id, n_count = struct.unpack_from("<II", blob, 0)
    print(f"{label}: id=0x{n_id:08x} count={n_count} bytes={len(blob)}")
    if n_id != PCV0:
        raise SystemExit(f"{label}: not PCV0")
    record = 8 + 12 + 12  # uint64 key + two Vectors
    need = 8 + n_count * record
    if len(blob) < need:
        raise SystemExit(f"{label}: truncated, need {need}")
    for i in range(min(n_count, 3)):
        base = 8 + i * record
        key, = struct.unpack_from("<Q", blob, base)
        mins = struct.unpack_from("<fff", blob, base + 8)
        maxs = struct.unpack_from("<fff", blob, base + 20)
        print(f"  record {i}: key=0x{key:016x} mins={mins} maxs={maxs}")
    print(f"{label}: native reader would store uint64 keys and two Vector fields per record")


def wav_pcm_frames(blob):
    if blob[:4] != b"RIFF" or blob[8:12] != b"WAVE":
        return None
    pos = 12
    fmt = None
    data = None
    while pos + 8 <= len(blob):
        tag, size = struct.unpack_from("<4sI", blob, pos)
        pos += 8
        chunk = blob[pos:pos + size]
        pos += size + (size & 1)
        if tag == b"fmt ":
            fmt = struct.unpack_from("<HHIIHH", chunk)
        elif tag == b"data":
            data = chunk
    if not fmt or data is None:
        return None
    audio_format, channels, rate, _byte_rate, _align, bits = fmt
    return audio_format, channels, rate, bits, len(data)


def list_media(dirpath, rx):
    hits = []
    for full, idx, pre, off, length in entries(dirpath):
        if rx.search(full):
            hits.append((full, length + len(pre)))
    return hits


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--content",
                        default="/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362891/26768221/bms")
    parser.add_argument("--out",
                        default="/Volumes/Expansion/mac-ports/blackmesa-work/bms-m1-engine/harness")
    args = parser.parse_args()
    content = Path(args.content)
    maps = content / "bms_maps_dir.vpk"
    misc = content / "bms_misc_dir.vpk"
    sounds = content / "bms_sounds_misc_dir.vpk"
    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)

    bsp = read_entry(str(maps), "maps/bm_c1a0a.bsp")
    (out / "bm_c1a0a.bsp").write_bytes(bsp)
    parse_bsp(bsp, "maps/bm_c1a0a.bsp")

    try:
        pcv = read_entry(str(maps), "maps/bm_c1a0a.pcv")
        (out / "bm_c1a0a.pcv").write_bytes(pcv)
        parse_pcv(pcv, "maps/bm_c1a0a.pcv")
    except FileNotFoundError:
        print("maps/bm_c1a0a.pcv: missing in this VPK set")

    import re
    sound_dirs = [p for p in (misc, sounds) if p.is_file()]
    wav_rx = re.compile(r"sound/.*\.wav$", re.I)
    ogg_rx = re.compile(r"sound/.*\.ogg$", re.I)
    wav_hit = ogg_hit = None
    for vpk in sound_dirs:
        found_wav = list_media(str(vpk), wav_rx)
        found_ogg = list_media(str(vpk), ogg_rx)
        print(f"{vpk.name}: {len(found_wav)} wav, {len(found_ogg)} ogg")
        if wav_hit is None:
            wav_hit = first_available(str(vpk), wav_rx)
        if ogg_hit is None:
            ogg_hit = first_available(str(vpk), ogg_rx)
    if wav_hit:
        name, blob = wav_hit
        info = wav_pcm_frames(blob)
        print(f"wav {name}: {info}")
        (out / Path(name).name).write_bytes(blob)
    else:
        print("wav: none of the listed files have a present archive")
    if ogg_hit:
        name, blob = ogg_hit
        print(f"ogg {name}: {len(blob)} bytes")
        (out / Path(name).name).write_bytes(blob)
    else:
        print("ogg: none of the listed files have a present archive")

    media_ext = re.compile(r"\.(bik|webm|mov|mp4|avi|wmv)$", re.I)
    media = []
    for vpk in sorted(content.glob("*_dir.vpk")):
        media.extend((vpk.name, name, size) for name, size in list_media(str(vpk), media_ext))
    print(f"retail media files: {len(media)}")
    for item in media[:20]:
        print(" ", item)
    (out / "media.txt").write_text("\n".join(f"{a}\t{b}\t{c}" for a, b, c in media) + "\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
