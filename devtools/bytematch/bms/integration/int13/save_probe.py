#!/usr/bin/env python3
"""Load a map in a staged Darwin game, save, reload the save and keep the evidence.

    save_probe.py <game-dir> [map]

Uses the playtest harness (private stage, F8 console commands, window capture).
The save file, console log and captures stay in the printed evidence directory.
"""
import shutil
import sys
import time
from pathlib import Path
from tempfile import mkdtemp

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "macos/playtest"))

import run
from content import OUT
from desktop import until

source = Path(sys.argv[1]).resolve(strict=True)
level = sys.argv[2] if len(sys.argv) > 2 else "bm_c1a0a"
run.validate_stage(source)
root = Path(mkdtemp(prefix="save-", dir=OUT))
print(f"Evidence directory {root}", flush=True)
directory = root / "game"
run.private_stage(source, directory)
game = run.Game(root, directory, 180)


def view(name):
    game.screenshot(name, quartz=True)
    shot = name.replace("-", "")
    game.command(f"jpeg {shot} 90")
    path = game.mod / "screenshots" / f"{shot}.jpg"
    until(lambda: path.is_file() and path.stat().st_size > 0, 10, "no engine JPEG")
    shutil.copyfile(path, root / path.name)
    print(f"{name}: {game.command('status', 'getpos 2').strip()}", flush=True)


with game.running(cold=True):
    print(f"loaded {level} in {game.show_map(level)} s", flush=True)
    for pause in (5, 15, 30):
        time.sleep(pause)
        view(f"map-after-{pause}")
    print(game.command("save int13mac").strip(), flush=True)
    saves = lambda: list(game.mod.glob("[sS][aA][vV][eE]/int13mac.sav"))
    until(lambda: saves() and saves()[0].stat().st_size > 0, 30, "no save file")
    time.sleep(3)
    saved = saves()[0]
    shutil.copyfile(saved, root / "int13mac.sav")
    print(f"saved {saved} ({saved.stat().st_size} bytes)", flush=True)
    game.command("sv_cheats 1", "noclip", "setpos_exact 0 0 4000")
    view("moved")
    start = len(game.log())
    game.command("load int13mac")
    time.sleep(10)

    def restored():
        return level in game.command("status")

    until(restored, 120, "the map did not come back after load")
    time.sleep(5)
    view("loaded")
    (root / "load-console.txt").write_text(game.log()[start:])
shutil.copyfile(game.mod / "console.log", root / "console.log")
print("done")
