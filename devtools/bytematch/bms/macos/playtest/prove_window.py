#!/usr/bin/env python3
"""Exercise the driver against an owned Cocoa window."""
import json
import subprocess
import time

from content import OUT
from desktop import Desktop, build_helper, call, until
from evidence import image_metrics, reports
from menu import match

root = OUT / "fixture"
root.mkdir(parents=True, exist_ok=True)
binary = build_helper("window_fixture")
with (root / "app.log").open("w") as log:
    proc = subprocess.Popen([binary], stdout=log, stderr=subprocess.STDOUT)
    try:
        desktop = Desktop(proc.pid)
        rows = []
        until(desktop.window, 12, "Fixture window did not open")
        desktop.activate()
        time.sleep(.6)
        original = desktop.window()
        path = root / "cua-window.png"
        size = desktop.capture(path)
        text = desktop.ocr(path)
        label = match(text, "Black Mesa Playtest Fixture")
        assert label, text
        desktop.click(path, label["bounds"])
        until(lambda: "click received" in (root / "app.log").read_text(), 5, "Cua click was not delivered")
        quartz = root / "quartz-window.png"
        quartz_size = desktop.capture(quartz, quartz=True)
        scale = original["display_scale"]
        assert abs(quartz_size[0] - original["bounds"]["width"] * scale) <= 2
        rows.append({"name": "Windowed, OCR and click", "status": "pass",
                     "images": [path.name, quartz.name], "window": original,
                     "cua_pixels": size, "quartz_pixels": quartz_size})
        bounds = dict(original["bounds"], width=720, height=460)
        call("set_window_frame", **desktop.address(), **bounds)
        resized = until(lambda: (w := desktop.window()) and w["bounds"]["width"] == 720 and w,
                        8, "Resize did not take effect")
        desktop.shortcut("ctrl", "cmd", "f")
        full = until(lambda: (w := desktop.window()) and w["bounds"]["width"] > resized["bounds"]["width"] and w,
                     15, "Fullscreen did not take effect")
        time.sleep(1)
        path = root / "fullscreen.png"
        size = desktop.capture(path, quartz=True)
        assert abs(size[0] - full["bounds"]["width"] * full["display_scale"]) <= 2
        rows.append({"name": "Resize and full-screen Space", "status": "pass", "images": [path.name],
                     "resized": resized, "fullscreen": full, "metrics": image_metrics(path)})
        desktop.shortcut("ctrl", "cmd", "f")
        until(lambda: (w := desktop.window()) and w["bounds"]["width"] == 720, 15,
              "Exit from fullscreen did not restore the previous size")
        alternate = next((d for d in desktop.query()["displays"] if d["scale"] != scale), None)
        if alternate:
            bounds = dict(resized["bounds"], x=alternate["bounds"]["x"] + 120,
                          y=alternate["bounds"]["y"] + 120)
            desktop.frame(bounds)
            moved = until(lambda: (w := desktop.window()) and w["display"] == alternate["id"] and w,
                          8, "Fixture did not move to the alternate display")
            path = root / "alternate-display.png"
            size = desktop.capture(path, quartz=True)
            assert abs(size[0] - moved["bounds"]["width"] * moved["display_scale"]) <= 2
            rows.append({"name": "Alternate display backing scale", "status": "pass",
                         "images": [path.name], "window": moved, "pixels": size})
        desktop.shortcut("cmd", "q")
        assert proc.wait(timeout=10) == 0
        rows.append({"name": "Restore and quit", "status": "pass"})
        reports(root, rows)
        print(json.dumps(rows))
    finally:
        if proc.poll() is None:
            proc.terminate()
            try:
                proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait()
