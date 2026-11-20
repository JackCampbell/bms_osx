#!/usr/bin/env python3
"""Headless Black Mesa dedicated-server smoke test (see README.md).

Boots the retail Linux srcds (i386) in the Steam Runtime scout container,
optionally with rebuilt modules swapped in, drives its console through a step
script, and reports PASS/FAIL with logs and crash backtraces.
"""
import argparse
import json
import os
import re
import shlex
import subprocess
import sys
import threading
import time

HERE = os.path.dirname(os.path.abspath(__file__))

DEFAULTS = {
    "retail": "/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286",
    "content": "/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362891/26713286",
    "image": "registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0",
    "cache": "/Volumes/Storage/sco/bms-survey/smoke-scratch/build",
    "sdk_repo": "/Volumes/Storage/sco/source-sdk-2013",
    "sdk_rev": "0d8dceea",
}

SRCDS_ARGS = ["-game", "bms", "-console", "-insecure", "-nobreakpad", "-norestart",
              "-condebug", "-nohltv", "+sv_lan", "1", "+maxplayers", "4",
              "+sv_hibernate_when_empty", "0"]

# Seen anywhere in the output: the run fails. The first listed match is the
# headline reason.
FATAL = [
    (r"failed to dlopen|Failed to open \S+\.so", "module failed to load"),
    (r"^SMOKE_INNER: core ", "crash (core dump)"),
    (r"Host_Error", "Host_Error"),
    (r"uncaught target signal", "fatal signal"),
    (r"Unable to load plugin|Failed to load plugin", "smoke plugin did not load"),
    (r"FATAL ERROR|Sys_Error", "fatal error"),
]
LINUX_SIGNALS = {4: "SIGILL", 5: "SIGTRAP", 6: "SIGABRT", 7: "SIGBUS", 8: "SIGFPE",
                 9: "SIGKILL", 11: "SIGSEGV", 13: "SIGPIPE", 15: "SIGTERM"}

# Counted and reported; compare against a baseline run.
NOISE = {
    "null_file_handle": r"NULL file handle",
    "missing_model": r"Failed to load models/|Model .* not found",
    "unknown_command": r"^Unknown command",
}


def env_or(name, key):
    return os.environ.get(name, DEFAULTS[key])


class Server:
    def __init__(self, cmd, log_path, name):
        self.name = name
        self.t0 = time.monotonic()
        self.lines = []
        self.lock = threading.Lock()
        self.log = open(log_path, "w", errors="replace")
        self.proc = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                     stderr=subprocess.STDOUT, start_new_session=True)
        self.reader = threading.Thread(target=self._read, daemon=True)
        self.reader.start()

    def now(self):
        return time.monotonic() - self.t0

    def _read(self):
        for raw in iter(self.proc.stdout.readline, b""):
            s = raw.decode("utf-8", "replace").rstrip("\r\n").replace("\r", "")
            with self.lock:
                self.lines.append(s)
                self.log.write("[%8.2f] %s\n" % (self.now(), s))
                self.log.flush()

    def note(self, text):
        with self.lock:
            self.log.write("[%8.2f] # %s\n" % (self.now(), text))
            self.log.flush()

    def send(self, command):
        self.note("send: " + command)
        try:
            self.proc.stdin.write((command + "\n").encode())
            self.proc.stdin.flush()
        except (BrokenPipeError, OSError):
            pass

    def count(self):
        with self.lock:
            return len(self.lines)

    def wait_for(self, rx, since, timeout):
        rx = re.compile(rx)
        deadline = time.monotonic() + timeout
        while True:
            with self.lock:
                for i in range(since, len(self.lines)):
                    if rx.search(self.lines[i]):
                        return i + 1
            if self.proc.poll() is not None and not self.reader.is_alive():
                return None
            if time.monotonic() > deadline:
                return None
            time.sleep(0.1)

    def kill(self):
        subprocess.run(["docker", "kill", self.name], capture_output=True)
        try:
            self.proc.wait(30)
        except subprocess.TimeoutExpired:
            self.proc.kill()


def parse_steps(path):
    steps = []
    for n, line in enumerate(open(path), 1):
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        op, _, rest = line.partition(" ")
        steps.append((n, op, rest.strip()))
    return steps


def ensure_build(args):
    """Build the smoke plugin and qemu shim with the scout toolchain if stale."""
    cache = args.cache
    outs = [os.path.join(cache, f) for f in ("smokeplugin.so", "qemushim.so")]
    srcs = [os.path.join(HERE, "plugin", f) for f in ("smokeplugin.cpp", "qemushim.c", "build.sh")]
    if all(os.path.exists(o) for o in outs) and \
            min(os.path.getmtime(o) for o in outs) > max(os.path.getmtime(s) for s in srcs):
        return
    os.makedirs(cache, exist_ok=True)
    sdk = os.path.join(cache, "sdk")
    if not os.path.isdir(os.path.join(sdk, "mp/src/public")):
        os.makedirs(sdk, exist_ok=True)
        print("smoke: exporting Source SDK 2013 %s headers and tier1.a" % args.sdk_rev)
        archive = subprocess.Popen(
            ["git", "-C", args.sdk_repo, "archive", args.sdk_rev, "mp/src/public", "mp/src/common",
             "mp/src/lib/public/linux32/tier1.a"], stdout=subprocess.PIPE)
        subprocess.run(["tar", "-x", "-C", sdk], stdin=archive.stdout, check=True)
        if archive.wait() != 0:
            sys.exit("smoke: git archive failed")
    print("smoke: building smoke plugin and qemu shim")
    subprocess.run(["docker", "run", "--rm", "--cpus", "2", "--name", "bms-smoke-build-%d" % os.getpid(),
                    "--network", "none", "--platform", "linux/amd64",
                    "-v", HERE + ":/harness:ro", "-v", sdk + ":/sdk:ro",
                    "-v", args.retail + ":/retail:ro", "-v", cache + ":/build",
                    args.image, "/harness/plugin/build.sh"], check=True)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--override", help="directory of rebuilt .so files to swap in")
    ap.add_argument("--dbg", help="directory of .so.dbg files for gdb backtraces")
    ap.add_argument("--out", help="output directory (default: <cache>/../runs/<timestamp>)")
    ap.add_argument("--steps", default=os.path.join(HERE, "steps", "default.steps"))
    ap.add_argument("--map", default="credits", help="map to boot (default credits)")
    ap.add_argument("--timeout", type=float, default=2400, help="whole-run watchdog in seconds")
    ap.add_argument("--keep-core", action="store_true")
    ap.add_argument("--no-shim", action="store_true", help="do not preload the qemu quit shim")
    ap.add_argument("--network", action="store_true", help="allow network (Steam logon); default none")
    ap.add_argument("--no-steamclient", action="store_true", help="remove steamclient.so from the stage")
    ap.add_argument("--drop-vpks", help='unmount VPKs, e.g. "bms_models hl2_models" (content survey)')
    ap.add_argument("--loose", help="directory of loose files copied into bms/ (e.g. models/error.mdl)")
    ap.add_argument("srcds_args", nargs="*", help="extra srcds arguments (after --)")
    args = ap.parse_args()
    if args.srcds_args and "--" not in sys.argv[1:]:
        ap.error("unrecognized arguments: %s (srcds arguments go after --)" % " ".join(args.srcds_args))
    args.retail = env_or("BMS_RETAIL", "retail")
    args.content = env_or("BMS_CONTENT", "content")
    args.image = env_or("SMOKE_IMAGE", "image")
    args.cache = env_or("SMOKE_CACHE", "cache")
    args.sdk_repo = env_or("SMOKE_SDK_REPO", "sdk_repo")
    args.sdk_rev = env_or("SMOKE_SDK_REV", "sdk_rev")

    for p in (args.retail, args.content):
        if not os.path.isdir(p):
            sys.exit("smoke: missing %s" % p)
    if args.override and not os.path.isdir(args.override):
        sys.exit("smoke: --override %s is not a directory" % args.override)
    ensure_build(args)

    stamp = time.strftime("%Y%m%d-%H%M%S")
    out = os.path.abspath(args.out or os.path.join(os.path.dirname(args.cache), "runs", stamp))
    os.makedirs(out, exist_ok=True)
    name = "%s-%s-%d" % (os.environ.get("CNAME", "bms-smoke"), stamp, os.getpid())

    cmd = ["docker", "run", "-i", "--rm", "--cpus", "2", "--name", name, "--platform", "linux/amd64",
           "-v", args.retail + ":/retail:ro", "-v", args.content + ":/content:ro",
           "-v", HERE + ":/harness:ro", "-v", args.cache + ":/plugin:ro", "-v", out + ":/out"]
    if not args.network:
        cmd += ["--network", "none"]
    if args.override:
        cmd += ["-v", os.path.abspath(args.override) + ":/override:ro"]
    if args.dbg:
        cmd += ["-v", os.path.abspath(args.dbg) + ":/dbg:ro"]
    if args.keep_core:
        cmd += ["-e", "SMOKE_KEEP_CORE=1"]
    if args.no_shim:
        cmd += ["-e", "SMOKE_NO_SHIM=1"]
    if args.no_steamclient:
        cmd += ["-e", "SMOKE_NO_STEAMCLIENT=1"]
    if args.drop_vpks:
        cmd += ["-e", "SMOKE_DROP_VPKS=" + args.drop_vpks]
    if args.loose:
        cmd += ["-v", os.path.abspath(args.loose) + ":/loose:ro"]
    cmd += [args.image, "/harness/inner.sh"] + SRCDS_ARGS + args.srcds_args + ["+map", args.map]

    with open(os.path.join(out, "command.txt"), "w") as f:
        f.write(" ".join(shlex.quote(c) for c in cmd) + "\n")
    print("smoke: output in %s" % out)
    srv = Server(cmd, os.path.join(out, "smoke.log"), name)
    deadline = time.monotonic() + args.timeout

    results = []
    failure = None
    mark = 0
    for lineno, op, arg in parse_steps(args.steps):
        t = srv.now()
        if op == "send":
            srv.send(arg)
            continue
        if op == "sleep":
            time.sleep(float(arg))
            continue
        if op in ("expect", "expect?"):
            secs, _, rx = arg.partition(" ")
            timeout = min(float(secs), max(1.0, deadline - time.monotonic()))
            pos = srv.wait_for(rx, mark, timeout)
            ok = pos is not None
            results.append({"line": lineno, "expect": rx, "ok": ok, "optional": op == "expect?",
                            "at": round(srv.now(), 2), "took": round(srv.now() - t, 2)})
            srv.note("%s %s (line %d)" % ("ok" if ok else "MISSING", rx, lineno))
            print("  %-7s %6.1fs  %s" % ("ok" if ok else ("skip" if op == "expect?" else "FAIL"),
                                         srv.now() - t, rx))
            if ok:
                mark = pos
            elif op == "expect":
                failure = "step line %d: no match for /%s/ within %ss" % (lineno, rx, secs)
                break
            continue
        sys.exit("smoke: %s:%d: unknown step %r" % (args.steps, lineno, op))

    if srv.proc.poll() is None:
        srv.send("quit")
        quit_deadline = min(deadline, time.monotonic() + 180) - time.monotonic()
        try:
            srv.proc.wait(max(1, quit_deadline))
        except subprocess.TimeoutExpired:
            srv.note("WATCHDOG: no exit after quit; killing")
            failure = failure or "server did not exit after quit"
            srv.kill()
    srv.reader.join(10)
    srv.log.close()

    lines = srv.lines
    exit_code = None
    try:
        exit_code = int(open(os.path.join(out, "exit_code")).read().strip())
    except (OSError, ValueError):
        pass
    fatal = []
    for rx, why in FATAL:
        hit = next((l for l in lines if re.search(rx, l)), None)
        if hit:
            fatal.append({"reason": why, "line": hit})
    backtrace = [l[len("SMOKE_BT: "):] for l in lines if l.startswith("SMOKE_BT: ")]
    noise = {k: sum(1 for l in lines if re.search(rx, l)) for k, rx in NOISE.items()}

    if fatal:
        crash = fatal[0]["reason"] + ": " + fatal[0]["line"]
        failure = crash if failure is None else crash + " (" + failure + ")"
    if failure is None and exit_code is None:
        failure = "no srcds exit code (inner.sh did not finish)"
    elif failure is None and exit_code != 0:
        failure = "srcds exit code %d" % exit_code
    if exit_code is not None and exit_code - 128 in LINUX_SIGNALS:
        failure += " [exit %d = %s]" % (exit_code, LINUX_SIGNALS[exit_code - 128])
    verdict = "PASS" if failure is None else "FAIL"
    summary = {
        "verdict": verdict, "failure": failure, "exit_code": exit_code,
        "steps": results, "fatal": fatal, "backtrace": backtrace, "noise": noise,
        "overrides": open(os.path.join(out, "overrides.txt")).read().splitlines()
        if os.path.exists(os.path.join(out, "overrides.txt")) else [],
        "map": args.map, "steps_file": os.path.relpath(args.steps, HERE),
        "seconds": round(srv.now(), 1),
    }
    with open(os.path.join(out, "result.json"), "w") as f:
        json.dump(summary, f, indent=1)
    print("smoke: overrides: %s" % (", ".join(summary["overrides"]) or "none (retail)"))
    print("smoke: noise: %s" % ", ".join("%s=%d" % kv for kv in noise.items()))
    if backtrace:
        print("smoke: crash backtrace (full: %s):" % os.path.join(out, "backtrace.txt"))
        for l in backtrace[:25]:
            print("    " + l)
    print("SMOKE %s%s  (%.0fs, %s)" % (verdict, "" if failure is None else ": " + failure,
                                       srv.now(), out))
    return 0 if verdict == "PASS" else 1


if __name__ == "__main__":
    sys.exit(main())
