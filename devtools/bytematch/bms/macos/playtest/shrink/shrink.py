#!/usr/bin/env python3
"""Do short GL sessions keep the rows of the user shader list (<game>/glshaders.cfg)?

usage: shrink.py <lane dir> prepare <stage> <GAME to clone> [--lib BUILT_DYLIB ...]
       shrink.py <lane dir> run <label> <stage> <scenario> <bms list> [--bshift-list CFG]

prepare  APFS-clones a staged game into <lane>/s/<stage>: private bundle identifier, windowed video
         settings for both games and the menu test hook in <game>/custom (lane bms-r12-blueshift's:
         the retail main.qml plus a Timer reading r12-request.txt).
run      installs a copy of the given list(s) and of the stage's own settings, runs one scenario in the
         background through playtest/nofocus/launch.sh (offline Steam stand-in, app 480), and counts the
         rows of both games' lists: as they went in, at each checkpoint and after the quit.

"Menu" is the first moment the hook answers (main menu visible, not loading); the times below are
counted from it.

menu5 menu15 menu60   quit at the menu after that many seconds
menufull              quit at the menu once the warm-up has finished the user list
map                   map bm_c1a0a after 3 s, quit 600 frames after arriving
autoconfig            -autoconfig, quit after 15 s
autoconfig-map        -autoconfig, then as map
novideo               no cfg/videoconfig_mac.cfg (a first launch; -windowed stays), quit after 15 s
dxlevel               -dxlevel 95, quit after 15 s (the launcher removes -dxlevel on POSIX)
noload                +mat_autoload_glshaders 0, quit after 15 s
noload-map            +mat_autoload_glshaders 0, then as map
nosave                +mat_autosave_glshaders 0, quit after 15 s
restart               _restart after 10 s, quit 15 s after the second menu
bshift-menu15         start in the bshift folder instead (BMS_GAME), quit after 15 s
bshift-autoconfig     the same with -autoconfig
bshift-novideo        the same without bshift/cfg/videoconfig_mac.cfg (a first visit; -windowed stays)
switch                Add-ons > Games to the bshift folder after 10 s, back after 15 s, quit after 15 s
"""
import collections
import glob
import hashlib
import json
import os
import re
import shutil
import signal
import subprocess
import sys
import time
from pathlib import Path

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
BLUESHIFT = HERE.parent / 'blueshift'
PLAY = Path('/Volumes/Expansion/mac-ports/blackmesa-work/playtest/nofocus')
RETAIL_ID = b'com.crowbarcollective.blackmesa'
GAMES = ('bms', 'bshift')
FIELDS = ('vs', 'ps', 'vs_static', 'ps_static', 'vs_dynamic', 'ps_dynamic')
# The six fields in a GL_DRAW_STATE line are: vs, static, dynamic, ps, static, dynamic.
TRACE = re.compile(r'GL_DRAW_STATE t=\S+ n=\d+ preloaded=\d (\S+) (-?\d+) (-?\d+) (\S+) (-?\d+) (-?\d+) '
                   r'\| ([0-9a-f]+(?: [0-9a-f]+)*) \|')


def identifier(stage):
    return b'com.crowbarcollective.shk' + hashlib.sha1(str(stage.resolve()).encode()).hexdigest()[:6].encode()


def isolate(stage):
    """Give the stage's executable a private identifier of the same length, keeping its entitlements."""
    exe = stage / 'bms_osx'
    ident = identifier(stage)
    assert len(ident) == len(RETAIL_ID)
    entitlements = subprocess.run(['codesign', '-d', '--entitlements', '-', '--xml', str(exe)],
                                  capture_output=True, check=True).stdout
    data = exe.read_bytes()
    assert RETAIL_ID in data, 'no retail identifier in %s' % exe
    plist = stage.parent / (stage.name + '.entitlements.plist')
    plist.write_bytes(entitlements)
    exe.unlink()
    exe.write_bytes(data.replace(RETAIL_ID, ident))
    exe.chmod(0o755)
    command = ['codesign', '--force', '--sign', '-', '--options', 'runtime', '--identifier', ident.decode()]
    if entitlements.strip():
        command += ['--entitlements', str(plist)]
    subprocess.run(command + [str(exe)], check=True, capture_output=True)
    plist.unlink()
    verify_identity(stage)


def verify_identity(stage):
    exe = stage / 'bms_osx'
    shown = subprocess.run(['codesign', '-dv', str(exe)], capture_output=True, text=True, check=True).stderr
    ident = identifier(stage).decode()
    assert 'Identifier=%s\n' % ident in shown and RETAIL_ID not in exe.read_bytes(), shown
    subprocess.run(['codesign', '--verify', str(exe)], check=True, capture_output=True)
    return ident


def own_copy(path, text):
    """Write a stage file without writing through a link into the retail depot."""
    path.unlink(missing_ok=True)
    path.write_text(text, errors='surrogateescape')


def prepare(lane, name, source, libs):
    stage = lane / 's' / name
    if stage.exists():
        sys.exit('%s exists' % stage)
    subprocess.run(['cp', '-c', '-R', str(source), str(stage)], check=True)
    if libs:
        sys.path.insert(0, str(HERE.parents[1] / 'build'))
        import bundle
        for lib in libs:
            dest = stage / 'bin' / lib.name
            dest.unlink()
            shutil.copy2(lib, dest)
            bundle.rewrite_binary(dest, bundle.bundled_map(stage), bundle.GAME_RPATHS)
            bundle.adhoc_sign(dest)
    isolate(stage)
    pristine = lane / 's' / (name + '.settings')
    shutil.rmtree(pristine, ignore_errors=True)
    for game in GAMES:
        cfg = stage / game / 'cfg'
        keep = pristine / game
        keep.mkdir(parents=True)
        video = (cfg / 'videoconfig_mac.cfg').read_text(errors='surrogateescape')
        video = re.sub(r'("ScreenWindowed"\s+)"0"', r'\1"1"', video)
        assert re.search(r'"ScreenWindowed"\s+"1"', video)
        (keep / 'videoconfig_mac.cfg').write_text(video, errors='surrogateescape')
        for file in ('config.cfg',):
            if (cfg / file).is_file():
                shutil.copyfile(cfg / file, keep / file)
        manifest = cfg / 'skill_manifest.cfg'
        own_copy(manifest, manifest.read_text(errors='replace').rstrip() + '\nshk_hook\n')
    retail = lane / 'tmp/retailqml'
    shutil.rmtree(retail, ignore_errors=True)
    subprocess.run([sys.executable, '-I', str(BLUESHIFT / 'vpkx.py'), str(stage / 'bms/bms_misc_dir.vpk'),
                    str(retail), 'ui/themes/default/main.qml'], check=True, stdout=subprocess.DEVNULL)
    for game in GAMES:
        hook = stage / game / 'custom/shkhook/ui/themes/default/main.qml'
        hook.parent.mkdir(parents=True)
        subprocess.run([sys.executable, '-I', str(BLUESHIFT / 'make_hook.py'),
                        str(retail / 'ui/themes/default/main.qml'), str(hook)], check=True)
    cloud = [str(f) for game in GAMES for f in (stage / game / 'cfg').glob('*.cfg')
             if f.is_file() and 'cl_cloud_settings' in f.read_text(errors='replace')]
    assert not cloud, cloud
    print('stage %s identifier %s' % (stage, verify_identity(stage)))


def parse(path):
    if not path or not Path(path).is_file():
        return None
    rows = []
    for match in re.finditer(r'"\d+"\s*\{(.*?)\}', Path(path).read_text(errors='replace'), re.S):
        row = dict(re.findall(r'"([^"]+)"\s+"([^"]*)"', match.group(1)))
        rows.append((tuple(row[f] for f in FIELDS), row.get('draw')))
    return rows


def compare(before, after, factory, real):
    """What became of the input rows and their draw states."""
    if after is None:
        return None
    new = dict(after)
    result = dict(rows=len(after), unique=len(new), with_state=sum(bool(s) for s in new.values()),
                  bytes=None)
    if before is None:
        return result
    old = dict(before)
    states = collections.Counter()
    for key, state in old.items():
        if key not in new:
            states['row dropped, had state' if state else 'row dropped, no state'] += 1
        elif state:
            got = new[key]
            states['state unchanged' if got == state else 'state now a real draw\'s' if got and got in real.get(key, ())
                   else 'state lost' if not got else 'state replaced by another'] += 1
    result.update(input_rows=len(old), input_missing=sum(k not in new for k in old),
                  input_user_only_missing=sum(k not in new for k in old if k not in factory),
                  added=sum(k not in old for k in new), input_states=sum(bool(s) for s in old.values()),
                  states=dict(states))
    return result


class Run:
    def __init__(self, lane, label, stage, scenario, extra_args):
        self.stage = stage
        self.out = lane / 'evidence' / label
        shutil.rmtree(self.out, ignore_errors=True)
        self.out.mkdir(parents=True)
        self.lane = lane
        self.scenario = scenario
        self.extra = extra_args
        self.serial = 0
        self.started = time.time()
        self.failed = []
        self.checkpoints = {game: [] for game in GAMES}
        self.pids = set()
        self.visible = []
        self.load = []
        self.others = []

    def text(self, name):
        path = self.out / name
        return path.read_text(errors='replace') if path.exists() else ''

    def console(self, game):
        log = self.stage / game / 'console.log'
        return log.read_text(errors='replace') if log.exists() else ''

    def note(self, line):
        line = '%7.1fs %s' % (time.time() - self.started, line)
        print(line, flush=True)
        with open(self.out / 'steps.log', 'a') as f:
            f.write(line + '\n')

    def checkpoint(self, tag):
        for game in GAMES:
            source = self.stage / game / 'glshaders.cfg'
            if not source.is_file():
                continue
            copy = self.out / ('%s-%d-%s.cfg' % (game, len(self.checkpoints[game]) + 1, tag))
            shutil.copyfile(source, copy)
            rows = len(parse(copy))
            self.checkpoints[game].append((tag, copy))
            self.note('%s list at %s: %d rows, %d bytes' % (game, tag, rows, copy.stat().st_size))

    def sample(self):
        self.load.append(os.getloadavg()[0])
        if len(self.load) % 10 == 1:
            ps = subprocess.run(['ps', '-Ao', 'pid=,comm='], capture_output=True, text=True).stdout
            self.others.append(sum(1 for line in ps.splitlines() if line.endswith('bms_osx')
                                   and int(line.split()[0]) not in self.pids))

    def alive(self):
        return self.process.poll() is None

    def wait(self, test, what, limit):
        end = time.time() + limit
        while time.time() < end and self.alive():
            if test():
                return True
            self.sample()
            time.sleep(0.25)
        if test():
            return True
        self.failed.append('no %s (%s)' % (what, 'exited' if not self.alive() else 'timeout'))
        self.note(self.failed[-1])
        return False

    def send(self, request):
        for game in GAMES:
            new = self.stage / game / 'r12-request.new'
            new.write_text(request + '\n')
            new.replace(self.stage / game / 'r12-request.txt')
        self.note('request: ' + request)

    def menu(self, what, limit=420):
        """Wait until the hook answers: the menu is up and nothing is loading."""
        self.serial += 1
        token = 'ping-%d' % self.serial
        self.send("! '%s'" % token)
        ok = self.wait(lambda: 'R12 HOOK eval: ' + token in self.text('stdout.log'), what, limit)
        if ok:
            self.note(what)
            self.find_pid()
        return ok

    def ask(self, request, pause=3.0):
        self.send(request)
        self.sleep(pause)

    def sleep(self, seconds):
        end = time.time() + seconds
        while time.time() < end and self.alive():
            self.sample()
            time.sleep(0.25)

    def find_pid(self):
        found = subprocess.run(['pgrep', '-f', '^%s/bms_osx ' % self.stage], capture_output=True,
                               text=True).stdout.split()
        for pid in map(int, found):
            self.pids.add(pid)
            windows = subprocess.run([str(PLAY / 'winlist'), str(pid)], capture_output=True, text=True).stdout
            self.visible += [w for w in windows.splitlines()
                             if ' onscreen 1 ' in w and not re.search(r' alpha 0 ', w)]

    def quit(self):
        self.send('_ quit')

    def map_then_quit(self):
        self.sleep(3)
        self.send('_ alias shk_hook shk_arrived; map bm_c1a0a')
        if self.wait(lambda: 'SHK_ARRIVED' in self.console('bms'), 'map arrival', 600):
            self.checkpoint('mapload')
            self.wait(lambda: 'SHK_QUIT' in self.console('bms'), 'quit request on the map', 300)

    def drive(self):
        if not self.menu('first menu'):
            return
        name = self.scenario
        delays = dict(menu5=5, menu15=15, menu60=60, autoconfig=15, novideo=15, dxlevel=15, noload=15,
                      nosave=15)
        delays.update({'bshift-menu15': 15, 'bshift-autoconfig': 15, 'bshift-novideo': 15})
        if name == 'menufull':
            if self.wait(lambda: 'Loaded program cache file "glshaders.cfg"' in self.text('stdout.log'),
                         'finished user list', 600):
                self.sleep(3)
                self.quit()
        elif name in delays:
            self.sleep(delays[name])
            self.quit()
        elif name in ('map', 'autoconfig-map', 'noload-map'):
            self.map_then_quit()
        elif name == 'restart':
            self.sleep(10)
            self.ask('_ echo SHK_SEND_RESTART; _restart', 2.5)
            self.send("! 'overwrite'")          # the new process must not read the restart again
            if not self.wait(lambda: self.text('stdout.log').count('Restarting: ') >= 1, 'restart', 120):
                return
            self.checkpoint('restart')
            if not self.menu('menu after _restart'):
                return
            self.sleep(15)
            self.quit()
        elif name == 'switch':
            self.sleep(10)
            if not self.switch("BlackMesaEngine.listModEntries().filter(function (e) { return "
                               "e.title.indexOf('Blue Shift') >= 0 })[0]", 1, 'switch to bshift'):
                return
            if not self.menu('Blue Shift menu'):
                return
            self.sleep(15)
            if not self.switch('router.currentItem.selectedGame', 2, 'switch back'):
                return
            if not self.menu('Black Mesa menu again'):
                return
            self.sleep(15)
            self.quit()
        else:
            raise SystemExit('unknown scenario ' + name)

    def switch(self, entry, count, tag):
        """What the Add-ons > Games page does: open it, pick a row, confirm the switch."""
        self.ask("! router.currentItem.activate('addons')", 4)
        self.ask('games', 4)
        self.ask('! JSON.stringify(BlackMesaEngine.listModEntries())')
        self.ask('! router.currentItem.requestSwitch(%s)' % entry)
        self.send('! router.currentItem.switchGame()')
        self.sleep(2.5)
        self.send("! 'overwrite'")
        if not self.wait(lambda: self.text('stdout.log').count('Restarting: ') >= count, tag, 120):
            return False
        self.checkpoint(tag.replace(' ', '-'))
        return True

    def run(self, port):
        stage = self.stage
        ident = verify_identity(stage)
        args = [str(PLAY / 'launch.sh'), str(stage), '+engine_no_focus_sleep', '0', '+con_timestamp', '1',
                '+sv_allow_wait_command', '1', '+exec', 'shk_boot', '-port', str(port), '+clientport',
                str(port + 1), '-gl_trace_draw_states'] + self.extra
        (self.out / 'command.json').write_text(json.dumps(args, indent=1))
        env = dict(os.environ, BMS_STEAMSTUB='1', TMPDIR=str(self.lane / 'tmp'))
        env.pop('BMS_STEAMSTUB_UGC', None)
        env.pop('BMS_GAME', None)
        if self.scenario.startswith('bshift-'):
            env['BMS_GAME'] = str(stage / 'bshift')
        self.started = time.time()
        front = open(self.out / 'frontwatch.log', 'w')
        watcher = subprocess.Popen([str(PLAY / 'frontwatch'), '1500'], stdout=front, stderr=subprocess.STDOUT)
        stream = open(self.out / 'stdout.log', 'wb')
        self.process = subprocess.Popen(args, stdout=stream, stderr=subprocess.STDOUT, start_new_session=True,
                                        env=env)
        status = None
        try:
            self.drive()
            if not self.wait_exit(120 if self.failed else 420):
                self.failed.append('killed')
                os.killpg(self.process.pid, signal.SIGKILL)
            status = self.process.wait()
        finally:
            if self.process.poll() is None:
                os.killpg(self.process.pid, signal.SIGKILL)
                self.process.wait()
            watcher.terminate()
            watcher.wait()
            front.close()
            stream.close()
        self.checkpoint('after')
        return status, ident

    def wait_exit(self, limit):
        if self.failed and self.alive():
            self.quit()
        end = time.time() + limit
        while time.time() < end:
            if not self.alive():
                return True
            self.sample()
            time.sleep(0.25)
        return False


def run(lane, label, name, scenario, bms_list, bshift_list, port):
    stage = lane / 's' / name
    settings = lane / 's' / (name + '.settings')
    extra = {'autoconfig': ['-autoconfig'], 'autoconfig-map': ['-autoconfig'], 'dxlevel': ['-dxlevel', '95'],
             'noload': ['+mat_autoload_glshaders', '0'], 'noload-map': ['+mat_autoload_glshaders', '0'],
             'nosave': ['+mat_autosave_glshaders', '0'], 'bshift-autoconfig': ['-autoconfig']}.get(scenario, [])
    game_run = Run(lane, label, stage, scenario, extra)
    inputs = dict(bms=bms_list, bshift=bshift_list)
    for game in GAMES:
        root = stage / game
        for stale in ('console.log', 'r12-request.txt', 'cfg/autoconfig_intermediate.cfg'):
            if (root / stale).is_file() and not (root / stale).is_symlink():
                (root / stale).unlink()
        for file in (settings / game).iterdir():
            own_copy(root / 'cfg' / file.name, file.read_text(errors='surrogateescape'))
        (root / 'glshaders.cfg').unlink(missing_ok=True)
        if inputs[game]:
            shutil.copyfile(inputs[game], root / 'glshaders.cfg')
        own_copy(root / 'cfg/shk_boot.cfg',
                 'echo SHK_BOOT\nalias shk_hook ""\n'
                 'alias shk_arrived "alias shk_hook echo; echo SHK_ARRIVED; gameui_hide; hideconsole; wait 600; shk_end"\n'
                 'alias shk_end "status; echo SHK_QUIT; wait 30; quit"\n')
    if scenario in ('novideo', 'bshift-novideo'):
        (stage / ('bshift' if scenario == 'bshift-novideo' else 'bms') / 'cfg/videoconfig_mac.cfg').unlink()
    game_run.checkpoint('before')
    status, ident = game_run.run(port)
    stdout = game_run.text('stdout.log')
    for game in GAMES:
        log = stage / game / 'console.log'
        if log.exists():
            shutil.copyfile(log, game_run.out / ('console-%s.log' % game))
    both = stdout + game_run.console('bms') + game_run.console('bshift')
    real = collections.defaultdict(set)
    for m in TRACE.finditer(stdout):
        real[(m[1], m[4], m[2], m[5], m[3], m[6])].add(m[7])
    factory = {key for key, _ in parse(stage / 'bms/glbaseshaders_osx.cfg')}
    lists = {}
    for game in GAMES:
        points = game_run.checkpoints[game]
        before = parse(points[0][1]) if points and points[0][0] == 'before' else None
        lists[game] = []
        for tag, path in points:
            entry = compare(before, parse(path), factory, real)
            entry.update(at=tag, bytes=path.stat().st_size)
            lists[game].append(entry)
    reports = []
    if status != 0:
        time.sleep(20)
    for report in glob.glob(str(Path.home() / 'Library/Logs/DiagnosticReports/bms_osx-*.ips')):
        if os.path.getmtime(report) >= game_run.started - 5:
            body = Path(report).read_text(errors='replace')
            if any('"pid" : %d,' % pid in body for pid in game_run.pids):
                reports.append(report)
                shutil.copy2(report, game_run.out)
    load = sorted(game_run.load)
    result = dict(
        label=label, scenario=scenario, stage=str(stage), identifier=ident, exit=status,
        seconds=round(time.time() - game_run.started, 1), failed=game_run.failed,
        pids=sorted(game_run.pids), game_frontmost=[l for l in game_run.text('frontwatch.log').splitlines()
                                                    if 'bms_osx' in l or ident in l],
        visible_windows=game_run.visible,
        suppressed=[l for l in stdout.splitlines() if '[nofocus] suppressed' in l], crash_reports=reports,
        restarts=stdout.count('Restarting: '),
        load_median=load and round(load[len(load) // 2], 1), load_max=load and round(load[-1], 1),
        other_games_median=game_run.others and sorted(game_run.others)[len(game_run.others) // 2],
        input_lists={g: str(v) for g, v in inputs.items() if v},
        libraries={n: hashlib.sha256((stage / 'bin' / n).read_bytes()).hexdigest()[:16]
                   for n in ('shaderapidx9.dylib', 'libtogl.dylib')},
        loaded=re.findall(r'Loaded program cache file ".{1,40}?", total.{1,80}?linked: \d+', both),
        warnings=sorted(set(re.findall(
            r'(?:GL background preload failed|Could not link|Invalid shader linkage|auto-configuration has been'
            r'|out-of-date shader cache|GL error 0x[1-9a-f]|Could not load program cache file).*', both)))[:20],
        pairs_really_drawn=len(real), lists=lists)
    (game_run.out / 'result.json').write_text(json.dumps(result, indent=1))
    brief = {k: result[k] for k in ('label', 'exit', 'seconds', 'failed', 'game_frontmost', 'visible_windows',
                                    'suppressed', 'crash_reports', 'load_median', 'other_games_median')}
    print(json.dumps(brief))
    for game in GAMES:
        for entry in lists[game]:
            print(game, json.dumps(entry))


def main():
    argv = sys.argv[1:]
    if len(argv) >= 4 and argv[1] == 'prepare':
        libs = [Path(argv[i + 1]) for i, a in enumerate(argv) if a == '--lib']
        prepare(Path(argv[0]).resolve(), argv[2], Path(argv[3]), libs)
    elif len(argv) >= 6 and argv[1] == 'run':
        lane = Path(argv[0]).resolve()
        bshift = Path(argv[argv.index('--bshift-list') + 1]) if '--bshift-list' in argv else None
        port = 29100 + 2 * (int(hashlib.sha1(argv[3].encode()).hexdigest(), 16) % 200)
        run(lane, argv[2], argv[3], argv[4], Path(argv[5]), bshift, port)
    else:
        sys.exit(__doc__)


if __name__ == '__main__':
    main()
