#!/usr/bin/env python3
"""First-session stutter run: menu, the user's chapter 2 save, a scripted route and a map transition.

usage: stutterwalk.py <stage> <out-dir> [--cold] [--menu SECS] [-- extra launch args, e.g. -gl or -metal]

Built for lane bms-metal-stutter (the user's "multi-second stutters" in their first Metal session on int27):

1. The game starts at the menu (renderer from the stage's saved choice unless an extra arg says otherwise) and
   stays there --menu seconds (default 20), as a player would.
2. `load autosave` (the stage carries the user's saves; its newest is bm_c2a1a).
3. On bm_c2a1a: god, notarget, then 15 s of walking (+forward, a turn and a jump every few seconds) from the
   save's spot and from each of the map's spawn points and landmarks in turn (~2.5 minutes).
4. The map's own transition to bm_c2a1b (`ent_fire c2a1a_c2a1b_changelevel ChangeLevel` from its landmark).
5. 30 s of walking on bm_c2a1b, then a normal quit.

--cold deletes the stage's tometal pipeline archive and recipe list (bms/mtlpipelines*), its shader translation
cache (bms/mtlshadercache/, and the single-file bms/mtlshadercache.bin of earlier builds) and the stage's own
macOS Metal/GL cache (DARWIN_USER_CACHE_DIR/<bundle id>) first. The bundle id must be a private one: the run
refuses the game's own (com.crowbarcollective.blackmesa).

mat_vsync comes from STUT_VSYNC (default 1, the user's setting), the resend wait from STUT_BLOCK_TIMEOUT (60 s).
STUT_VIDEOMODE="<w> <h>" sets that window mode at start, before the save loads (launch.sh's -w 1280 -h 720 come first
on the command line, and a +mat_setvideomode there does not take effect).
STUT_LLDB=<log> attaches lldb to the game once the save or map has loaded and writes every thread's stack there if it
crashes (a test stage's own game: its signature allows it). The game runs with -gl_trace_frames: stdout
has GL_PRESENT per rendered frame and, under Metal, GL_SHOWN per drawable presented. Phase markers (STUT_*)
are echoed to the same stdout. stutterstats.py (run at the end into stats.txt) lists the hitches.

The driver steps the game through a test-only QML timer (bms/custom/stuttest, removed afterwards) that runs each
new line of cfg/stutctl.txt once; each command block ends by echoing its marker into console.log.
"""
import os
import re
import shutil
import subprocess
import sys
import time
from pathlib import Path

LAUNCH = "/Volumes/Expansion/mac-ports/blackmesa-work/playtest/nofocus/launch.sh"
FRONTWATCH = "/Volumes/Expansion/mac-ports/blackmesa-work/playtest/nofocus/frontwatch"
HERE = Path(__file__).resolve().parent

# bm_c2a1a: the spawn points and landmarks (entity lump), walked from in turn.
ROUTE = [(888, -960, 32), (-1292.69, -37.47, 97), (-682, 846, 33), (-590, 424, 33), (-816, 216, 97),
         (-1280, 560, -191), (-1408, 768, -191), (2342, -2030, 88), (768, 800, 80)]
# STUT_ROUTE="x y z;x y z;...": the spots walked from on the save's map instead of bm_c2a1a's ("" for none), and
# STUT_NOTRANSITION=1: no level change and second walk (lane bms-r12-archive: a walk on another map from a save).
if "STUT_ROUTE" in os.environ:
    ROUTE = [tuple(float(v) for v in spot.split()) for spot in os.environ["STUT_ROUTE"].split(";") if spot.strip()]
NO_TRANSITION = os.environ.get("STUT_NOTRANSITION") == "1"
SEGMENT = float(os.environ.get("STUT_SEGMENT", "15"))
WALK2 = float(os.environ.get("STUT_WALK2", "30"))
SAVE = os.environ.get("STUT_SAVE", "autosave")	# the user's newest save (bm_c2a1a)
MENU_ONLY = os.environ.get("STUT_MENU_ONLY") == "1"
# STUT_LOADONLY=<secs>: the save load alone (lane bms-metal-firstload): after the map-load hook, stay that long, quit.
LOAD_ONLY = float(os.environ.get("STUT_LOADONLY", "0"))
# STUT_MAP=<map> (with STUT_MAPWALK=<secs>, default 30): `+map <map>` with cheats instead of the save, then a walk
# from the spawn point (forward, turns and jumps), then quit: the corpus recordings of lane bms-metal-firstload.
MAP = os.environ.get("STUT_MAP", "")
MAPWALK = float(os.environ.get("STUT_MAPWALK", "30"))
# STUT_GAMEDIR=bshift: another game folder of the stage (Blue Shift), passed to launch.sh as BMS_GAME.
GAMEDIR = os.environ.get("STUT_GAMEDIR", "bms")
# STUT_ENDWAIT=<secs>: stay that long after the route before quitting (tometal saves its recipe list every 20 s and a
# quit can leave through _exit: 22 s keeps the route's last pipelines in bms/mtlpipelines.bin).
ENDWAIT = float(os.environ.get("STUT_ENDWAIT", "0"))
# STUT_LOADWAIT=<secs>: how long a save or map load may take (default 300; a busy USB disk needs more).
LOADWAIT = float(os.environ.get("STUT_LOADWAIT", "300"))
# Seconds before a block is sent again. When a slow disk holds frames back, a block resent too early can be lost or
# run twice (god and notarget toggle), which voids the walk: raise it on a busy machine.
BLOCK_TIMEOUT = float(os.environ.get("STUT_BLOCK_TIMEOUT", "60"))

argv = sys.argv[1:]
extra = []
if "--" in argv:
    extra = argv[argv.index("--") + 1:]
    argv = argv[:argv.index("--")]
cold = "--cold" in argv
menu_secs = 20.0
if "--menu" in argv:
    menu_secs = float(argv[argv.index("--menu") + 1])
pos = [a for i, a in enumerate(argv) if not a.startswith("--") and (i == 0 or argv[i - 1] != "--menu")]
stage, out = Path(pos[0]).resolve(), Path(pos[1]).resolve()
out.mkdir(parents=True, exist_ok=True)

exe = (stage / "bms_osx").read_bytes()
m = re.search(rb"<string>(com\.crowbarcollective\.[a-z0-9]+)</string>", exe)
bundle = m.group(1).decode() if m else ""
if not bundle or bundle == "com.crowbarcollective.blackmesa":
    sys.exit(f"stage {stage} has bundle id {bundle!r}: give it a private one first (private_bundle_id.sh)")
cache = Path(subprocess.run(["getconf", "DARWIN_USER_CACHE_DIR"], capture_output=True, text=True).stdout.strip()) / bundle
# A game of this stage still quitting (or killed) keeps writing its archive and cache: wait for it.
for _ in range(120):
    if not subprocess.run(["pgrep", "-f", f"{stage}/bms_osx"], capture_output=True).stdout.strip():
        break
    time.sleep(1)
else:
    sys.exit(f"a game of {stage} is still running")
notes = [f"bundle id {bundle}", f"cache {cache} exists before: {cache.exists()}"]
if cold:
    shutil.rmtree(stage / GAMEDIR / "mtlpipelines", ignore_errors=True)
    (stage / GAMEDIR / "mtlpipelines.bin").unlink(missing_ok=True)
    (stage / GAMEDIR / "mtlshadercache.bin").unlink(missing_ok=True)
    shutil.rmtree(stage / GAMEDIR / "mtlshadercache", ignore_errors=True)
    shutil.rmtree(cache, ignore_errors=True)
    if cache.exists() or (stage / GAMEDIR / "mtlpipelines").exists() or (stage / GAMEDIR / "mtlshadercache.bin").exists() \
            or (stage / GAMEDIR / "mtlshadercache").exists():
        sys.exit("cold: the cache or archive came back after deletion")
    notes.append("cold: removed bms/mtlpipelines*, bms/mtlshadercache* and the stage's Metal cache (verified gone)")
# The transition autosaves over autosave.sav: every run starts from the saves the stage had on its first run.
saves, orig = stage / GAMEDIR / "save", stage / GAMEDIR / "save.stut-orig"
if saves.exists() or orig.exists():
    if not orig.exists():
        shutil.copytree(saves, orig)
    shutil.rmtree(saves, ignore_errors=True)
    shutil.copytree(orig, saves)
    notes.append(f"saves restored from {orig.name}")
arch = stage / GAMEDIR / "mtlpipelines"
notes.append(f"tometal archive shards before: {len(list(arch.glob('*.metalarchive'))) if arch.exists() else 0}, "
             f"recipe list: {(stage / 'bms' / 'mtlpipelines.bin').exists()}")

cfg = stage / GAMEDIR / "cfg"
ctl = cfg / "stutctl.txt"
ctl.write_text("0\n")
ctlcfg = cfg / "stutctl.cfg"
ctlcfg.write_text("\n")
vsync = os.environ.get("STUT_VSYNC", "1")
videomode = os.environ.get("STUT_VIDEOMODE", "")
# STUT_TICK: frames between two reads of cfg/stutctl.cfg (default 5). Each read opens a file on the stage's disk from
# the main thread; on a busy USB disk one can take 200-350 ms (lane bms-r12-coldhitch), so hitch runs use more.
TICK = int(os.environ.get("STUT_TICK", "5"))
(cfg / "stutwalk.cfg").write_text("\n".join([
    # engine_no_focus_sleep: a test window never has focus; at its default (50) the engine sleeps every frame.
    "con_timestamp 1", "engine_no_focus_sleep 0", "mat_vsync " + vsync, "mtl_hitch_ms 50", "mtl_pipeline_log_ms 20", "mtl_stats 1",
    f'alias stut_tick "wait {TICK}; exec stutctl; stut_tick"', "alias stut_gate_1 stut_body_1",
    'alias stut_hb "wait 300; echo STUT_HEARTBEAT; stut_hb"', 'alias stut_doload "load ' + SAVE + '"',
    'alias stut_kick "alias stut_kick; wait 300; stut_tick; stut_hb"',
] + (["mat_setvideomode %s 1 0" % videomode] if videomode else []) + (["stut_tick"] if MENU_ONLY else [])) + "\n")
# The control channel: the console tick loop execs cfg/stutctl.cfg every few frames (stutwalk.cfg starts it,
# the map-load hook restarts it). STUT_QML=1 adds a test-only main.qml timer reading cfg/stutctl.txt (for the
# menu's own Load Game path; Qt stops while the UI is hidden, so it cannot carry the walk).
if os.environ.get("STUT_QML") == "1":
    sys.path.insert(0, str(HERE.parent / "parity"))
    import vpk  # noqa: E402
    qml_dir = stage / GAMEDIR / "custom" / "stuttest" / "ui" / "themes" / "default"
    qml_dir.mkdir(parents=True, exist_ok=True)
    main = vpk.Archive(stage / GAMEDIR / "bms_misc_dir.vpk").read("ui/themes/default/main.qml").decode("utf-8-sig")
    anchor = "    readonly property Route mainMenuIndexRoute: Routes.index\n"
    assert main.count(anchor) == 1
    timer = ("    property int stutSeq: 0\n"
             "    Timer { interval: 50; running: true; repeat: true; onTriggered: {"
             " var x = new XMLHttpRequest(); x.open(\"GET\", \"file://" + str(ctl) + "\", false); x.send(null);"
             " var t = x.responseText; var nl = t.indexOf(\"\\n\"); if (nl < 0) return;"
             " var n = parseInt(t.substring(0, nl)); if (!(n > stutSeq)) return; stutSeq = n;"
             " BlackMesaEngine.executeClientCommandUnrestricted(t.substring(nl + 1)); } }\n")
    (qml_dir / "main.qml").write_text(main.replace(anchor, anchor + timer), encoding="utf-8")
# BMS execs skill_manifest.cfg on every map load (three times; the menu's background map too): it marks map loads.
hook = cfg / "skill_manifest.cfg"
if hook.is_symlink():
    text = hook.read_text(errors="replace")
    hook.unlink()
    hook.write_text(text)
base = "\n".join(l for l in hook.read_text(errors="replace").splitlines() if "stut" not in l)
# Nothing of the driver's may run during a save's restore (commands then make the server send a user message
# before its client exists: Host_Error), so the hook starts the loop 300 frames later, once.
hook.write_text(base.rstrip() + "\necho STUT_MAPLOADED\nstut_kick\n")
log = stage / GAMEDIR / "console.log"
log.unlink(missing_ok=True)
# STUT_LOGPIPE=1 (lane bms-r12-coldhitch): the game's console.log (-condebug) and stdout go into pipes that threads here
# copy to the files. The engine flushes both after every host frame on macOS; written straight to files on a busy USB
# disk, a flush can block for hundreds of milliseconds and the test itself makes the hitches it measures. A player's
# game writes neither file (no -condebug; stdout is a terminal or nothing).
LOGPIPE = os.environ.get("STUT_LOGPIPE") == "1"
drains = []
if LOGPIPE:
    import threading
    drained = stage / GAMEDIR / "console.drained.log"
    drained.unlink(missing_ok=True)
    os.mkfifo(log)

    def drain(src, dst):
        # Copy as data comes; the writes to dst are this thread's, never the game's.
        with open(dst, "ab", buffering=0) as w:
            while True:
                chunk = os.read(src, 1 << 16)
                if not chunk:
                    break
                w.write(chunk)
        os.close(src)

    def drain_fifo():
        fd = os.open(log, os.O_RDONLY)	# blocks until the game opens it
        drain(fd, drained)
    drains.append(threading.Thread(target=drain_fifo, daemon=True))
    drains[-1].start()
stdout_path = out / "stdout.log"
watch = subprocess.Popen([FRONTWATCH, "1800"], stdout=open(out / "frontmost.txt", "w"), stderr=subprocess.STDOUT)
cmd = [LAUNCH, str(stage), "-gl_trace_frames"] + extra + ["+exec", "stutwalk"] + (
    [] if MENU_ONLY else ["+sv_cheats", "1", "+map", MAP] if MAP else ["+load", SAVE])
load0 = os.getloadavg()
t0 = time.time()
env = dict(os.environ)
if GAMEDIR != "bms":
    env["BMS_GAME"] = str(stage / GAMEDIR)
if LOGPIPE:
    rd, wr = os.pipe()
    p = subprocess.Popen(cmd, stdout=wr, stderr=open(out / "stderr.log", "w"), start_new_session=True, env=env)
    os.close(wr)
    drains.append(threading.Thread(target=drain, args=(rd, stdout_path), daemon=True))
    drains[-1].start()
else:
    p = subprocess.Popen(cmd, stdout=open(stdout_path, "w"), stderr=open(out / "stderr.log", "w"), start_new_session=True, env=env)
seq = 0

# STUT_SAMPLE=1: a 1 s `sample` of the game every STUT_SAMPLE_EVERY seconds (default 5) into samples/, named by
# seconds since launch, to see what each thread does in a long gap.
if os.environ.get("STUT_SAMPLE") == "1":
    import threading

    def sampler():
        (out / "samples").mkdir(exist_ok=True)
        every = float(os.environ.get("STUT_SAMPLE_EVERY", "5"))
        while p.poll() is None:
            t = time.time() - t0
            subprocess.run(["sample", str(p.pid), "1", "-mayDie", "-file", str(out / "samples" / f"t{t:06.1f}.txt")],
                           capture_output=True)
            time.sleep(max(0.0, every - (time.time() - t0 - t)))
    threading.Thread(target=sampler, daemon=True).start()


def text():
    # console.log (-condebug) is written line by line; the game's stdout to a file is block-buffered.
    try:
        return (drained if LOGPIPE else log).read_text(errors="replace")
    except OSError:
        return ""


def wait_for(marker, timeout, count=1):
    end = time.time() + timeout
    while time.time() < end and p.poll() is None:
        if text().count(marker) >= count:
            return True
        time.sleep(0.1)
    return False


def write_atomic(path, text):
    # The game may exec the file at any moment: never let it read a half-written one.
    tmp = path.with_name(path.name + ".tmp")
    tmp.write_text(text)
    os.replace(tmp, path)


def send(*commands, timeout=BLOCK_TIMEOUT):
    """Run commands once in the game; returns when its marker shows.

    Two readers of the same command: the QML timer (STUT_QML=1; runs while the UI shows) reads cfg/stutctl.txt;
    the console tick loop (in game, where Qt is stopped) execs cfg/stutctl.cfg every few frames. Each runs block
    N only once: QML by its sequence number, the console through gate N, which only block N-1's run defines and
    block N's run clears. A block that did not run in time is sent again once with its gate defined by itself
    (the chain would otherwise stop for good)."""
    global seq
    seq += 1
    mark = f"STUT_CTL_{seq}"
    body = "; ".join(commands)
    defn = f'alias stut_body_{seq} "alias stut_gate_{seq}; alias stut_gate_{seq + 1} stut_body_{seq + 1}; {body}; echo {mark}"'
    write_atomic(ctlcfg, defn + f"\nstut_gate_{seq}\n")
    write_atomic(ctl, f"{seq}\nexec stutctl\n")
    ok = wait_for(mark, timeout)
    if not ok and p.poll() is None:
        note(f"block {seq} did not run: sent again")
        write_atomic(ctlcfg, defn + f"\nalias stut_gate_{seq} stut_body_{seq}\nstut_gate_{seq}\n")
        ok = wait_for(mark, 30)
    write_atomic(ctlcfg, "\n")
    return ok


def marker(name):
    send(f"echo {name}")


def toggled_on(mode, command):
    """god and notarget toggle: run until the game reports the mode on (they print "<mode> ON/OFF" a few frames later)."""
    pattern = mode + r" (ON|OFF)"
    for _ in range(4):
        states = re.findall(pattern, text())
        if states and states[-1] == "ON":
            return True
        send(command)
        end = time.time() + 30
        while time.time() < end and p.poll() is None and len(re.findall(pattern, text())) <= len(states):
            time.sleep(0.5)
    return re.findall(pattern, text())[-1:] == ["ON"]


def cheats():
    """sv_cheats, god and notarget, checked. Without sv_cheats, setpos_exact and god do nothing: lane bms-metal-fix3's
    first command block was lost while a slow start held frames back, so its player was mortal and never moved, died
    and reloaded the save along the route, and its level change fired from the wrong place and was refused."""
    for _ in range(4):
        if send("sv_cheats 1", "gameui_hide"):
            break
    else:
        return False
    return toggled_on("godmode", "god") and toggled_on("notarget", "notarget")


def stands_at(x, y):
    """True once the player is within 64 units of (x, y): getpos prints "setpos x y z;..."."""
    before = len(re.findall(r"setpos [-\d.]+ [-\d.]+ [-\d.]+;", text()))
    send("getpos")
    end = time.time() + 20
    while time.time() < end and p.poll() is None:
        seen = re.findall(r"setpos ([-\d.]+) ([-\d.]+) [-\d.]+;", text())
        if len(seen) > before:
            return abs(float(seen[-1][0]) - x) < 64 and abs(float(seen[-1][1]) - y) < 64
        time.sleep(0.2)
    return False


timeline = []


def note(what):
    timeline.append(f"{time.time() - t0:7.1f}s {what}")


def walk(seconds):
    end = time.time() + seconds
    send("+forward")
    i = 0
    while time.time() < end and p.poll() is None:
        time.sleep(min(3.0, max(0.0, end - time.time())))
        i += 1
        send("+right" if i % 2 else "+left", "+jump")
        time.sleep(0.4)
        send("-right", "-left", "-jump")
    send("-forward", "-right", "-left")


class Traced:
    """The game once lldb is attached: the debugger becomes its parent, so this process cannot wait for it."""
    def __init__(self, game, log):
        self.pid, self.log, self.returncode = game.pid, Path(log), None
        self.lldb = subprocess.Popen(
            ["lldb", "--batch", "-p", str(game.pid),
             "-o", "process handle SIGPIPE SIGUSR1 SIGUSR2 SIGALRM SIGCHLD -n false -p true -s false", "-o", "continue",
             "-k", "bt", "-k", "register read", "-k", "thread backtrace all", "-k", "image list -o -f", "-k", "kill",
             "-k", "quit 1"], stdout=open(self.log, "w"), stderr=subprocess.STDOUT)

    def poll(self):
        if self.lldb.poll() is None:
            return None
        found = re.findall(r"exited with status = (-?\d+)", self.log.read_text(errors="replace"))
        self.returncode = int(found[-1]) if found else -11
        return self.returncode

    def wait(self):
        self.lldb.wait()
        return self.poll()

    def kill(self):
        try:
            os.kill(self.pid, 9)
        except ProcessLookupError:
            pass


try:
    if MENU_ONLY:
        # Scenario 2: the menu alone (its background level), cold or warm, then quit.
        ok = send("echo STUT_MENU", timeout=300)
        note(f"menu up: {ok}")
        time.sleep(menu_secs)
        marker("STUT_END")
        send("quit", timeout=30)
        # Let it quit (tometal's Shutdown writes the recipe list and the archive): the finally block kills what is left.
        end = time.time() + 120
        while p.poll() is None and time.time() < end:
            time.sleep(1)
        raise SystemExit
    # A load from the menu (the menu's own `ui_leaveserver "load <save>"`, or `disconnect` and `load`) hits a
    # server Host_Error on these saves in test runs (a reliable user message to client 1 while the restore has no
    # client yet), so the save is loaded from the command line, as the first thing the game does.
    loads = 0
    ok = wait_for("STUT_MAPLOADED", LOADWAIT, count=1)
    note(f"{MAP or SAVE} loaded: {ok}")
    if not ok:
        note(f"the save or map did not load within {LOADWAIT:.0f} s: stopped")
        raise SystemExit
    time.sleep(3)
    if os.environ.get("STUT_LLDB"):
        p = Traced(p, os.environ["STUT_LLDB"])
        note("lldb attaching")
        time.sleep(15)
    if not LOAD_ONLY and not cheats():
        note("sv_cheats, god or notarget did not take: stopped (the route would not run as meant)")
        raise SystemExit
    if MAP:
        marker("STUT_WALK1")
        note(f"{MAP}: walking {MAPWALK:.0f} s")
        walk(MAPWALK)
        marker("STUT_END")
        time.sleep(ENDWAIT)
        send("mtl_mem", "quit", timeout=30)
        end = time.time() + 120
        while p.poll() is None and time.time() < end:
            time.sleep(1)
        raise SystemExit
    if LOAD_ONLY:
        marker("STUT_WALK1")
        note(f"load only: staying {LOAD_ONLY:.0f} s")
        time.sleep(LOAD_ONLY)
        marker("STUT_END")
        time.sleep(ENDWAIT)
        send("mtl_mem", "quit", timeout=30)
        end = time.time() + 120
        while p.poll() is None and time.time() < end:
            time.sleep(1)
        raise SystemExit
    marker("STUT_WALK1")
    note("walk 1")
    walk(SEGMENT)
    for x, y, z in ROUTE:
        send(f"setpos_exact {x} {y} {z}")
        walk(SEGMENT)
    if NO_TRANSITION:
        marker("STUT_END")
        note("quit")
        time.sleep(ENDWAIT)
        send("mtl_mem", "quit", timeout=30)
        end = time.time() + 120
        while p.poll() is None and time.time() < end:
            time.sleep(1)
        raise SystemExit
    note("transition")
    # The trigger fires only from the landmark's PVS, and one refused ChangeLevel latches it until the map is loaded
    # again (retail code, CChangeLevel::ChangeLevelNow): be there before firing it once.
    for attempt in range(4):
        send("setpos_exact 768 800 80")
        time.sleep(1)
        if stands_at(768, 800):
            break
        note(f"not at the landmark yet: placing the player again ({attempt + 1})")
    else:
        note("the player never reached the landmark: stopped")
        raise SystemExit
    marker("STUT_TRANSITION")
    loads = text().count("STUT_MAPLOADED")
    send("ent_fire c2a1a_c2a1b_changelevel ChangeLevel")
    if wait_for("PVS, aborting", 5):
        note("level change refused (landmark PVS)")
        raise SystemExit
    ok = wait_for("STUT_MAPLOADED", LOADWAIT, count=loads + 1)
    note(f"bm_c2a1b loaded: {ok}")
    time.sleep(2)
    send("god", "notarget")
    marker("STUT_WALK2")
    walk(WALK2)
    marker("STUT_END")
    note("quit")
    time.sleep(ENDWAIT)
    send("mtl_mem", "quit", timeout=30)
    end = time.time() + 120
    while p.poll() is None and time.time() < end:
        time.sleep(1)
finally:
    if p.poll() is None:
        note("no quit within 120 s: killed")
        p.kill()
    rc = p.wait()
    watch.terminate()
    hook.write_text(base.rstrip() + "\n")
    ctl.unlink(missing_ok=True)
    ctlcfg.unlink(missing_ok=True)
    (cfg / "stutwalk.cfg").unlink(missing_ok=True)
    shutil.rmtree(stage / GAMEDIR / "custom" / "stuttest", ignore_errors=True)
    if log.exists():
        if LOGPIPE:
            for t in drains:
                t.join(timeout=30)
            log.unlink(missing_ok=True)
            if drained.exists():
                drained.replace(out / "console.log")
        else:
            log.replace(out / "console.log")
    shards = len(list(arch.glob("*.metalarchive"))) if arch.exists() else 0
    notes.append(f"tometal archive shards after: {shards}")
    notes.append(f"load at start {load0[0]:.1f} {load0[1]:.1f} {load0[2]:.1f}; at end {os.getloadavg()[0]:.1f}; "
                 f"other bms_osx: {subprocess.run(['pgrep', '-x', 'bms_osx'], capture_output=True, text=True).stdout.split().__len__()}")
    (out / "run.txt").write_text(" ".join(cmd) + f"\nSTUT_VSYNC={vsync} cold={cold} exit {rc} after {time.time() - t0:.0f}s\n"
                                 + "\n".join(notes) + "\n" + "\n".join(timeline) + "\n")
    st = subprocess.run([sys.executable, "-I", str(HERE / "stutterstats.py"), str(stdout_path)], capture_output=True, text=True)
    (out / "stats.txt").write_text(st.stdout + st.stderr)
    print((out / "run.txt").read_text() + st.stdout + st.stderr, end="")
