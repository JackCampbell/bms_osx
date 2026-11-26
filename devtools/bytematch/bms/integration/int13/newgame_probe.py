#!/usr/bin/env python3
"""Start a new game from the main menu of a staged Darwin game, by keyboard.

    newgame_probe.py <game-dir>

Return opens the highlighted entry of each BlackMesaUI page.  Each step keeps a
window capture; the run passes when the server reports the first campaign map.
"""
import re
import sys
import time
from pathlib import Path
from tempfile import mkdtemp

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "macos/playtest"))

import run
from content import OUT
from desktop import Desktop

Desktop.quartz_only = True
source = Path(sys.argv[1]).resolve(strict=True)
run.validate_stage(source)
root = Path(mkdtemp(prefix="newgame-", dir=OUT))
print(f"Evidence directory {root}", flush=True)
directory = root / "game"
run.private_stage(source, directory)
game = run.Game(root, directory, 240)


def look(name):
    path = game.screenshot(name, quartz=True)
    words = [item["text"] for item in game.desktop.ocr(path)]
    print(f"{name}: {words}", flush=True)
    return words


with game.running(cold=True):
    time.sleep(5)
    look("0-main-menu")
    start = len(game.log())
    for step in range(1, 5):
        game.desktop.key("return")
        time.sleep(4)
        look(f"{step}-after-return")
        if re.search(r"bm_c0a0a|Redownloading all lightmaps|LevelInit", game.log()[start:]):
            break
    began = time.monotonic()

    def playing():
        status = game.command("status", "getpos 2")
        maps = re.findall(run.MAP_LINE, status)
        players = re.findall(r"(?m)^#\s*\d+\s.*\s(spawning|active)\s", status)
        return status if maps and "active" in players else None

    status = run.until(playing, 240, "no active player after the menu steps")
    print(f"map {re.findall(run.MAP_LINE, status)[-1]} active after {time.monotonic() - began:.0f} s")
    for pause in (5, 25):
        time.sleep(pause)
        look(f"playing-after-{pause}")
(root / "console.log").write_text(game.log())
print("done")
