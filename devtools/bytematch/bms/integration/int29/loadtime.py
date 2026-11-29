#!/usr/bin/env python3
"""Integration 29: quiet-disk A/B of the total load time, OpenGL against Metal, cold and warm.

usage: loadtime.py <int29-dir> <user bms folder (read)> [--rounds N] [--first-round N] [--deadline HH:MM]
Two private stages (identity.py), <int29-dir>/s-load-gl (no renderer choice saved: OpenGL) and s-load-metal (the
user's saved Metal choice), each with the user's saves, settings and shader list. One run is: launch with
`+load <newest save>`, until the player walks (console markers, timed as they appear: "loaded" is the first
skill_manifest.cfg run of the load, "walking" is +forward 300 command ticks after it, checked by the position
changing).
cold   the stage has no Metal translation cache, pipeline archive or per-app Metal/GL cache, and the file cache
       holds nothing of the retail content or the stage (int19/filecache.py's msync eviction, checked)
warm   the run straight after that renderer's cold run, everything it left kept
Order per round: one renderer cold then warm, then the other; the first renderer alternates between rounds.
Before every run the script waits until no other game runs and the external disk moves little (iostat, mean of
15 s below QUIET_MBPS). During the run it records the disk's total transfer and the game's own disk reads and
writes (proc_pid_rusage), so the rest is other processes' traffic, and the machine's memory use before the launch
(a short machine drops the file cache between runs). A cold run stays until tometal reports its pipeline pre-build
(Metal) or for a minute (GL) before quitting, so the warm run starts from a full session. A pair in which a run
failed, started on a busy disk or overlapped another game before the player walked (such a run is stopped at once)
does not count and is run again (its results are kept, renamed <run>~N), up to RETRIES times; pairs that already
count are skipped, so the script can be run again. After --deadline no further run starts, a wait for quiet included.
Results: <int29-dir>/evidence/loadtime/<round>-<renderer>-<state>/result.json and table.md.
"""
import argparse
import ctypes
import json
import os
import re
import shutil
import signal
import subprocess
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.dont_write_bytecode = True
sys.path.insert(0, str(HERE.parent / 'int23'))
import probe  # noqa: E402
import identity  # noqa: E402
import seed  # noqa: E402

QUIET_MBPS = 4.0
QUIET_WAIT = 2700           # seconds a run waits for a quiet disk before it runs anyway (and says so)
RETRIES = 6
CFG = '''con_timestamp 1
sv_allow_wait_command 1
engine_no_focus_sleep 0
alias i29_idle ""
alias i29_hook i29_first
alias i29_first "alias i29_hook i29_idle; echo I29_LOADED; wait 300; i29_w1"
alias i29_w1 "gameui_hide; echo I29_BEFORE; getpos; +forward; echo I29_WALKING; wait 100; -forward; i29_w2"
alias i29_w2 "wait 30; echo I29_AFTER; getpos; echo I29_POLL; i29_poll"
alias i29_poll "wait 30; exec i29_poll"
'''


def physical_disk(path):
    """The whole physical disk behind a volume (APFS: the physical store's disk)."""
    device = subprocess.run(['df', str(path)], capture_output=True, text=True, check=True).stdout.split('\n')[1].split()[0]
    info = subprocess.run(['diskutil', 'info', device], capture_output=True, text=True, check=True).stdout
    store = re.search(r'APFS Physical Store:\s+(disk\d+)', info) or re.search(r'Part of Whole:\s+(disk\d+)', info)
    return store[1]


def disk_total_mb(disk):
    """MB moved by the disk since boot (iostat -I)."""
    out = subprocess.run(['iostat', '-I', '-d', disk], capture_output=True, text=True, check=True).stdout
    return float(out.split()[-1])


class RUsage(ctypes.Structure):
    _fields_ = [('uuid', ctypes.c_uint8 * 16)] + [(n, ctypes.c_uint64) for n in (
        'user', 'system', 'pkg_wkups', 'intr_wkups', 'pageins', 'wired', 'resident', 'footprint', 'start', 'exit',
        'child_user', 'child_system', 'child_pkg', 'child_intr', 'child_pageins', 'child_elapsed',
        'bytes_read', 'bytes_written')]


libproc = ctypes.CDLL('/usr/lib/libproc.dylib', use_errno=True)


def process_io(pid):
    usage = RUsage()
    if libproc.proc_pid_rusage(pid, 2, ctypes.byref(usage)):
        return None
    return usage.bytes_read / 1e6, usage.bytes_written / 1e6


def games():
    return subprocess.run(['pgrep', '-x', 'bms_osx'], capture_output=True, text=True).stdout.split()


class Deadline(Exception):
    pass


def wait_quiet(disk, log, deadline):
    """Wait for no game and a quiet disk; returns what was seen last."""
    started = time.time()
    while True:
        others = games()
        if not others:
            out = subprocess.run(['iostat', '-d', '-w', '5', '-c', '4', disk], capture_output=True, text=True,
                                 check=True).stdout.split('\n')
            rates = [float(l.split()[2]) for l in out if len(l.split()) == 3 and l.split()[0][0].isdigit()][1:]
            mean = sum(rates) / len(rates)
        else:
            rates, mean = [], None
        quiet = not others and mean is not None and mean < QUIET_MBPS
        waited = time.time() - started
        if deadline and time.time() > deadline:
            raise Deadline
        # With a game running the run would not count, so only a busy disk alone ends the wait.
        if quiet or (waited > QUIET_WAIT and not others):
            return dict(quiet=quiet, waited_s=round(waited), mbps_before=mean and round(mean, 2), samples=rates,
                        other_games=len(others))
        log('waiting for a quiet disk: %s, other games %d (%.0f s)' % (
            '-' if mean is None else '%.1f MB/s' % mean, len(others), waited))
        time.sleep(10 if others else 5)


def memory():
    """GB free, file-backed and held by the compressor (vm_stat)."""
    out = subprocess.run(['vm_stat'], capture_output=True, text=True, check=True).stdout
    page = int(re.search(r'page size of (\d+) bytes', out)[1])

    def gb(name):
        return round(int(re.search(name + r':\s+(\d+)', out)[1]) * page / 1e9, 2)
    return dict(free_gb=gb('Pages free'), file_backed_gb=gb('File-backed pages'),
                compressor_gb=gb('Pages occupied by compressor'))


def counts(result):
    overlapped = result.get('games_before_walking', result['other_games_during'])
    return bool(result['passed'] and result['quiet']['quiet'] and not overlapped)


def resident_gb(filecache, folders):
    return round(sum(filecache.resident(f)['resident_bytes'] for f in folders) / 1e9, 2)


def position(text, marker):
    """The first getpos output from the marker's line on (the console can join neighbouring lines)."""
    found = re.search(r'(?<!\w)%s(?!\w)' % marker, text)
    if not found:
        return None
    line = text.rfind('\n', 0, found.start()) + 1
    pos = re.search(r'setpos ([-\d.]+) ([-\d.]+) ([-\d.]+);', text[line:])
    return pos and [float(v) for v in pos.groups()]


def restore(stage, user, renderer, glshaders):
    """The same saves and settings before every run; the shader list too before a cold run."""
    bms = stage / 'bms'
    shutil.rmtree(bms / 'save', ignore_errors=True)
    keep = (bms / 'glshaders.cfg').read_bytes() if not glshaders and (bms / 'glshaders.cfg').is_file() else None
    seed.user_data(stage, user, 'saved' if renderer == 'metal' else None, saves=True)
    if keep is not None:
        (bms / 'glshaders.cfg').write_bytes(keep)


def run(root, stage, user, renderer, state, name, port, filecache, disk, log, deadline):
    bms = stage / 'bms'
    out = root / 'evidence/loadtime' / name
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    cold = state == 'cold'
    restore(stage, user, renderer, cold)
    cache = seed.metal_cache(stage)
    notes = {}
    folders = [filecache.CONTENT, stage]
    if cold:
        shutil.rmtree(bms / 'mtlpipelines', ignore_errors=True)
        for n in ('mtlpipelines.bin', 'mtlshadercache.bin'):
            (bms / n).unlink(missing_ok=True)
        shutil.rmtree(cache, ignore_errors=True)
        assert not cache.exists() and not (bms / 'mtlshadercache.bin').exists() and not (bms / 'mtlpipelines').exists()
    notes['game_caches_before'] = dict(
        per_app_cache=cache.exists(), translation_cache=(bms / 'mtlshadercache.bin').is_file(),
        pipeline_archive=(bms / 'mtlpipelines').is_dir())
    (bms / 'cfg/i29_load.cfg').write_text(CFG)
    probe.private_copy(bms / 'cfg/skill_manifest.cfg', 'i29_hook\n')
    poll = bms / 'cfg/i29_poll.cfg'
    poll.write_text('i29_poll\n')
    (bms / 'console.log').unlink(missing_ok=True)
    newest = max((bms / 'save').glob('*.sav'), key=lambda f: f.stat().st_mtime)
    command = [str(probe.LAUNCH), str(stage), '-port', str(port), '+clientport', str(port + 1),
               '+con_timestamp', '1', '+exec', 'i29_load', '+load', newest.stem]
    # Quiet first, then (cold) drop the file cache and check; nothing reads the content between that and the launch.
    quiet = wait_quiet(disk, log, deadline)
    if cold:
        for folder in folders:
            filecache.evict(folder)
    notes['resident_gb_before'] = resident_gb(filecache, folders)
    notes['memory_before'] = memory()
    (out / 'command.json').write_text(json.dumps(command, indent=1))
    environment = dict(os.environ, BMS_STEAMSTUB='1', TMPDIR=str(root / 'tmp'))
    environment.pop('MTL_DEBUG_LAYER', None)

    def console():
        path = bms / 'console.log'
        return path.read_text(errors='replace') if path.is_file() else ''

    seen, others_seen, load = {}, set(), [os.getloadavg()[0]]
    with open(out / 'stdout.log', 'wb') as stream, open(out / 'frontwatch.log', 'w') as front:
        watcher = subprocess.Popen([str(root / 'tools/frontpid'), '1800'], stdout=front)
        disk_start = disk_total_mb(disk)
        started = time.time()
        game = subprocess.Popen(command, stdout=stream, stderr=subprocess.STDOUT, start_new_session=True,
                                env=environment)
        quit_sent = None
        looked = 0.0
        overlap_at_walking = None
        try:
            while game.poll() is None:
                now = time.time() - started
                text = console()
                for marker in ('I29_LOADED', 'I29_WALKING', 'I29_AFTER', 'I29_POLL'):
                    # The Mac console can put an echo on the end of another command's line (getpos's).
                    if marker not in seen and re.search(r'(?<!\w)%s(?!\w)' % marker, text):
                        seen[marker] = round(now, 2)
                        if marker == 'I29_WALKING':
                            io = process_io(game.pid)
                            seen['io_at_walking'] = dict(
                                disk_mb=round(disk_total_mb(disk) - disk_start, 1),
                                game_read_mb=io and round(io[0], 1), game_written_mb=io and round(io[1], 1))
                if now - looked > 5:
                    looked = now
                    others_seen.update(p for p in games() if int(p) != game.pid)
                    load.append(os.getloadavg()[0])
                if 'I29_WALKING' not in seen:
                    if others_seen:     # the measurement is spoilt: stop this game and try the pair again
                        os.killpg(game.pid, signal.SIGKILL)
                        break
                elif overlap_at_walking is None:
                    overlap_at_walking = len(others_seen)
                if 'I29_POLL' in seen and quit_sent is None:
                    after = now - seen['I29_POLL']
                    printed = (out / 'stdout.log').read_text(errors='replace') + text
                    if renderer == 'metal':
                        built = re.search(r'\[tometal\] pre-built \d+ pipelines', printed)
                        if built and 'prebuilt' not in seen:
                            seen['prebuilt'] = round(now, 2)
                        ready = after > 25 and (not cold or ('prebuilt' in seen and now - seen['prebuilt'] > 22)
                                                or after > 420)
                    else:
                        ready = after > (60 if cold else 25)
                    if ready:
                        fresh = poll.with_suffix('.tmp')
                        fresh.write_text('mtl_mem; echo I29_QUIT; quit\n' if renderer == 'metal'
                                         else 'echo I29_QUIT; quit\n')
                        fresh.replace(poll)
                        quit_sent = now
                if now > 1500 or (quit_sent and now - quit_sent > 400):
                    os.killpg(game.pid, signal.SIGKILL)
                    break
                time.sleep(0.05)
            status = game.wait()
        finally:
            for process in (game, watcher):
                if process.poll() is None:
                    process.kill()
                    process.wait()
    text = console()
    (out / 'console.log').write_text(text)
    stdout = (out / 'stdout.log').read_text(errors='replace')
    before, after = position(text, 'I29_BEFORE'), position(text, 'I29_AFTER')
    moved = None
    if before and after:
        moved = round(sum((a - b) ** 2 for a, b in zip(before, after)) ** 0.5, 1)
    expected = 'Renderer: %s' % ('Metal (saved setting)' if renderer == 'metal' else 'OpenGL (default)')
    result = dict(
        run=name, renderer=sorted(set(re.findall(r'^Renderer: .*$', stdout, re.M))), state=state, exit=status,
        save=newest.name, loaded_s=seen.get('I29_LOADED'), walking_s=seen.get('I29_WALKING'), moved_units=moved,
        prebuilt_s=seen.get('prebuilt'), io_at_walking=seen.get('io_at_walking'), quiet=quiet,
        other_games_during=len(others_seen),
        games_before_walking=len(others_seen) if overlap_at_walking is None else overlap_at_walking,
        load=[round(v, 1) for v in load], **notes,
        session=re.findall(r'\[tometal\] (session: .*)', stdout + text)[-1:],
        problems=sorted(set(re.findall(r'.*(?:Host_Error|GL_INVALID|failed assertion).*', stdout + text)))[:10],
        suppressed=re.findall(r'.*\[nofocus\] suppressed.*', stdout),
        frontmost=[l for l in (out / 'frontwatch.log').read_text().splitlines()
                   if l.split()[1:2] == [str(game.pid)]],
        crash_reports=probe.crash_reports(started - 5, game.pid) if status else [],
        identifier=probe.test_identifier(stage).decode())
    io = result['io_at_walking']
    if io and io.get('game_read_mb') is not None and result['walking_s']:
        io['disk_mbps'] = round(io['disk_mb'] / result['walking_s'], 1)
        io['other_mb'] = round(io['disk_mb'] - io['game_read_mb'] - io['game_written_mb'], 1)
    result['passed'] = bool(status == 0 and result['walking_s'] and moved and moved > 20
                            and result['renderer'] == [expected] and not result['suppressed']
                            and not result['frontmost'] and not result['crash_reports'] and not result['problems'])
    (out / 'result.json').write_text(json.dumps(result, indent=1))
    log(json.dumps(result))
    return result


def table(root):
    rows = [dict(json.loads(p.read_text()), directory=p.parent.name)
            for p in sorted((root / 'evidence/loadtime').glob('*/result.json'))]
    lines = ['| run | counts | loaded s | walking s | disk MB to walking | game read MB | other MB | disk MB/s | '
             'MB/s before | waited s | load at start | cached GB before | other games | free / file / compressor GB |',
             '|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|']
    for r in rows:
        io = r.get('io_at_walking') or {}
        mem = r.get('memory_before') or {}
        lines.append('| %s | %s | %s | %s | %s | %s | %s | %s | %s%s | %s | %s | %s | %s | %s / %s / %s |' % (
            r['directory'], 'yes' if counts(r) and '~' not in r['directory'] else 'no', r['loaded_s'],
            r['walking_s'], io.get('disk_mb'), io.get('game_read_mb'), io.get('other_mb'), io.get('disk_mbps'),
            r['quiet']['mbps_before'], '' if r['quiet']['quiet'] else ' (busy)', r['quiet']['waited_s'], r['load'][0],
            r['resident_gb_before'], r['other_games_during'], mem.get('free_gb'), mem.get('file_backed_gb'),
            mem.get('compressor_gb')))
    lines += ['', '| renderer | state | runs | walking s, median (min-max) | loaded s, median |', '|---|---|---:|---|---:|']
    for state in ('cold', 'warm'):
        for renderer in ('gl', 'metal'):
            got = [r for r in rows if counts(r) and '~' not in r['directory'] and r['state'] == state
                   and r['run'].split('-')[1] == renderer]
            if not got:
                continue
            walk = sorted(r['walking_s'] for r in got)
            loaded = sorted(r['loaded_s'] for r in got)
            lines.append('| %s | %s | %d | %.1f (%.1f-%.1f) | %.1f |' % (
                renderer, state, len(got), walk[len(walk) // 2], walk[0], walk[-1], loaded[len(loaded) // 2]))
    (root / 'evidence/loadtime/table.md').write_text('\n'.join(lines) + '\n')
    return '\n'.join(lines)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('root', type=Path)
    parser.add_argument('user', type=Path)
    parser.add_argument('--rounds', type=int, default=3)
    parser.add_argument('--first-round', type=int, default=1)
    parser.add_argument('--deadline', help='HH:MM today')
    args = parser.parse_args()
    root, user = args.root.resolve(), args.user.resolve()
    sys.path.insert(0, str(root / 'tools'))
    import filecache  # noqa: E402  (int19's tool, copied to <int29-dir>/tools)
    (root / 'tmp').mkdir(exist_ok=True)
    (root / 'evidence/loadtime').mkdir(parents=True, exist_ok=True)
    disk = physical_disk(root)
    deadline = args.deadline and time.mktime(time.strptime(
        time.strftime('%Y-%m-%d ') + args.deadline, '%Y-%m-%d %H:%M'))
    stages = {r: root / ('s-load-' + r) for r in ('gl', 'metal')}
    for renderer, stage in stages.items():
        if not stage.exists():
            seed.clone(identity.source(root), stage)

    def log(line):
        print(time.strftime('%H:%M:%S'), line, flush=True)

    results = root / 'evidence/loadtime'

    def counted(name):
        path = results / name / 'result.json'
        return path.is_file() and counts(json.loads(path.read_text()))

    def set_aside(name):
        if (results / name).exists():
            number = 1
            while (results / ('%s~%d' % (name, number))).exists():
                number += 1
            (results / name).rename(results / ('%s~%d' % (name, number)))

    done = []
    for number in range(args.first_round, args.first_round + args.rounds):
        order = ('gl', 'metal') if number % 2 else ('metal', 'gl')
        for renderer in order:
            names = ['%d-%s-%s' % (number, renderer, state) for state in ('cold', 'warm')]
            for attempt in range(RETRIES):
                if all(counted(n) for n in names):
                    break
                for name in names:
                    set_aside(name)
                for name, state in zip(names, ('cold', 'warm')):
                    log('run %s (attempt %d)' % (name, attempt + 1))
                    try:
                        result = run(root, stages[renderer], user, renderer, state, name,
                                     29200 + 8 * number + 2 * (renderer == 'metal') + 4 * (state == 'warm'),
                                     filecache, disk, log, deadline)
                    except Deadline:
                        log('deadline %s reached: no further runs' % args.deadline)
                        print(table(root), flush=True)
                        sys.exit(1)
                    print(table(root), flush=True)
                    if not counts(result):
                        break
            done.append(all(counted(n) for n in names))
    print(table(root), flush=True)
    print('pairs that count: %d / %d' % (sum(done), len(done)))
    sys.exit(0 if all(done) else 1)


if __name__ == '__main__':
    main()
