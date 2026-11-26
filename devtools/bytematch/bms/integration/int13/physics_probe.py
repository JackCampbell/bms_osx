#!/usr/bin/env python3
"""Drop a physics prop in a staged Darwin game and follow where it goes.

    physics_probe.py <game-dir> [map]

The crate is created in front of the player.  Physics works when the object
exists, moves under gravity and comes to rest.
"""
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
level = sys.argv[2] if len(sys.argv) > 2 else "bm_c1a0a"
run.validate_stage(source)
root = Path(mkdtemp(prefix="physics-", dir=OUT))
print(f"Evidence directory {root}", flush=True)
directory = root / "game"
run.private_stage(source, directory)
game = run.Game(root, directory, 180)

with game.running(cold=True):
    print(f"loaded {level} in {game.show_map(level)} s", flush=True)
    time.sleep(3)
    print(game.command("sv_cheats 1", "ent_create prop_physics model models/props_junk/wood_crate001a.mdl "
                       "targetname int13crate", "ent_dump int13crate", "physics_report_active"), flush=True)
    game.screenshot("created", quartz=True)
    for pause in (1, 3, 10):
        time.sleep(pause)
        print(f"--- after another {pause} s")
        print(game.command("ent_dump int13crate", "physics_report_active"), flush=True)
    game.screenshot("settled", quartz=True)
(root / "console.log").write_text(game.log())
print("done")
