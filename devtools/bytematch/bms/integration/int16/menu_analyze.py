import json
from pathlib import Path
import re
import statistics
import sys

def summarize(log):
    events = [(float(t), s) for t, s in
              (re.split(r"\s+", line.strip(), maxsplit=1) for line in log.read_text(errors="replace").splitlines()
               if re.match(r"^\s*\d+\.\d{3}\s+\S", line))]
    def first_index(text, start=0):
        return next((i for i in range(start, len(events)) if text in events[i][1]), None)
    def timestamp(i):
        return events[i][0] if i is not None else None
    def links(begin, end, prefix="GL_LINK "):
        return [s.split() for _, s in events[begin:end] if s.startswith(prefix)]
    def interval_summary(begin, end):
        presents = [float(s.split()[1]) for _, s in events[begin:end] if s.startswith("GL_PRESENT ")]
        durations = [(b-a)*1000 for a, b in zip(presents, presents[1:])]
        return {"frames": len(presents),
                "median_frame_ms": round(statistics.median(durations), 3) if durations else None,
                "max_frame_ms": round(max(durations), 3) if durations else None}
    qml = first_index("Cyclic dependency detected between")
    menu_begin = first_index("R9_MENU_BEGIN")
    first_menu = first_index("GL_PRESENT ", max(qml or 0, menu_begin or 0)) if menu_begin is not None else None
    map_request = first_index("R9_MAP_REQUEST")
    map_load = first_index("Spawn Server: bm_c2a5a")
    if map_load is None:
        map_load = first_index("---- Host_NewGame ----")
    cache = first_index('Loaded program cache file "glbaseshaders_osx.cfg"')
    walk_begin = first_index("R9_WALK_START")
    walk_end = first_index("R9_WALK_END")
    baseline = first_index("Precache: Took")
    result = {"first_qml_log_s": timestamp(qml),
              "first_menu_present_s": timestamp(first_menu),
              "map_request_s": timestamp(map_request),
              "map_spawn_s": timestamp(map_load),
              "factory_complete_s": timestamp(cache),
              "factory_summary": events[cache][1] if cache is not None else None,
              "startup_preload": events[baseline][1] if baseline is not None else None}
    if first_menu is not None and map_request is not None:
        result["menu_wait_s"] = round(timestamp(map_request)-timestamp(first_menu), 3)
        result["new_links_in_menu"] = len(links(first_menu, map_request))
        result["validated_in_menu"] = len(links(first_menu, map_request, "GL_LINK_STATUS "))
        result["menu_intervals"] = interval_summary(first_menu, map_request)
    if cache is not None:
        if first_menu is not None and first_menu < cache:
            result["factory_after_first_menu_s"] = round(timestamp(cache) - timestamp(first_menu), 3)
            result["presents_before_factory_complete"] = interval_summary(first_menu, cache)["frames"]
        if map_request is not None and map_request < cache:
            result["factory_after_map_request_s"] = round(timestamp(cache) - timestamp(map_request), 3)
        status = links(0, cache, "GL_LINK_STATUS ")
        result["link_status_successes_before_factory_complete"] = sum(link[3] == "1" for link in status)
        result["link_status_failures_before_factory_complete"] = sum(link[3] != "1" for link in status)
    if walk_begin is not None and walk_end is not None:
        linked = links(walk_begin, walk_end)
        result["walk"] = {"new_links": len(linked), "new_link_pairs": [" ".join(row[4:]) for row in linked],
                          "link_preparation_ms": round(sum(float(row[3]) for row in linked), 3),
                          **interval_summary(walk_begin, walk_end)}
    result["exit"] = next((s for _, s in reversed(events) if s.startswith("exit ")), None)
    return result

print(json.dumps({p.parent.name: summarize(p) for p in map(Path, sys.argv[1:])}, indent=2))
