#!/usr/bin/env python3
"""Run a playtest against a staged native Black Mesa install."""
import argparse
import json
import math
import os
import re
import shutil
import signal
import subprocess
import sys
import time
from contextlib import contextmanager
from pathlib import Path
from tempfile import mkdtemp

sys.dont_write_bytecode = True

from content import Content, OUT, inventory
from desktop import Desktop, call, until
from evidence import console_metrics, image_metrics, reports, transient_flash
from menu import match, model

MAP_LINE = r"(?m)^map\s*:\s*([^\s]+)"
SETTINGS = ("mat_vsync", "mat_monitorgamma", "mat_queue_mode", "mat_fxaa_enabled",
            "mat_picmip", "cl_csm_qualitymode")
SETTINGS_TEST = ("1", "2.3", "0", "1", "2", "2")


def validate_stage(source):
    required = ("run.sh", "bms_osx", "bin/launcher.dylib", "bin/engine.dylib",
                "bms/bin/client.dylib", "bms/bin/server.dylib", "bms/gameinfo.txt")
    missing = [name for name in required if not (source / name).is_file()]
    if missing:
        raise RuntimeError(f"Incomplete native Black Mesa stage at {source}. Missing {', '.join(missing)}")
    if not re.search(rb'^\s*game\s+"Black Mesa"', (source / required[-1]).read_bytes(), re.M):
        raise RuntimeError(f"{source} is not a Black Mesa stage")
    subprocess.run(["lipo", source / "bms_osx", "-verify_arch", "arm64"], check=True, timeout=10)


def private_stage(source, destination):
    # Keep writes under this run, including Source's config, caches and savegames.
    def copy(src, dst):
        if Path(src).suffix.lower() in (".vpk", ".dylib"):
            Path(dst).symlink_to(Path(src).resolve(strict=True))
            return dst
        return shutil.copy2(src, dst)
    skip = shutil.ignore_patterns("console.log", "*.log", "screenshots", "save", "SAVE", "cache", "*.dmp")
    linked = []

    def ignore(directory, names):
        skipped = set(skip(directory, names))
        # Directory links lead to read-only dependencies (Qt). Link them, do not copy them.
        for name in set(names) - skipped:
            path = Path(directory, name)
            if path.is_symlink() and path.is_dir():
                linked.append(path)
                skipped.add(name)
        return skipped

    shutil.copytree(source, destination, copy_function=copy, ignore=ignore)
    for path in linked:
        (destination / path.relative_to(source)).symlink_to(path.resolve(strict=True))
    (destination / "bms/cfg").mkdir(exist_ok=True)


def games_in_group(group):
    output = subprocess.check_output(["ps", "-axo", "pid=,pgid=,comm="], text=True, timeout=8)
    return [int(pid) for line in output.splitlines() if line.strip()
            for pid, pgid, executable in [line.split(None, 2)]
            if int(pgid) == group and Path(executable).name == "bms_osx"]


class Game:
    def __init__(self, root, directory, timeout):
        self.root = root
        self.directory = directory
        self.mod = directory / "bms"
        self.cfg = self.mod / "cfg"
        self.timeout = timeout
        self.proc = None
        self.desktop = None
        self.serial = 0

    def alive(self):
        if self.proc.poll() is not None:
            raise RuntimeError(f"Black Mesa exited with status {self.proc.returncode}")
        return True

    def log(self):
        path = self.mod / "console.log"
        return path.read_text(errors="replace") if path.is_file() else ""

    @contextmanager
    def running(self, *, cold=False):
        bootstrap = self.cfg / "playtestboot.cfg"
        bootstrap.write_text('bind "F8" "exec playtestcommand"\nbind "F9" "toggleconsole"\n'
                             'hideconsole\necho PLAYTEST_BOOT_READY\n')
        # -nobreakpad: a test crash must leave a macOS report, not upload a minidump.
        args = ["/bin/bash", self.directory / "run.sh", "-nobreakpad", "-console", "-condebug",
                "-language", "english", "-novid", "+exec", "playtestboot"]
        if cold:
            args += ["-windowed", "-w", "1280", "-h", "720"]
        env = dict(os.environ, GAMEEXE="bms_osx", SteamAppId="362890", SteamGameId="362890")
        position = len(self.log())
        with (self.root / "launcher.log").open("ab") as log:
            self.proc = subprocess.Popen(args, cwd=self.directory, env=env, stdout=log,
                                         stderr=subprocess.STDOUT, start_new_session=True)
            try:
                pid = until(lambda: self.alive() and next(iter(games_in_group(self.proc.pid)), None),
                            self.timeout, "The wrapper never launched bms_osx")
                self.desktop = Desktop(pid)
                until(lambda: self.alive() and self.desktop.window(),
                      self.timeout, "Black Mesa never opened a visible window")
                self.desktop.activate()
                until(lambda: self.alive() and "PLAYTEST_BOOT_READY" in self.log()[position:],
                      self.timeout, "The startup cfg did not acknowledge in bms/console.log")
                yield self
            finally:
                self.stop()

    def stop(self):
        if self.proc.poll() is None:
            os.killpg(self.proc.pid, signal.SIGTERM)
            try:
                self.proc.wait(timeout=6)
            except subprocess.TimeoutExpired:
                os.killpg(self.proc.pid, signal.SIGKILL)
                self.proc.wait(timeout=6)
        if games_in_group(self.proc.pid):
            os.killpg(self.proc.pid, signal.SIGKILL)
            until(lambda: not games_in_group(self.proc.pid), 6, "Black Mesa process did not exit")

    def command(self, *commands):
        self.alive()
        self.serial += 1
        mark = f"PLAYTEST_COMMAND_{self.serial:06}"
        # One argument per echo: the console can interleave the words of two arguments with
        # lines printed by the server thread.
        body = f"hideconsole\necho {mark}_START\n" + "\n".join(commands) + f"\necho {mark}_END\n"
        file = self.cfg / "playtestcommand.cfg"
        temp = file.with_suffix(".tmp")
        temp.write_text(body)
        temp.replace(file)
        begin = len(self.log())

        def completed():
            self.alive()
            current = self.log()[begin:]
            start = current.find(mark + "_START")
            end = current.find(mark + "_END", max(start, 0))
            if start >= 0 and end > start:
                return current[start + len(mark + "_START"):end] or "\n"
            return None

        # Keys pressed while a level loads are dropped, so press again until the engine
        # answers. Every sixth attempt types the command, in case the binding is gone.
        attempts = 0

        def answered(seconds):
            try:
                return until(lambda: self.alive() and mark + "_START" in self.log()[begin:],
                             seconds, "The engine did not answer")
            except TimeoutError:
                return False

        deadline = time.monotonic() + self.timeout
        while True:
            attempts += 1
            if attempts % 6:
                self.desktop.key("f8")
            else:
                self.desktop.key("f9")
                time.sleep(.35)
                for key in "exec playtestcommand":
                    self.desktop.key(key if key != " " else "space")
                self.desktop.key("return")
            if answered(5) or time.monotonic() > deadline:
                break
        return until(completed, self.timeout, f"No console acknowledgement for {commands[0]}")

    def screenshot(self, name, *, quartz=False):
        self.alive()
        path = self.root / f"{name}.png"
        self.desktop.capture(path, quartz=quartz)
        return path

    def show_map(self, name):
        start = time.monotonic()
        self.command(f"map {name}", "wait 60", "gameui_hide", "hideconsole",
                     "cl_showfps 2", "status", "getpos 2")
        def ready():
            result = self.command("status", "getpos 2")
            maps = re.findall(MAP_LINE, result)
            # The server lists the map while the client is still loading it.
            players = re.findall(r"(?m)^#\s*\d+\s.*\s(spawning|active|connected|challenging)\s", result)
            return (maps and maps[-1] == name and "setpos_exact " in result
                    and "active" in players and "spawning" not in players)
        until(ready, self.timeout, f"No matching status and client view for {name}")
        elapsed = round(time.monotonic() - start, 2)
        time.sleep(2)
        return elapsed


class Suite:
    def __init__(self, game, menu, rows):
        self.game = game
        self.menu = menu
        self.rows = rows
        self.image_id = 0

    @property
    def desktop(self):
        return self.game.desktop

    def record(self, name, function):
        start = len(self.game.log())
        try:
            data = function() or {}
        except (OSError, RuntimeError, ValueError, subprocess.SubprocessError) as error:
            data = {"status": "fail", "error": str(error)}
            if isinstance(error, TimeoutError) and self.game.proc.poll() is None:
                path = self.game.root / f"timeout-{len(self.rows):03}.sample.txt"
                try:
                    result = subprocess.run(["/usr/bin/sample", str(self.desktop.pid), "1", "1",
                                             "-file", path], capture_output=True, text=True, timeout=10)
                    if result.returncode == 0 and path.is_file():
                        data["process_sample"] = path.name
                except (OSError, subprocess.SubprocessError):
                    pass
        metrics = console_metrics(self.game.log()[start:])
        row = {"name": name, "status": "pass", "console": metrics, **data}
        if row["status"] == "pass" and (metrics["error_spam"] or metrics["gl_lines"]):
            row["status"] = "review"
        self.rows.append(row)
        reports(self.game.root, self.rows)
        print(f'{row["status"]}: {name}', flush=True)
        return row["status"]

    def frame(self, label, quartz=False):
        self.image_id += 1
        slug = re.sub(r"[^a-z0-9]+", "-", label.casefold()).strip("-")[:80]
        return self.game.screenshot(f"{self.image_id:04}-{slug}", quartz=quartz)

    def find(self, label, seconds=8, contains=False):
        # Reuse one scratch image while polling. Keep the successful frame.
        path = self.game.root / "ocr-current.png"

        def visible():
            self.game.alive()
            self.desktop.capture(path)
            return match(self.desktop.ocr(path), label, contains=contains)

        observation = until(visible, seconds, f"Text never appeared on Black Mesa: {label}")
        return path, observation["bounds"]

    def click(self, label, *, contains=False):
        path, bounds = self.find(label, contains=contains)
        self.desktop.click(path, bounds)
        time.sleep(.45)

    def screenshot_check(self, name, label, *, contains=False):
        self.find(label, contains=contains)
        path = self.frame(name)
        return {"images": [path.name], "visible": label}

    def labels(self, *keys):
        return [self.menu["labels"][key] for key in keys]

    def main_menu(self):
        return self.screenshot_check("main-menu", self.menu["index"]["newgame"])

    def level(self, map_data, limit=None):
        name = map_data["map"]
        load_time = self.game.show_map(name)
        images = []
        views = []
        noclip_set = False
        for index, view in enumerate(map_data["views"][:limit]):
            actual = None
            if "origin" in view:
                commands = ["sv_cheats 1", "god"] if not noclip_set else []
                # Pause gravity in noclip and record the actual eye pose for each entity.
                if not noclip_set:
                    commands += ["noclip"]
                    noclip_set = True
                origin = view["origin"]
                position = [origin[0], origin[1], origin[2] + (12 if view["kind"] == "info_landmark" else 0)]
                commands += ["setpos_exact " + " ".join(map(str, position)),
                             "setang_exact " + " ".join(map(str, view["angles"])),
                             "wait 3", "getpos 2"]
                output = self.game.command(*commands)
                found = re.findall(r"setpos_exact ([\d. -]+);setang_exact ([\d. -]+)", output)
                if found:
                    actual = [[float(cell) for cell in item.split()] for item in found[-1]]
            basename = f"{name}-{index:02}-{view['kind']}"
            first = self.frame(basename)
            middle = self.game.root / "flash-middle.png"
            last = self.game.root / "flash-last.png"
            self.desktop.capture(middle)
            self.desktop.capture(last)
            metrics = image_metrics(first)
            if index == 0:
                shot = f"playtest{self.image_id:04}"
                self.game.command(f"jpeg {shot} 95")
                engine_file = self.game.mod / "screenshots" / f"{shot}.jpg"
                try:
                    until(lambda: engine_file.is_file() and engine_file.stat().st_size > 0,
                          4, "No engine JPEG")
                    target = self.game.root / engine_file.name
                    shutil.copyfile(engine_file, target)
                    metrics["engine_readback"] = image_metrics(target)
                    images.append(target.name)
                except TimeoutError:
                    metrics["flags"].append("engine JPEG missing")
            if transient_flash([first, middle, last]):
                metrics["flags"].append("transient flash")
                for suffix, source in (("middle", middle), ("last", last)):
                    target = first.with_stem(first.stem + "-" + suffix)
                    shutil.copyfile(source, target)
                    images.append(target.name)
            text = self.desktop.ocr(first)
            fps = next((int(m[1]) for o in text if (m := re.search(r"\b(\d+)\s*fps\b", o["text"], re.I))),
                       None)
            if actual and math.dist(actual[0], position) > 72:
                metrics["flags"].append("camera differs from requested origin")
            if "origin" in view and actual is None:
                metrics["flags"].append("camera position unverified")
            if fps is None:
                metrics["flags"].append("FPS unreadable")
            images.append(first.name)
            views.append({"view": view, "actual_origin_and_angles": actual, "fps": fps, **metrics})
        return {"status": "review" if any(v["flags"] for v in views) else "pass",
                "images": images, "load_seconds": load_time, "views": views}

    def smoke(self, inventory):
        self.record("Main menu", self.main_menu)
        first = next(m for m in inventory["maps"] if m["map"] == "bm_c1a0a")
        self.record("Smoke map bm_c1a0a", lambda: self.level(first, 1))

    def levels(self, inventory):
        for chapter in inventory["chapters"]:
            for entry in chapter["maps"]:
                if not entry["in_depot"]:
                    self.rows.append({"name": f'Chapter {chapter["chapter"]}: {entry["map"]}',
                                      "status": "skip", "reason": "No BSP in retail content"})
        def tour():
            for entry in inventory["maps"]:
                if not entry["views"]:
                    self.rows.append({"name": entry["map"], "status": "fail", "error": "Missing retail BSP"})
                    continue
                yield entry

        entries = iter(tour())
        # Recover to the next map after a crash or an unresponsive console.
        for entry in entries:
            with self.game.running(cold=True):
                while True:
                    status = self.record(entry["map"], lambda: self.level(entry))
                    if status == "fail":
                        break
                    entry = next(entries, None)
                    if entry is None:
                        return

    def ui(self):
        labels = self.menu["labels"]
        self.record("Main menu", self.main_menu)

        def visit(name, route, witness, contains=False):
            self.click(self.menu["index"].get(route) or labels[route])
            try:
                return self.screenshot_check(name, witness, contains=contains)
            finally:
                self.desktop.key("delete")
                time.sleep(.65)

        def new_game():
            self.click(self.menu["index"]["newgame"])
            result = self.screenshot_check("new-game", labels["startGame"], contains=True)
            self.click(labels["startGame"], contains=True)
            start = time.monotonic()
            until(lambda: self.game.alive() and "bm_c0a0a" in self.game.log()[offset:],
                  self.game.timeout, "New Game did not start the first chapter")
            result["launch_seconds"] = round(time.monotonic() - start, 2)
            return result

        # Exercise other main-menu pages before New Game leaves the front end.
        self.record("Achievements", lambda: visit("achievements", "achievements",
                                                 self.menu["achievements_progress"], contains=True))
        self.record("Server browser", lambda: visit("servers", "multiplayer", labels["columnName"], contains=True))
        for route, keys in {
            "game": ("gameOptions", "game_downloadFilter"),
            "input": ("inputOptions", "mouseOptions", "controllerOptions"),
            "bindings": ("binding_multiplayer",),
            "video": ("videoOptions",),
            "audio": ("audioOptions",),
            "credits": ("playCredits",),
        }.items():
            def options():
                self.click(self.menu["index"]["options"])
                images = []
                try:
                    if self.menu["routes"]["options"]["destination"] != route:
                        self.click(labels[route])
                    for key in keys:
                        try:
                            self.find(labels[key], seconds=2, contains=True)
                        except TimeoutError:
                            for attempt in range(10):
                                for _ in range(3):
                                    self.desktop.key("down")
                                try:
                                    self.find(labels[key], seconds=1, contains=True)
                                    break
                                except TimeoutError:
                                    if attempt == 9:
                                        raise
                        images.append(self.frame(f"options-{route}-{key}").name)
                    return {"images": images, "witnesses": [labels[key] for key in keys]}
                finally:
                    self.desktop.key("delete")
                    time.sleep(.65)
            self.record(f"Options / {route}", options)
        offset = len(self.game.log())
        self.record("New Game", new_game)
        self.record("Load campaign for pause and HUD", lambda: {"load_seconds": self.game.show_map("bm_c1a0a")})

        def hud():
            path = self.frame("hud")
            observations = self.desktop.ocr(path)
            fps = any(re.search(r"\d+\s*fps", item["text"], re.I) for item in observations)
            return {"status": "review" if fps else "fail", "images": [path.name],
                    "fps_overlay": fps, "ocr": [item["text"] for item in observations],
                    "review": "Inspect the HUD artwork and visibility at this chapter's spawn."}
        self.record("HUD", hud)
        self.desktop.key("escape")
        self.record("Pause menu", lambda: self.screenshot_check("pause", self.menu["index"]["resume"]))

        def save_game():
            self.click(self.menu["index"]["savegame"])
            witness = labels["createSave"]
            evidence = self.screenshot_check("save-game", witness, contains=True)
            before = {p: p.stat().st_mtime_ns for p in self.game.mod.glob("[sS][aA][vV][eE]/*.sav")}
            self.click(witness, contains=True)
            until(lambda: any(p.stat().st_mtime_ns != before.get(p)
                              for p in self.game.mod.glob("[sS][aA][vV][eE]/*.sav")),
                  20, "Save Game did not write a .sav")
            return evidence
        self.record("Save Game", save_game)

        def load_game():
            back = labels["back"]
            try:
                self.click(back)
            except TimeoutError:
                # The save request may have returned to gameplay directly.
                self.game.alive()
            try:
                self.find(self.menu["index"]["loadgame"], seconds=2)
            except TimeoutError:
                self.desktop.key("escape")
            self.click(self.menu["index"]["loadgame"])
            witness = self.menu["index"]["resume"]
            result = self.screenshot_check("load-game", witness, contains=True)
            start = len(self.game.log())
            self.click(witness, contains=True)
            until(lambda: self.game.alive() and re.search(r"loading.*\.sav|loadgame|restoring",
                                                         self.game.log()[start:], re.I),
                  self.game.timeout, "Load Game did not acknowledge loading a save")
            return result
        self.record("Load Game", load_game)
        self.desktop.key("escape")

    def settings_snapshot(self, name):
        paths = ("cfg/config.cfg", "cfg/video.txt", "video.txt", "videoconfig_mac.cfg",
                 "cfg/videoconfig_mac.cfg")
        directory = self.game.root / name
        directory.mkdir(exist_ok=True)
        found = {}
        for path in paths:
            source = self.game.mod / path
            if source.is_file():
                target = directory / path.replace("/", "-")
                shutil.copyfile(source, target)
                found[path] = str(target.relative_to(self.game.root))
        return found

    def measure_window(self, name):
        state = self.desktop.query()
        window = self.desktop.window()
        if window is None:
            raise RuntimeError("No visible window for measurement")
        path = self.frame(name, quartz=True)
        metrics = image_metrics(path)
        width = metrics["pixels"][0]
        expected = window["bounds"]["width"] * window["display_scale"]
        return {"images": [path.name], "window": window, "displays": state["displays"],
                "capture_scale": width / window["bounds"]["width"],
                "capture_matches_display": abs(width - expected) <= 2}

    def video_menu_modes(self):
        self.click(self.menu["index"]["options"])
        self.click(self.menu["labels"]["video"])
        self.find(self.menu["labels"]["videoOptions"], contains=True)
        self.click(self.menu["labels"]["video_displayMode"])
        modes = list(self.menu["video_modes"].values())
        images, states = [], {}
        for mode in [modes[1], modes[2], modes[0], modes[1]]:
            def current_mode():
                path = self.frame("video-mode-selection")
                text = self.desktop.ocr(path)
                row = match(text, self.menu["labels"]["video_displayMode"])
                if row:
                    center = row["bounds"]["y"] + row["bounds"]["height"] / 2
                    nearby = [o for o in text if abs(o["bounds"]["y"] + o["bounds"]["height"] / 2 - center) < .03]
                    return next((label for label in modes if match(nearby, label)), None)
                return None

            selected = until(current_mode, 7, "No recognized display mode on the QML video row")
            for _ in range(abs(modes.index(selected) - modes.index(mode))):
                self.desktop.key("right" if modes.index(selected) < modes.index(mode) else "left")
                time.sleep(.35)
            if current_mode() != mode:
                raise RuntimeError(f"Video menu did not select {mode}")
            try:
                self.click(self.menu["labels"]["applyChanges"], contains=True)
            except TimeoutError:
                if selected != mode:
                    raise
            try:
                self.click(self.menu["labels"]["apply"])
            except TimeoutError:
                pass
            time.sleep(1)
            state = self.measure_window(f"options-{mode}")
            states[mode] = state["window"]
            images.extend(state["images"])
        self.desktop.key("delete")
        return {"images": images, "window_by_mode": states, "status": "review",
                "review": "Check window decoration, fullscreen/Spaces and drawable extents against captures."}

    def windowing(self):
        self.record("Display modes through Options", self.video_menu_modes)

        def mode(name, width, height, windowed, borderless):
            text = self.game.command(f"mat_setvideomode {width} {height} {windowed} {borderless}",
                                     "wait 10", "mat_configcurrent")
            time.sleep(1)
            evidence = self.measure_window(name)
            actual = evidence["window"]["bounds"]
            # SDL may express the mode dimensions in points or in Retina backing pixels.
            widths = (actual["width"], evidence["capture_scale"] * actual["width"])
            evidence["expected"] = {"size": [width, height], "windowed": bool(windowed),
                                    "borderless": bool(borderless)}
            evidence["mat_configcurrent"] = text.strip()
            expected_flags = (f"MATSYS_VIDCFG_FLAGS_WINDOWED: {str(bool(windowed)).lower()}",
                              f"MATSYS_VIDCFG_FLAGS_NO_WINDOW_BORDER: {str(bool(borderless)).lower()}")
            if not all(flag in text for flag in expected_flags):
                evidence["status"] = "fail"
            elif not any(abs(w - width) <= 2 for w in widths):
                evidence["status"] = "review"
            if not evidence["capture_matches_display"]:
                evidence.setdefault("status", "review")
            return evidence

        self.record("Console windowed 1024×768", lambda: mode("windowed", 1024, 768, 1, 0))
        display = next((d for d in self.desktop.query()["displays"]
                        if d["id"] == self.desktop.window()["display"]), None)
        if display:
            w, h = display["pixels"]
            self.record("Console fullscreen", lambda: mode("fullscreen", w, h, 0, 0))
            self.record("Console borderless", lambda: mode("borderless", w, h, 1, 1))
        self.record("Console restore 1280×720", lambda: mode("windowed", 1280, 720, 1, 0))

        def resize_and_move():
            original = self.desktop.window()
            bounds = dict(original["bounds"], width=900, height=620)
            self.desktop.frame(bounds)
            window = until(lambda: (w := self.desktop.window()) and w["bounds"]["width"] == 900 and w,
                           8, "900-point resize did not take effect")
            evidence = self.measure_window("resized")
            other = next((d for d in self.desktop.query()["displays"] if d["id"] != window["display"]), None)
            if other:
                bounds.update(x=other["bounds"]["x"] + 80, y=other["bounds"]["y"] + 90)
                self.desktop.frame(bounds)
                until(lambda: (w := self.desktop.window()) and w["display"] == other["id"],
                      8, "Window did not move to the other display")
                moved = self.measure_window("second-display")
                evidence["moved"] = {k: v for k, v in moved.items() if k != "images"}
                evidence["images"].extend(moved["images"])
            else:
                evidence["display_move"] = "Skipped on a single-display host"
            return evidence
        self.record("Resize and move across displays", resize_and_move)

        def os_focus(action, hidden=False):
            before = self.measure_window(f"{action}-before")
            if action == "mission-control":
                self.desktop.shortcut("ctrl", "up")
                time.sleep(1)
                scene = self.game.root / "mission-control-desktop.png"
                call("get_desktop_state", screenshot_out_file=str(scene))
                if scene.is_file():
                    before["images"].append(scene.name)
                call("press_key", key="escape", scope="desktop")
                before["status"] = "review"
            else:
                self.desktop.shortcut("cmd", action)
                if hidden:
                    until(lambda: not self.desktop.window(), 8, f"Cmd-{action} did not hide the window")
                else:
                    until(lambda: not self.desktop.front(), 8, "Cmd-Tab did not change focus")
                if hidden:
                    # Reopen an already-running app by PID. No second instance is launched.
                    call("bring_to_front", pid=self.desktop.pid)
                    if not self.desktop.window():
                        call("press_key", key="tab", modifiers=["cmd"], scope="desktop")
                until(self.desktop.window, 8, "Window did not return")
            self.desktop.activate()
            after = self.measure_window(f"{action}-restored")
            return {**before, "images": before["images"] + after["images"], "restored": after["window"]}

        for key, hidden in (("tab", False), ("h", True), ("m", True), ("mission-control", False)):
            self.record(f"macOS {key} and restore", lambda: os_focus(key, hidden))

        def fullscreen_space():
            self.desktop.shortcut("ctrl", "cmd", "f")
            time.sleep(2)
            entered = self.measure_window("fullscreen-space")
            self.desktop.shortcut("ctrl", "cmd", "f")
            time.sleep(2)
            restored = self.measure_window("leave-fullscreen-space")
            return {"status": "review", "images": entered["images"] + restored["images"],
                    "entered": entered["window"], "restored": restored["window"],
                    "review": "Check the native Space transition. SDL may own fullscreen instead."}
        self.record("Native full-screen Space and restore", fullscreen_space)

        def mouse():
            self.game.show_map("bm_c1a0a")
            original = self.desktop.query()["cursor"]
            self.desktop.shortcut("cmd", "tab")
            until(lambda: not self.desktop.front(), 8, "Game retained foreground")
            unfocused = self.desktop.query()["cursor"]
            until(self.desktop.window, 8, "Game window disappeared")
            self.desktop.activate()
            focused = self.desktop.query()["cursor"]
            self.desktop.key("escape")
            path = self.frame("mouse-released-menu")
            self.find(self.menu["index"]["resume"])
            self.desktop.key("escape")
            return {"status": "review", "images": [path.name],
                    "cursor": {"playing": original, "unfocused": unfocused, "refocused": focused},
                    "review": "Confirm relative camera motion, cursor release on blur and recapture on return."}
        self.record("Mouse capture, focus release and menu", mouse)

        def settings():
            before = self.settings_snapshot("before-settings")
            original = self.measure_window("before-render-settings")
            commands = [f"{name} {value}" for name, value in zip(SETTINGS, SETTINGS_TEST)]
            text = self.game.command(*commands, "wait 10", *SETTINGS, "mat_configcurrent",
                                     "host_writeconfig", "mat_savechanges")
            changed = self.measure_window("after-render-settings")
            return {"images": original["images"] + changed["images"], "before_files": before,
                    "written_files": self.settings_snapshot("written-settings"),
                    "runtime_values": text.strip(),
                    "status": "pass" if setting_values(text) == list(map(float, SETTINGS_TEST)) else "review"}
        self.record("Vsync, gamma, multicore, FXAA, texture and shader quality", settings)

        def quit_shortcut():
            self.desktop.shortcut("cmd", "q")
            status = self.game.proc.wait(timeout=15)
            return {"exit_status": status, "status": "pass" if status == 0 else "fail"}
        self.record("Quit via Cmd-Q", quit_shortcut)

    def after_restart(self):
        def verify():
            text = self.game.command(*SETTINGS, "mat_configcurrent")
            values = setting_values(text)
            expected = list(map(float, SETTINGS_TEST))
            snapshots = self.settings_snapshot("after-restart")
            return {"status": "pass" if values == expected and snapshots else "fail",
                    "runtime": dict(zip(SETTINGS, values)), "expected": dict(zip(SETTINGS, expected)),
                    "files": snapshots}
        self.record("Settings after restart", verify)

        def quit_menu():
            self.click(self.menu["index"]["quit"])
            self.find(self.menu["labels"]["quitTitle"], contains=True)
            self.find(self.menu["labels"]["cancel"], contains=True)
            target = self.frame("quit-confirmation")
            self.click(self.menu["labels"]["quit"])
            status = self.game.proc.wait(timeout=15)
            return {"images": [target.name], "exit_status": status,
                    "status": "pass" if status == 0 else "fail"}
        self.record("Quit via menu", quit_menu)


def setting_values(text):
    values = []
    for name in SETTINGS:
        match_value = re.search(rf'(?m)^"?{name}"?\s*=\s*"?(-?[\d.]+)', text)
        values.append(float(match_value[1]) if match_value else None)
    return values


def main():
    def interrupted(signum, frame):
        raise KeyboardInterrupt(signal.Signals(signum).name)
    signal.signal(signal.SIGTERM, interrupted)

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game_dir", type=Path)
    parser.add_argument("suite", choices=("smoke", "levels", "ui", "windowing", "all"))
    parser.add_argument("--timeout", type=float, default=120, help="Seconds for launch or console operation")
    parser.add_argument("--map", action="append", help="Limit the levels suite to this map. May be repeated.")
    args = parser.parse_args()
    OUT.mkdir(parents=True, exist_ok=True)
    root = Path(mkdtemp(prefix=f"{args.suite}-", dir=OUT))
    print(f"Evidence directory {root}", flush=True)
    rows = []
    phase = "Preflight"
    try:
        source = args.game_dir.resolve(strict=True)
        validate_stage(source)
        if args.timeout <= 0:
            raise ValueError("--timeout must be positive")
        if args.map and args.suite != "levels":
            raise ValueError("--map is available for the levels suite")
        permissions = call("check_permissions")
        if not (permissions["accessibility"] and permissions["screen_recording"]):
            raise RuntimeError(f"Cua Driver permissions missing: {permissions}")
        depot = Content(source / "bms")
        menus = model(depot)
        (root / "menu-model.json").write_text(json.dumps(menus, indent=2) + "\n")
        maps = inventory(depot) if args.suite in ("smoke", "levels", "all") else None
        if args.map:
            unknown = set(args.map) - {m["map"] for m in maps["maps"]}
            if unknown:
                raise ValueError(f"Maps are absent from the depot: {', '.join(sorted(unknown))}")
            maps["maps"] = [m for m in maps["maps"] if m["map"] in args.map]
        if maps:
            (root / "viewpoints.json").write_text(json.dumps(maps, indent=2) + "\n")
        directory = root / "game"
        private_stage(source, directory)
        game = Game(root, directory, args.timeout)
        suite = Suite(game, menus, rows)
        names = ("smoke", "levels", "ui", "windowing") if args.suite == "all" else (args.suite,)
        for name in names:
            phase = f"Launch / {name}"
            if name == "levels":
                suite.levels(maps)
            else:
                with game.running(cold=True):
                    phase = name
                    callback = getattr(suite, name)
                    callback(maps) if name == "smoke" else callback()
            if name == "windowing":
                phase = "Relaunch / settings persistence"
                with game.running():
                    suite.after_restart()
    except (OSError, RuntimeError, ValueError, subprocess.SubprocessError, KeyboardInterrupt) as error:
        rows.append({"name": phase, "status": "fail", "error": str(error)})
        print(error, file=sys.stderr)
    finally:
        reports(root, rows)
    return int(any(row["status"] == "fail" for row in rows))


if __name__ == "__main__":
    raise SystemExit(main())
