#!/usr/bin/env python3
"""Add-ons -> Games flow, in the background: start in Black Mesa with the stand-in reporting Workshop item 2424633574,
open the Games page through the stage-only QML hook (bms/custom/r12hook), take jpegs, then run the page's own
requestSwitch() and switchGame() (what its row and the Switch button call), which runs `changegame "<folder>"`.
The engine then restarts in-process into Blue Shift; the Blue Shift side's cfg (cfgs/addons-bshift.cfg) takes it on.

usage: addons.py <name> [timeout]
       addons.py <name> <timeout> --newgame   New Game through Blue Shift's own menu (hook copy in bshift/custom)
"""
import os, subprocess, sys, time
from pathlib import Path

LANE = Path("/Volumes/Expansion/mac-ports/blackmesa-work/bms-r12-blueshift")
BMS = LANE / "s1/bms"
name = sys.argv[1]
timeout = sys.argv[2] if len(sys.argv) > 2 else "420"
newgame = "--newgame" in sys.argv
if newgame:
    BMS = LANE / "s1/ws/2424633574/bshift"   # requests and console go to the Blue Shift folder
    run = subprocess.Popen([sys.executable, "-I", str(LANE / "tools/run.py"), name, timeout, str(LANE / "cfgs/newgame.cfg")])
else:
    run = subprocess.Popen([sys.executable, "-I", str(LANE / "tools/run.py"), name, timeout, str(LANE / "cfgs/addons-bshift.cfg"),
                            "--bms", "--ugc", "--bmscfg", str(LANE / "cfgs/addons-bms.cfg")])
req = BMS / "r12-request.txt"
log = BMS / "console.log"


def wait_for(marker, limit=240):
    t = time.time()
    while time.time() - t < limit:
        if run.poll() is not None:
            return False
        if log.exists() and marker in log.read_text(errors="replace"):
            return True
        time.sleep(0.5)
    return False


def send(text, pause):
    tmp = req.with_suffix(".new")
    tmp.write_text(text + "\n")
    tmp.replace(req)
    print("request:", text, flush=True)
    time.sleep(pause)


steps = [
    # The main menu's own Add-ons entry (routeview-index.qml activate): refreshes the Games tab, opens Add-ons.
    ("index", 3), ("! router.currentRoute.name + ' ' + typeof router.currentItem.activate", 1),
    ("! router.currentItem.activate('addons')", 3), ("_ jpeg r12_addons 90", 2),
    ("games", 3), ("_ jpeg r12_games 90", 2),
    ("! JSON.stringify(BlackMesaEngine.listModEntries())", 1),
    ("! router.currentItem.requestSwitch(router.currentItem.selectedGame)", 2), ("_ jpeg r12_games_confirm 90", 2),
    ("! router.currentItem.switchGame()", 1),
]
if "--probe" in sys.argv:   # why the Games tab is (not) in Add-ons' tab bar
    steps = [("! JSON.stringify([typeof router.currentItem.activate, router.currentRoute.name, BlackMesaUtils.hasCustomGames])", 1),
             ("! router.currentItem.activate('addons')", 3),
             ("! JSON.stringify([router.currentRoute.name, BlackMesaUtils.hasCustomGames, L10n.strings.menus.games, typeof BlackMesaUtils.refreshCustomGames])", 1),
             ("! BlackMesaUtils.refreshCustomGames()", 1),
             ("! JSON.stringify([BlackMesaUtils.hasCustomGames, BlackMesaEngine.listModEntries().map(function (g) { return [g.gameDirectory, BlackMesaUtils.isBlackMesaGame(g)] })])", 1),
             ("_ jpeg r12_probe 90", 2), ("_ quit", 3)]
if newgame:
    steps = [("newgame", 3), ("_ jpeg r12_newgame 90", 2),
             ("! router.currentItem.loadMapRequest('bs_c0m0a', BlackMesaEngine.getLocalizedString('#BSHIFT_Chapter1_Title'))", 5)]
time.sleep(3)   # run.py removes the old console.log first
if wait_for("R12BS_MENU"):
    if os.environ.get("R12_LLDB"):
        # Attach lldb to the background game, let it run, and print every stack when it stops on a fault.
        pid = subprocess.run(["pgrep", "-f", "bms-r12-blueshift/s1/bms_osx"], capture_output=True, text=True).stdout.split()[0]
        out = LANE / "evidence" / name / "lldb.txt"
        subprocess.Popen(["lldb", "-p", pid, "--batch", "-o", "process handle SIGSEGV SIGBUS SIGILL SIGABRT -s true -p false",
                          "-o", "continue", "-k", "bt 40", "-k", "image list engine.dylib materialsystem.dylib", "-k", "kill", "-k", "quit"],
                         stdout=open(out, "w"), stderr=subprocess.STDOUT)
        time.sleep(30)
    time.sleep(5)
    for text, pause in steps:
        if run.poll() is not None:
            break
        send(text, pause)
else:
    print("menu marker never arrived", flush=True)
run.wait()
