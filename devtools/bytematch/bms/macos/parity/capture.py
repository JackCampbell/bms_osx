#!/usr/bin/env python3
"""Capture the GL-vs-Metal parity scenes from a native Mac Black Mesa stage.

usage: capture.sh <stage> <outdir> [--scenes a,b] [options] -- <extra launch args>

Each scene is one background launch through playtest/nofocus/launch.sh, one game at a time, in a private
APFS clone of <stage> under <outdir>. The scene is driven by a generated cfg, the image is the engine's
lossless `screenshot` TGA (saved as PNG). A proxy that stands in for libSDL2 in the clone records frame
times and holds the shader clock still. The source stage is only read.
"""
import argparse
import hashlib
import json
import os
import platform
import re
import shutil
import signal
import subprocess
import sys
import time
from pathlib import Path

from PIL import Image, ImageChops

import vpk

HERE = Path(__file__).resolve().parent
PLAYTEST = Path("/Volumes/Expansion/mac-ports/blackmesa-work/playtest/nofocus")
LAUNCH = PLAYTEST / "launch.sh"
FRONTWATCH = PLAYTEST / "frontwatch"

# The identifier embedded in the retail launcher. macOS keys the per-application Metal pipeline cache on it
# ($(getconf DARWIN_USER_CACHE_DIR)<identifier>), so a test game that keeps it writes into the user's own cache.
RETAIL_IDENTIFIER = "com.crowbarcollective.blackmesa"
PRIVATE_IDENTIFIER = re.compile(r"com\.crowbarcollective\.par[0-9a-f]{6}")
CONVERGE_WAIT = 800         # ticks between freezing and the screenshot, for auto exposure to settle
ALIAS_LIMIT = 380           # one cfg line must stay below the engine's 512 byte command limit
WINDOW_SKIP = 10            # presents ignored after the screenshot (it stalls its own frame)
WINDOW_FRAMES = 300         # fixed frame-time window
WINDOW_WAIT = 700           # ticks left running after the screenshot (about two ticks per frame)


def log(msg):
    print(msg, flush=True)


# ---------------------------------------------------------------- stage setup

def clone_stage(src: Path, dst: Path):
    if dst.exists():
        shutil.rmtree(dst)
    dst.parent.mkdir(parents=True, exist_ok=True)
    # cp -c clones on the same APFS volume; across volumes fall back to a normal copy (the VPKs are symlinks).
    if subprocess.run(["cp", "-c", "-R", str(src), str(dst)], stderr=subprocess.DEVNULL).returncode:
        shutil.rmtree(dst, ignore_errors=True)
        subprocess.run(["cp", "-R", str(src), str(dst)], check=True)


def replace_file(path: Path, text: str):
    """Write a private file even where the stage has a symlink into the read-only depot."""
    if path.is_symlink() or path.exists():
        path.unlink()
    path.write_text(text)


def install_proxy(stage: Path, build: Path):
    """Put the SDL2 stand-in (parity_proxy.m) into the work stage. False if the stage has no SDL2 to wrap."""
    binary = stage / "bin"
    sdl = binary / "libSDL2-2.0.0.dylib"
    if not sdl.exists():
        return False
    real = binary / "libSDL2-parityreal.dylib"
    shutil.copy2(sdl.resolve(), real)
    os.chmod(real, 0o755)
    run = lambda *a: subprocess.run(a, check=True, capture_output=True, text=True)
    run("install_name_tool", "-id", "@rpath/libSDL2-parityreal.dylib", str(real))
    run("codesign", "-f", "-s", "-", str(real))
    versions = run("otool", "-L", str(real)).stdout.splitlines()[1]
    compat = versions.split("compatibility version ")[1].split(",")[0]
    current = versions.split("current version ")[1].rstrip(")")
    build.mkdir(parents=True, exist_ok=True)
    proxy = build / "libSDL2-2.0.0.dylib"
    run("xcrun", "clang", "-arch", "arm64", "-dynamiclib", "-fobjc-arc", "-O2", "-Wall",
        "-install_name", "@rpath/libSDL2-2.0.0.dylib",
        "-compatibility_version", compat, "-current_version", current,
        "-Wl,-reexport_library," + str(real),
        "-framework", "Foundation", "-framework", "QuartzCore",
        "-o", str(proxy), str(HERE / "parity_proxy.m"))
    sdl.unlink()
    shutil.copy2(proxy, sdl)
    run("codesign", "-f", "-s", "-", str(sdl))
    return True


# ---------------------------------------------------------------- private bundle identifier

def private_identifier(stage: Path):
    """One identifier per work stage, the same length as the retail one so it can be patched in place."""
    identifier = "com.crowbarcollective.par" + hashlib.sha256(str(stage).encode()).hexdigest()[:6]
    assert len(identifier) == len(RETAIL_IDENTIFIER) and PRIVATE_IDENTIFIER.fullmatch(identifier)
    return identifier


def embedded_identifier(binary: Path):
    out = subprocess.run(["codesign", "-dv", str(binary)], capture_output=True, text=True).stderr
    return next((l.split("=", 1)[1] for l in out.splitlines() if l.startswith("Identifier=")), "")


def isolate_identifier(stage: Path, scratch: Path):
    """Give the work stage's launcher its private identifier and re-sign it with its own entitlements."""
    launcher = stage / "bms_osx"
    identifier = private_identifier(stage)
    entitlements = subprocess.run(["codesign", "-d", "--entitlements", "-", "--xml", str(launcher)],
                                  capture_output=True, check=True).stdout
    data = launcher.read_bytes()
    # A stage that some other tool already renamed still has an identifier of this length to replace.
    current = RETAIL_IDENTIFIER if RETAIL_IDENTIFIER.encode() in data else embedded_identifier(launcher)
    if len(current) != len(identifier) or current.encode() not in data:
        raise RuntimeError(f"{launcher}: cannot find a {len(identifier)} byte bundle identifier to replace "
                           f"(signed as {current!r}); refusing to run under an identifier that is not private")
    scratch.mkdir(parents=True, exist_ok=True)
    plist = scratch / "entitlements.plist"
    plist.write_bytes(entitlements)
    launcher.unlink()       # a new file: macOS kills a signed binary that was overwritten in place
    launcher.write_bytes(data.replace(current.encode(), identifier.encode()))
    launcher.chmod(0o755)
    command = ["codesign", "--force", "--sign", "-", "--options", "runtime", "--identifier", identifier]
    if entitlements.strip():
        command += ["--entitlements", str(plist)]
    subprocess.run(command + [str(launcher)], check=True, capture_output=True)
    if embedded_identifier(launcher) != identifier or RETAIL_IDENTIFIER.encode() in launcher.read_bytes():
        raise RuntimeError(f"{launcher}: the private bundle identifier did not take")
    return identifier


def metal_cache_dir(identifier: str):
    root = subprocess.run(["getconf", "DARWIN_USER_CACHE_DIR"], capture_output=True, text=True, check=True)
    return Path(root.stdout.strip()) / identifier


def remove_private_cache(identifier: str):
    """Delete the Metal cache of one of this tool's own identifiers. Never anything else."""
    if not PRIVATE_IDENTIFIER.fullmatch(identifier):
        raise RuntimeError(f"not a private identifier, nothing removed: {identifier!r}")
    shutil.rmtree(metal_cache_dir(identifier), ignore_errors=True)


# ---------------------------------------------------------------- scene cfg

def common_commands():
    # god and notarget are toggles, so they appear exactly once per map load. host_framerate makes every frame
    # advance the game by the same step, so a scene reaches the same game time however fast it renders.
    return ["sv_cheats 1", "sv_pausable 1", "god", "notarget", "developer 0", "con_drawnotify 0", "fps_max 0",
            "mat_vsync 0", "cl_showfps 0", "host_framerate 0.015", "mat_geiger_noise_enable 0",
            # The client clock otherwise chases the server's by an amount that depends on load.
            "cl_clock_correction 0",
            # Auto exposure keeps adapting in a paused game: let it reach its target sooner.
            "mat_hdr_manual_tonemap_rate 4"]


# How a scene is stopped before its screenshot: the single player pause, or a game clock slowed to a crawl
# (for places that refuse to pause).
FREEZE = {"pause": ["setpause nomsg"], "clock": ["host_framerate 0.000001"], "none": []}


def alias_chain(scene, shot_name):
    """Turn the scene into a chain of short aliases; the engine runs `wait` between them."""
    steps = [{"do": common_commands() + scene.get("hook", []), "wait": scene.get("load_wait", 300)}]
    steps += scene.get("steps", [])
    freeze = FREEZE[scene.get("freeze", "pause")]
    if freeze:
        steps.append({"do": freeze, "wait": scene.get("converge", CONVERGE_WAIT)})
    steps.append({"do": ["echo PARITY_STATE", "getpos", f"screenshot {shot_name}"], "wait": WINDOW_WAIT})
    # A second shot after the frame-time window shows whether the frozen scene still moved within the run.
    steps.append({"do": [f"screenshot {shot_name}_late"], "wait": 20})
    steps.append({"do": ["echo PARITY_DONE", "quit"], "wait": 0})

    # Split long steps so that no alias line exceeds the command length limit.
    chunks = []
    for step in steps:
        current = []
        for command in step["do"]:
            if '"' in command:
                raise ValueError(f"scene {scene['name']}: commands cannot contain double quotes: {command}")
            if current and len("; ".join(current + [command])) > ALIAS_LIMIT:
                chunks.append((current, 0))
                current = []
            current.append(command)
        chunks.append((current, step.get("wait", 0)))

    lines = ['alias parity_idle ""',
             'alias parity_hook "alias parity_hook parity_idle; parity_s0"']
    for index, (commands, wait) in enumerate(chunks):
        parts = list(commands)
        if wait:
            parts.append(f"wait {wait}")
        if index + 1 < len(chunks):
            parts.append(f"parity_s{index + 1}")
        lines.append(f'alias parity_s{index} "' + "; ".join(parts) + '"')
    return "\n".join(lines) + "\n"


def keyvalues(root, pairs):
    body = "".join(f'\t"{k}"\t\t"{v}"\n' for k, v in pairs.items())
    return f'"{root}"\n{{\n{body}}}\n'


def configure_stage(stage: Path, defaults, scene, shot_name):
    bms = stage / "bms"
    cfg = bms / "cfg"
    size = scene.get("size", [1280, 720])
    video = dict(defaults["video"])
    video.update({"ScreenWidth": size[0], "ScreenHeight": size[1]})
    video.update(scene.get("video", {}))
    replace_file(cfg / "videoconfig_mac.cfg", keyvalues("videoconfig", video))
    convars = dict(defaults["convars"])
    convars.update(scene.get("convars", {}))
    replace_file(cfg / "config.cfg", "unbindall\n" + "".join(f'{k} "{v}"\n' for k, v in convars.items()))
    replace_file(cfg / "parity_boot.cfg", alias_chain(scene, shot_name))
    # Black Mesa executes skill_manifest.cfg on every map load; that is where the chain starts.
    manifest = stage.parent / "skill_manifest.orig"
    if not manifest.exists():
        manifest.write_text((cfg / "skill_manifest.cfg").read_text(errors="replace"))
    replace_file(cfg / "skill_manifest.cfg", manifest.read_text().rstrip() + "\nparity_hook\n")

    for name, text in scene.get("cfg", {}).items():      # extra cfgs for commands that need quoted arguments
        replace_file(cfg / name, text)
    for stale in [bms / "console.log", bms / "glshaders.cfg"]:
        stale.unlink(missing_ok=True)
    shutil.rmtree(bms / "screenshots", ignore_errors=True)
    shutil.rmtree(bms / "custom" / "zz_parity", ignore_errors=True)
    if scene.get("qml_patches"):
        apply_qml_patches(stage, scene["qml_patches"])


def apply_qml_patches(stage: Path, patches):
    """Loose-file overrides of retail QML, taken from this stage's own VPKs (bms/custom is searched first)."""
    archive = vpk.Archive(stage / "bms" / "bms_misc_dir.vpk")
    texts = {}
    for patch in patches:
        name = patch["file"]
        if name not in texts:
            texts[name] = archive.read(name).decode("utf-8-sig")
        if texts[name].count(patch["find"]) != 1:
            raise RuntimeError(f"QML patch for {name} no longer matches the retail file: {patch['find']!r}")
        texts[name] = texts[name].replace(patch["find"], patch["replace"])
    for name, text in texts.items():
        target = stage / "bms" / "custom" / "zz_parity" / name
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_text(text, encoding="utf-8")


# ---------------------------------------------------------------- host facts

def displays():
    script = ("import AppKit; let main = NSScreen.screens[0].frame; for s in NSScreen.screens { "
              "print(s.frame.origin.x, main.height - s.frame.origin.y - s.frame.height, s.frame.width, "
              "s.frame.height, s.backingScaleFactor, s.localizedName) }")
    out = subprocess.run(["swift", "-e", script], capture_output=True, text=True, timeout=120).stdout
    result = []
    for line in out.splitlines():
        x, y, w, h, scale, name = line.split(" ", 5)
        result.append({"x": float(x), "y": float(y), "w": float(w), "h": float(h),
                       "scale": float(scale), "name": name})
    return result


def retina_args(screens, size):
    """Launch arguments that put the (invisible) window on a 2x display. None if there is no such display."""
    if screens and screens[0]["scale"] >= 2:
        return []           # the main display is Retina: launch.sh's placement already lands on it
    for s in screens:
        if s["scale"] >= 2 and s["x"] < 0:
            # launch.sh passes -x/-y first, so only the negated forms can still override the position.
            return ["-negx", str(int(-s["x"] - 100)), "-negy", "1"]
    return None


def other_games(own_pid=None):
    out = subprocess.run(["pgrep", "-x", "bms_osx"], capture_output=True, text=True).stdout.split()
    return len([p for p in out if int(p) != own_pid])


# ---------------------------------------------------------------- frame times

def percentile(values, q):
    values = sorted(values)
    position = (len(values) - 1) * q
    low = int(position)
    high = min(low + 1, len(values) - 1)
    return values[low] + (values[high] - values[low]) * (position - low)


def frame_stats(frames_file: Path, shot_mtime_ns: int):
    if not frames_file.exists():
        return None
    frames = {"G": [], "M": [], "S": []}
    for line in frames_file.read_text().splitlines():
        parts = line.split()
        if len(parts) == 3 and parts[0] in frames:
            frames[parts[0]].append((int(parts[1]), int(parts[2])))
    for kind in ("G", "M"):         # a GL run presents through SDL; Metal only through its layer
        window = [up for real, up in frames[kind] if real > shot_mtime_ns][WINDOW_SKIP:]
        window = window[:WINDOW_FRAMES + 1]
        if len(window) < 2:
            continue
        times = [(b - a) / 1e6 for a, b in zip(window, window[1:])]
        # Frames shown in the same window: Metal's presented handlers (S lines); every GL swap is handed to
        # the window server. shown_ratio below 1 means rendered frames never reached the display.
        if kind == "G":
            shown = len(times)
        else:
            shown = sum(window[0] < up <= window[-1] for _, up in frames["S"]) if frames["S"] else None
        span_s = (window[-1] - window[0]) / 1e9
        result = {"present": "SDL_GL_SwapWindow" if kind == "G" else "CAMetalLayer nextDrawable",
                  "frames": len(times), "complete": len(times) == WINDOW_FRAMES,
                  "median_ms": round(percentile(times, 0.5), 3), "p99_ms": round(percentile(times, 0.99), 3),
                  "max_ms": round(max(times), 3), "mean_ms": round(sum(times) / len(times), 3),
                  "total_presents": len(frames[kind])}
        if shown is not None:
            result.update({"shown": shown, "shown_ratio": round(shown / len(times), 3),
                           "shown_fps": round(shown / span_s, 1) if span_s > 0 else None,
                           "shown_counted_by": "every swap" if kind == "G" else "presented handlers"})
        return result
    return None


# ---------------------------------------------------------------- one scene

def run_scene(stage: Path, out: Path, defaults, scene, args, screens):
    name = scene["name"]
    shot = f"parity_{name}"
    scene_out = out / name
    shutil.rmtree(scene_out, ignore_errors=True)
    scene_out.mkdir(parents=True)
    (out / f"{name}.png").unlink(missing_ok=True)
    result = {"scene": name, "status": "fail", "map": scene.get("map"), "covers": scene.get("covers", "")}

    launch_args = list(args.extra) + ["-random_invariant"]
    if scene.get("retina"):
        extra = retina_args(screens, scene.get("size", [1280, 720]))
        if extra is None:
            result.update(status="skipped", reason="no 2x (Retina) display attached")
            return result
        launch_args += extra
    launch_args += scene.get("args", []) + ["+exec", "parity_boot"]
    if scene.get("map"):
        launch_args += ["+map", scene["map"]]

    configure_stage(stage, defaults, scene, shot)
    shutil.copy2(stage / "bms" / "cfg" / "parity_boot.cfg", scene_out / "parity_boot.cfg")
    frames_file = scene_out / "frames.txt"
    env = dict(os.environ)
    env.setdefault("BMS_STEAMSTUB", "1")        # the offline stand-in: no Steam client, account or overlay
    env.pop("PARITY_FRAMES", None)
    env.pop("PARITY_SHADER_TIME", None)
    env.pop("PARITY_PARTICLE_SEED", None)
    env.pop("PARITY_NO_SHAKE", None)
    if args.proxy:
        env["PARITY_FRAMES"] = str(frames_file)
        if args.shader_time is not None:
            env["PARITY_SHADER_TIME"] = str(args.shader_time)
        if args.particle_seed is not None:
            env["PARITY_PARTICLE_SEED"] = str(args.particle_seed)
        if not args.live_randomness:
            env["PARITY_NO_SHAKE"] = "1"
    result["launch_args"] = launch_args
    result["load_avg_start"] = [round(v, 2) for v in os.getloadavg()]

    timeout = scene.get("timeout", args.timeout)
    started = time.time()
    peak_other = 0
    with open(scene_out / "stdout.log", "w") as stdout, open(scene_out / "frontmost.log", "w") as front:
        watcher = None
        if FRONTWATCH.exists():
            watcher = subprocess.Popen([str(FRONTWATCH), str(timeout + 30)], stdout=front)
        game = subprocess.Popen([str(LAUNCH), str(stage), *launch_args], env=env, stdout=stdout,
                                stderr=subprocess.STDOUT, start_new_session=True)
        status = None
        try:
            while status is None:
                try:
                    status = game.wait(timeout=2)
                except subprocess.TimeoutExpired:
                    peak_other = max(peak_other, other_games(game.pid))
                    if time.time() - started > timeout:
                        status = "timeout"
        finally:
            if game.poll() is None:             # only ever our own process group
                os.killpg(game.pid, signal.SIGKILL)
                game.wait()
            if watcher:
                watcher.kill()
                watcher.wait()
    result.update(exit=status, seconds=round(time.time() - started, 1), other_games_peak=peak_other,
                  load_avg_end=[round(v, 2) for v in os.getloadavg()])

    console = stage / "bms" / "console.log"
    text = console.read_text(errors="replace") if console.exists() else ""
    (scene_out / "console.log").write_text(text)
    lines = text.splitlines()
    result["state"] = next((lines[i + 1] for i, l in enumerate(lines[:-1]) if l.startswith("PARITY_STATE")), "")
    front_text = (scene_out / "frontmost.log").read_text(errors="replace")
    result["took_focus"] = "bms" in front_text.lower()

    shots = stage / "bms" / "screenshots"
    for extra_shot in sorted(shots.glob("*.tga")) if shots.exists() else []:
        if extra_shot.stem != shot:             # exploration scenes may take more shots of their own
            Image.open(extra_shot).convert("RGB").save(scene_out / f"{extra_shot.stem}.png")
    for jpeg_shot in sorted(shots.glob("*.jpg")) if shots.exists() else []:     # the engine's jpeg command
        shutil.copyfile(jpeg_shot, scene_out / jpeg_shot.name)
    tga = shots / f"{shot}.tga"
    problems = []
    if tga.exists():
        stats = frame_stats(frames_file, tga.stat().st_mtime_ns)
        image = Image.open(tga).convert("RGB")
        image.save(out / f"{name}.png")
        result["size"] = list(image.size)
        want = scene.get("size", [1280, 720])
        if scene.get("retina"):
            want = [want[0] * 2, want[1] * 2]
        late = shots / f"{shot}_late.tga"
        if late.exists():
            second = Image.open(late).convert("RGB")
            if second.size == image.size:
                worst = ImageChops.difference(image, second).split()
                worst = ImageChops.lighter(ImageChops.lighter(worst[0], worst[1]), worst[2])
                result["drift_pct_over_2"] = round(100 * sum(worst.histogram()[3:]) / (image.width * image.height), 4)
        if list(image.size) != want:
            problems.append(f"image is {image.size[0]}x{image.size[1]}, wanted {want[0]}x{want[1]}")
        if stats:
            result["frametimes"] = stats
            if not stats["complete"]:
                problems.append(f"frame-time window has only {stats['frames']} frames")
        elif args.proxy:
            problems.append("no frame times recorded")
    else:
        problems.append("no screenshot")
    stdout_text = (scene_out / "stdout.log").read_text(errors="replace")
    if args.proxy and args.shader_time is not None:
        match = re.search(r"\[parity\] shader clock fixed at .*: (\d+) vtable slots", stdout_text)
        result["shader_clock_slots"] = int(match.group(1)) if match else 0
        if not result["shader_clock_slots"]:
            problems.append("the shader clock could not be fixed")
    if args.proxy and args.particle_seed is not None:
        match = re.search(r"\[parity\] particle seed \d+: \d+ call site, (\d+) imports", stdout_text)
        result["particle_seed_imports"] = int(match.group(1)) if match else 0
        # client.dylib is only loaded once the game is up, which every scene reaches.
        if not result["particle_seed_imports"]:
            problems.append("the particle seed could not be fixed")
    if args.proxy and not args.live_randomness:
        match = re.search(r"\[parity\] screen shake off: (\d+) vtable slots", stdout_text)
        result["screen_shake_slots"] = int(match.group(1)) if match else 0
        if not result["screen_shake_slots"]:
            problems.append("screen shake could not be turned off")
    if "PARITY_DONE" not in text:
        problems.append("the cfg chain did not finish")
    if status != 0:
        problems.append(f"exit status {status}")
    if result["took_focus"]:
        problems.append("the game became the frontmost app")
    for needle in scene.get("expect_log", []):     # device creation logs before console.log opens: stdout too
        if needle not in text and needle not in stdout_text:
            problems.append(f"console log and stdout lack {needle!r}")
    result["status"] = "fail" if problems else "ok"
    if problems:
        result["reason"] = "; ".join(problems)
    return result


def write_summary(out: Path, run):
    (out / "stats.json").write_text(json.dumps(run, indent=1) + "\n")
    lines = [f"Capture of `{run['stage']}` on {run['date']}; extra launch args: "
             f"`{' '.join(run['extra']) or '(none)'}`; bundle identifier `{run.get('bundle_identifier')}`.", "",
             "Drift is the share of pixels that moved by more than 2/255 between the screenshot and a second one "
             "taken after the frame-time window.", "",
             "Shown is the frames that reached the display in the frame-time window, divided by the frames rendered "
             "(Metal: drawables' presented handlers; GL: every swap).", "",
             "| scene | status | size | median ms | p99 ms | max ms | frames | shown | drift % | load (1 min) | other games | secs |",
             "|---|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|"]
    for r in run["scenes"].values():
        f = r.get("frametimes") or {}
        size = "x".join(map(str, r.get("size", []))) or "-"
        status = r["status"] + (f" ({r['reason']})" if r.get("reason") else "")
        load = r.get("load_avg_end", ["-"])[0]
        lines.append(f"| {r['scene']} | {status} | {size} | {f.get('median_ms', '-')} | {f.get('p99_ms', '-')} | "
                     f"{f.get('max_ms', '-')} | {f.get('frames', '-')} | {f.get('shown_ratio', '-')} | {r.get('drift_pct_over_2', '-')} | {load} | "
                     f"{r.get('other_games_peak', '-')} | {r.get('seconds', '-')} |")
    (out / "stats.md").write_text("\n".join(lines) + "\n")


def main():
    # Being terminated (a cancelled task) must still run the clean-up that ends our game.
    signal.signal(signal.SIGTERM, lambda *_: sys.exit(143))
    signal.signal(signal.SIGHUP, lambda *_: sys.exit(129))
    argv = sys.argv[1:]
    extra = []
    if "--" in argv:
        cut = argv.index("--")
        argv, extra = argv[:cut], argv[cut + 1:]
    ap = argparse.ArgumentParser(prog="capture.sh", description=__doc__.split("\n")[0])
    ap.add_argument("stage", type=Path, nargs="?", help="staged game directory (contains bms_osx)")
    ap.add_argument("outdir", type=Path, nargs="?")
    ap.add_argument("--scenes", help="comma separated scene names (default: every scene)")
    ap.add_argument("--scene-file", type=Path, default=HERE / "scenes.json")
    ap.add_argument("--timeout", type=int, default=900, help="seconds per scene")
    ap.add_argument("--shader-time", type=float, default=100.0,
                    help="value IShaderDynamicAPI::CurrentTime returns, in seconds (default %(default)s)")
    ap.add_argument("--particle-seed", type=int, default=24301,
                    help="random seed of every particle system (default %(default)s)")
    ap.add_argument("--live-randomness", action="store_true",
                    help="leave the shader clock running, particle seeds random and screen shake on")
    ap.add_argument("--no-proxy", action="store_true",
                    help="leave SDL2 untouched: no frame times, live shader clock and random particles")
    ap.add_argument("--keep-stage", action="store_true", help="do not delete <outdir>/work-stage afterwards")
    ap.add_argument("--keep-metal-cache", action="store_true",
                    help="keep the private identifier's Metal cache (a later capture into <outdir> starts warm)")
    ap.add_argument("--list", action="store_true", help="list the scenes and exit")
    args = ap.parse_args(argv)
    args.extra = extra
    if args.live_randomness:
        args.shader_time = args.particle_seed = None
    spec = json.loads(args.scene_file.read_text())
    scenes = spec["scenes"]
    if args.list:
        for s in scenes:
            print(f"{s['name']:24} {s.get('map') or '(menu)':14} {s.get('covers', '')}")
        return 0
    if not args.stage or not args.outdir:
        ap.error("stage and outdir are required")
    if args.scenes:
        wanted = args.scenes.split(",")
        unknown = set(wanted) - {s["name"] for s in scenes}
        if unknown:
            ap.error("unknown scenes: " + ", ".join(sorted(unknown)))
        scenes = [s for s in scenes if s["name"] in wanted]

    source = args.stage.resolve()
    if not (source / "bms_osx").exists():
        ap.error(f"{source} is not a staged game (no bms_osx)")
    out = args.outdir.resolve()
    if source == out or source in out.parents:
        ap.error("outdir must not be inside the stage")
    out.mkdir(parents=True, exist_ok=True)

    stage = out / "work-stage"
    log(f"cloning {source} -> {stage}")
    clone_stage(source, stage)
    identifier = isolate_identifier(stage, out / "build")
    log(f"bundle identifier {identifier}; Metal cache {metal_cache_dir(identifier)}")
    (out / "skill_manifest.orig").unlink(missing_ok=True)
    args.proxy = False if args.no_proxy else install_proxy(stage, out / "build")
    if not args.no_proxy and not args.proxy:
        log("warning: no libSDL2-2.0.0.dylib in the stage: no frame times, live shader clock, random particles")
    screens = displays()

    run = {"stage": str(source), "extra": extra, "date": time.strftime("%Y-%m-%d %H:%M:%S %z"),
           "host": {"machine": platform.machine(), "macos": platform.mac_ver()[0], "cpus": os.cpu_count()},
           "displays": screens, "bundle_identifier": identifier, "proxy": args.proxy, "shader_time": args.shader_time if args.proxy else None,
           "particle_seed": args.particle_seed if args.proxy else None,
           "scenes": {}}
    previous = out / "stats.json"
    if previous.exists():                       # a partial re-run keeps the other scenes' records
        old = json.loads(previous.read_text())
        if all(old.get(k) == run[k] for k in ("stage", "extra", "shader_time", "particle_seed")):
            run["scenes"] = old.get("scenes", {})

    failed = 0
    try:
        for scene in scenes:
            result = run_scene(stage, out, spec["defaults"], scene, args, screens)
            run["scenes"][scene["name"]] = result
            write_summary(out, run)
            f = result.get("frametimes") or {}
            log(f"{result['status']:7} {scene['name']:24} {result.get('seconds', 0):6}s "
                f"median {f.get('median_ms', '-')} p99 {f.get('p99_ms', '-')} shown {f.get('shown_ratio', '-')} {result.get('reason', '')}")
            failed += result["status"] == "fail"
    finally:
        run_cache = metal_cache_dir(identifier)
        run["metal_cache_bytes"] = sum(f.stat().st_size for f in run_cache.rglob("*") if f.is_file())
        write_summary(out, run)
        if not args.keep_metal_cache:
            remove_private_cache(identifier)
        if not args.keep_stage:
            shutil.rmtree(stage, ignore_errors=True)
            (out / "skill_manifest.orig").unlink(missing_ok=True)
    log(f"{len(scenes) - failed}/{len(scenes)} scenes without failures; results in {out}")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
