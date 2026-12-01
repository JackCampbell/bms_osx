#!/usr/bin/env python3
"""Play hitches of one run and what happened in them (lane bms-r12-coldhitch).

usage: hitches.py <run dir> [--list MS=250] [--json]

The run dir holds stdout.log (-gl_trace_frames: GL_PRESENT per frame, GL_SHOWN per drawable under Metal, and the
console in order), console.log (-condebug with con_timestamp 1) and, if run.py polled it, io.tsv (iopoll.py).

Play starts at the first frame after "Redownloading all lightmaps" (R_CheckForLightingConfigChanges, called from the
first world view's DrawSceneBegin), or after STUT_WALK1 if that line is missing, and ends at STUT_END. The frames
before it are the loading screen: Black Mesa stops drawing it for seconds while the client spawns entities and
builds the world, which earlier lanes counted as play frames.

For each gap over --list ms: the files the main thread opened in it (fs_report_sync_opens 2 prints "Open( name )"),
by kind, the other console lines, and the disk bytes and page-ins of the process in it (io.tsv; the poll's wall
clock is mapped to the engine clock through console.log's timestamps).
"""
import collections
import json
import re
import sys
import time
from pathlib import Path

STAMP = re.compile(r"^(\d\d)/(\d\d)/(\d{4}) - (\d\d):(\d\d):(\d\d): (.*)$")


def frames_and_lines(stdout):
    lines = stdout.read_text(errors="replace").splitlines()
    key = "GL_SHOWN " if any(l.startswith("GL_SHOWN ") for l in lines) else "GL_PRESENT "
    events = []	# (kind, value): ("f", t) or ("l", text)
    for l in lines:
        if l.startswith(key):
            events.append(("f", float(l.split()[1])))
        elif l.startswith("GL_PRESENT ") or l.startswith("GL_SHOWN ") or l.startswith("GL_SKIP"):
            continue
        else:
            events.append(("l", l))
    return key.strip(), events


def clock_offset(events, console):
    """wall = engine + offset: bounds from every console line whose text is matched in stdout in order."""
    if not console.exists():
        return None
    stamped = []
    for l in console.read_text(errors="replace").splitlines():
        m = STAMP.match(l)
        if m:
            mo, d, y, hh, mm, ss, text = m.groups()
            wall = time.mktime((int(y), int(mo), int(d), int(hh), int(mm), int(ss), 0, 0, -1))
            if len(text.strip()) > 12:
                stamped.append((wall, text.strip()))
    # stdout lines with the engine clock of the frame before and after them
    seq, prev, pending = [], None, []
    for kind, v in events:
        if kind == "f":
            for text, before in pending:
                seq.append((text, before, v))
            pending, prev = [], v
        elif prev is not None:
            pending.append((v.strip(), prev))
    # Each matched line bounds the offset to [wall - after, wall + 1 - before]. A few lines match the wrong copy of a
    # repeated text, so take the offset most bounds agree on rather than their strict intersection.
    bounds, j = [], 0
    for wall, text in stamped:
        for k in range(j, min(j + 400, len(seq))):
            if seq[k][0] == text:
                _, before, after = seq[k]
                if after - before < 0.25:
                    bounds.append((wall - after, wall + 1 - before))
                j = k + 1
                break
    if not bounds:
        return None
    best, best_n = None, -1
    for cand in sorted({b for lo, hi in bounds for b in (lo, hi)}):
        n = sum(1 for lo, hi in bounds if lo - 1e-6 <= cand <= hi + 1e-6)
        if n > best_n:
            best, best_n = cand, n
    inside = [(lo, hi) for lo, hi in bounds if lo - 1e-6 <= best <= hi + 1e-6]
    lo, hi = max(b[0] for b in inside), min(b[1] for b in inside)
    return (lo + hi) / 2, (hi - lo) / 2, f"{best_n} of {len(bounds)}"


def load_io(path):
    if not path.exists():
        return []
    rows = []
    for l in path.read_text().splitlines()[1:]:
        p = l.split("\t")
        rows.append((float(p[0]), int(p[1]), int(p[3]), int(p[4]), int(p[5])))
    return rows


def io_between(rows, w0, w1):
    """disk bytes read and page-ins between two wall times (nearest samples)."""
    if not rows:
        return None
    a = next((r for r in rows if r[0] >= w0), rows[-1])
    b = next((r for r in reversed(rows) if r[0] <= w1), rows[0])
    if b[0] < a[0]:
        return 0, 0
    return b[1] - a[1], b[2] - a[2]


def kind(name):
    n = name.lower()
    for ext in (".vtf", ".vmt", ".mdl", ".vvd", ".vtx", ".phy", ".ani", ".wav", ".mp3", ".pcf", ".txt", ".res", ".vcd", ".bsp"):
        if ext in n:
            return ext
    return "other"


def analyse(run, list_ms=250.0):
    key, events = frames_and_lines(run / "stdout.log")
    off = clock_offset(events, run / "console.log")
    io = load_io(run / "io.tsv")
    # play start / end
    start_at = end_at = None
    for i, (k, v) in enumerate(events):
        if k == "l" and start_at is None and "Redownloading all lightmaps" in v:
            start_at = i
        if k == "l" and end_at is None and start_at is not None and v.strip().endswith("STUT_END"):
            end_at = i
    if start_at is None:
        start_at = next((i for i, (k, v) in enumerate(events) if k == "l" and "STUT_WALK1" in v), 0)
    end_at = end_at or len(events)
    # A level change in the middle (stutterwalk's route): its loading screen, from STUT_TRANSITION to the new map's
    # first world frame, is not play.
    frames, gaps, lines_since, t_prev, loading, transitions = [], [], [], None, False, 0
    segments = [[None, None]]	# engine clock of each stretch of play (first and last frame)
    for i, (k, v) in enumerate(events[start_at:end_at], start_at):
        if k == "l":
            lines_since.append(v)
            if v.strip().endswith("STUT_TRANSITION"):
                loading, transitions = True, transitions + 1
            elif loading and "Redownloading all lightmaps" in v:
                loading, t_prev = False, None
                segments.append([None, None])
            continue
        if loading:
            lines_since = []
            continue
        if t_prev is not None:
            gaps.append((t_prev, v, list(lines_since)))
        if segments[-1][0] is None:
            segments[-1][0] = v
        segments[-1][1] = v
        frames.append(v)
        lines_since, t_prev = [], v
    if len(frames) < 2:
        return dict(run=str(run), error="fewer than 2 play frames")
    t0 = frames[0]
    out = dict(run=str(run), key=key, first_world_frame_s=round(t0, 1), transitions_left_out=transitions,
               play_seconds=round(sum(b - a for a, b, _ in gaps), 1), frames=len(frames),
               over100=sum(1 for a, b, _ in gaps if (b - a) > 0.1), over250=sum(1 for a, b, _ in gaps if (b - a) > 0.25),
               over50=sum(1 for a, b, _ in gaps if (b - a) > 0.05),
               worst_ms=round(max((b - a) for a, b, _ in gaps) * 1000, 1),
               hitch_seconds_over100=round(sum((b - a) for a, b, _ in gaps if (b - a) > 0.1), 2),
               clock_offset=None if off is None else dict(offset=off[0], error_s=round(off[1], 3), lines=off[2]))
    opens_play = sum(1 for _, _, ls in gaps for l in ls if l.startswith("Open( "))
    out["opens_in_play"] = opens_play
    if io and off:
        rs = [io_between(io, a + off[0], b + off[0]) for a, b in segments if a is not None]
        out["disk_mb_in_play"], out["pageins_in_play"] = round(sum(r[0] for r in rs) / 1e6, 1), sum(r[1] for r in rs)
        out["disk_mb_before_play"] = round((next((x for x in reversed(io) if x[0] <= t0 + off[0]), io[0])[1] - io[0][1]) / 1e6, 1)
    listed = []
    for a, b, ls in gaps:
        gap = (b - a) * 1000
        if gap <= list_ms:
            continue
        opens = [l[6:].rstrip(" )") for l in ls if l.startswith("Open( ")]
        kinds = collections.Counter(kind(o) for o in opens)
        other = [l.strip()[:160] for l in ls if not l.startswith("Open( ") and l.strip()
                 and not l.startswith("[tometal] frames") and "present thread" not in l and "tracking:" not in l]
        entry = dict(at=round(a - t0, 2), gap_ms=round(gap, 1), opens=len(opens), kinds=dict(kinds.most_common()),
                     first_opens=opens[:12], lines=other[:12])
        if io and off:
            r = io_between(io, a + off[0], b + off[0])
            entry["disk_mb"], entry["pageins"] = round(r[0] / 1e6, 2), r[1]
        listed.append(entry)
    out["hitches"] = listed
    return out


def main():
    args = sys.argv[1:]
    list_ms = float(args[args.index("--list") + 1]) if "--list" in args else 250.0
    run = Path([a for i, a in enumerate(args) if not a.startswith("--") and (i == 0 or args[i - 1] != "--list")][0])
    res = analyse(run, list_ms)
    if "--json" in args:
        print(json.dumps(res, indent=1))
        return
    if "error" in res:
        print(res)
        return
    print(f"{run}: first world frame {res['first_world_frame_s']} s after launch; {res['frames']} play frames ({res['key']}), {res['play_seconds']} s; gaps >50 {res['over50']}, "
          f">100 {res['over100']}, >250 {res['over250']}; worst {res['worst_ms']} ms; {res['hitch_seconds_over100']} s "
          f"in gaps >100; opens {res['opens_in_play']}; disk before play {res.get('disk_mb_before_play', '?')} MB, in play {res.get('disk_mb_in_play', '?')} MB, "
          f"page-ins {res.get('pageins_in_play', '?')}; clock {res['clock_offset']}")
    for h in res["hitches"]:
        print(f"  +{h['at']:6.2f}s {h['gap_ms']:8.1f} ms  disk {h.get('disk_mb', '?')} MB  pageins {h.get('pageins', '?')}  "
              f"opens {h['opens']} {h['kinds']}")
        for o in h["first_opens"][:6]:
            print(f"      open {o}")
        for l in h["lines"][:6]:
            print(f"      | {l}")


if __name__ == "__main__":
    main()
