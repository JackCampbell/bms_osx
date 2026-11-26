"""Cua Driver input and Quartz or Vision measurements for an owned window."""
import json
import subprocess
import time
from pathlib import Path

from PIL import Image

from content import OUT

CUA = Path.home() / ".local/bin/cua-driver"


def call(tool, **args):
    result = subprocess.run([CUA, "call", tool, json.dumps(args)], text=True,
                            capture_output=True, timeout=25)
    if result.returncode:
        raise RuntimeError(f"{tool}: {result.stderr or result.stdout}")
    data = json.loads(result.stdout)
    if data.get("isError") or data.get("error") or data.get("status") == "error":
        raise RuntimeError(f"{tool}: {data}")
    return data


def build_helper(name):
    directory = OUT / "tools"
    directory.mkdir(parents=True, exist_ok=True)
    binary = directory / name
    source = Path(__file__).with_name(name + ".swift")
    if not binary.exists() or binary.stat().st_mtime_ns < source.stat().st_mtime_ns:
        subprocess.run(["swiftc", "-suppress-warnings", "-module-cache-path", directory / "cache",
                        source, "-o", binary], check=True, timeout=120)
    return binary


def until(predicate, seconds, description):
    end = time.monotonic() + seconds
    while time.monotonic() < end:
        value = predicate()
        if value:
            return value
        time.sleep(.25)
    raise TimeoutError(description)


class Desktop:
    # Set once the driver's capture stops answering; Quartz captures replace it.
    quartz_only = False

    def __init__(self, pid):
        self.pid = pid
        self.helper = build_helper("window")

    def query(self):
        return json.loads(subprocess.check_output([self.helper, str(self.pid)], timeout=8))

    def front(self):
        return self.query()["front_pid"] == self.pid

    def window(self):
        windows = [w for w in self.query()["windows"] if w["onscreen"]
                   and w["bounds"]["width"] >= 200 and w["bounds"]["height"] >= 150]
        return max(windows, key=lambda w: w["bounds"]["width"] * w["bounds"]["height"],
                   default=None)

    def address(self):
        window = self.window()
        if not window:
            raise RuntimeError("No visible Black Mesa window")
        return {"pid": self.pid, "window_id": window["id"]}

    def activate(self):
        call("bring_to_front", **self.address())
        until(self.front, 5, "Window failed to activate")

    def key(self, key, *modifiers):
        if self.front():
            call("press_key", key=key, modifiers=modifiers, scope="desktop")
        else:
            call("press_key", key=key, modifiers=modifiers, delivery_mode="foreground",
                 **self.address())

    def shortcut(self, *keys):
        if not self.front():
            raise RuntimeError("Black Mesa is not the foreground app")
        call("hotkey", keys=keys, scope="desktop")

    def capture(self, path, quartz=False):
        address = self.address()
        if not (quartz or Desktop.quartz_only):
            try:
                call("get_window_state", **address, max_elements=30,
                     screenshot_out_file=str(path))
            except subprocess.TimeoutExpired:
                print("cua-driver capture timed out, using screencapture from here on", flush=True)
                Desktop.quartz_only = True
        if quartz or Desktop.quartz_only:
            subprocess.run(["/usr/sbin/screencapture", "-x", "-o", "-l",
                            str(address["window_id"]), path], check=True, timeout=15)
        with Image.open(path) as image:
            return image.size

    def ocr(self, path):
        return json.loads(subprocess.check_output([self.helper, "ocr", path], timeout=15))

    def click(self, path, bounds):
        fx, fy = (bounds["x"] + bounds["width"] / 2, bounds["y"] + bounds["height"] / 2)
        window = self.window()
        main = next((d for d in self.query()["displays"] if d["main"]), None)
        if window and main and window["display"] == main["id"] and self.front():
            # Cua's unscoped desktop click uses real pixels on the main display.
            # Translate from the window's logical frame, independent of capture scale.
            origin = main["bounds"]
            frame = window["bounds"]
            x = frame["x"] + fx * frame["width"] - origin["x"]
            y = frame["y"] + fy * frame["height"] - origin["y"]
            if 0 <= x < origin["width"] and 0 <= y < origin["height"]:
                scale = main["scale"]
                call("click", x=round(x * scale), y=round(y * scale), scope="desktop")
                return
        with Image.open(path) as image:
            x, y = fx * image.width, fy * image.height
        call("click", **self.address(), x=round(x), y=round(y), delivery_mode="foreground")

    def frame(self, bounds):
        return call("set_window_frame", **self.address(), **bounds)
