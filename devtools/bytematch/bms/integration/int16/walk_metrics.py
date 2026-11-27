import json
from pathlib import Path
import re
import statistics
import sys

for name in sys.argv[1:]:
    raw = Path(name).read_text(errors="replace")
    # Engine console output can share a physical line with a render-thread timestamp.
    raw = re.sub(r"R9_WALK_STOP_[1-4] +(?=GL_PRESENT)", lambda m: m[0].rstrip() + chr(10), raw)
    lines = raw.splitlines()
    frame, active, start, end, stop = None, False, False, False, 0
    spans, links, link_checks, gaps, frames = [], [], [], [], []
    walk_start = walk_end = None
    for line in lines:
        if line.startswith("R9_WALK_START"):
            active = start = True
            walk_start = frame
        elif line.startswith("R9_WALK_END"):
            active = False
            end = True
            walk_end = frame
        elif match := re.match(r"R9_WALK_STOP_(\d+)", line):
            stop = int(match[1])
        elif match := re.match(r"GL_PRESENT ([0-9.]+)", line):
            current = float(match[1])
            if active and frame is not None:
                duration = (current - frame) * 1000
                frames.append(duration)
                if duration > 50:
                    gaps.append({"start": frame, "end": current, "ms": round(duration, 2), "stop": stop})
            frame = current
        elif match := re.match(r"GL_LINK ([0-9.]+) \S+ ([0-9.]+) (.*)", line):
            links.append((float(match[1]), float(match[2]), match[3]))
        elif match := re.match(r"GL_LINK_STATUS ([0-9.]+) ([0-9.]+) ", line):
            link_checks.append((float(match[1]), float(match[2])))
        elif match := re.match(r"R9_SLOW ([0-9.]+) ([0-9.]+) (\d+) (.*)", line):
            spans.append((float(match[1]), float(match[2]), int(match[3]), match[4]))
    for gap in gaps:
        a, b = gap["start"], gap["end"]
        gap["links"] = [x[1:] for x in links if a < x[0] <= b]
        gap["link_and_status_ms"] = round(sum(x[0] for x in gap["links"]) + sum(ms for t, ms in link_checks if a < t <= b), 3)
        gap["scopes"] = sorted(
            [
                [round((min(end, b) - max(begin, a)) * 1000, 2), thread, label, begin, end]
                for begin, end, thread, label in spans
                if min(end, b) - max(begin, a) > .003
            ],
            reverse=True,
        )
    queries = [
        round((end - begin) * 1000, 2)
        for begin, end, _, label in spans
        if walk_start is not None and walk_end is not None and
        begin >= walk_start and end <= walk_end and "IDirect3DQuery9::GetData" in label
    ]
    print(json.dumps({
        "log": name, "complete": start and end, "frames": len(frames),
        "median_ms": round(statistics.median(frames), 2) if frames else None,
        "worst_ms": round(max(frames), 2) if frames else None,
        "count_over_50ms": len(gaps), "stalls": gaps,
        "query_calls_over_8ms": sorted(queries, reverse=True),
    }, indent=2))
