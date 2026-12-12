#!/usr/bin/env python3
"""Integration 30: the default renderer (OpenGL): menu, map, quit with every GL call checked, and the
user shader list through an interrupted preload (integration 26's run).

usage: userlist_run.py <int30-dir> <play-test copy> [--map NAME] [--after SECONDS]
One background game through playtest/nofocus/launch.sh in a private stage cloned from
<int30-dir>/mac-game/game, seeded with the copy's glshaders.cfg and saved settings (ScreenWindowed 1).
lldb loads int23/gltrace_hook.cpp at the first ToGL present. The map is requested <after> seconds
after the menu is up, runs, and the game quits. The user list is compared as it went in with what
the map load and the quit wrote (lanes' rules: no row dropped; a state stays or becomes the state
of a real draw; a row without a state stays so or gains a real draw's or a factory row's state).
Results go to <int30-dir>/evidence/userlist-<map>/.
"""
import argparse
import collections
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
INT23 = HERE.parent / 'int23'
sys.path.insert(0, str(INT23))
sys.dont_write_bytecode = True
import probe  # noqa: E402
import identity  # noqa: E402  (private i30 bundle identifier)

FIELDS = ('vs', 'ps', 'vs_static', 'ps_static', 'vs_dynamic', 'ps_dynamic')
# A GL_DRAW_STATE line holds: vs, static, dynamic, ps, static, dynamic, then the state.
TRACE = re.compile(r'GL_DRAW_STATE t=\S+ n=\d+ preloaded=\d (\S+) (-?\d+) (-?\d+) (\S+) (-?\d+) (-?\d+) '
                   r'\| ([0-9a-f]+(?: [0-9a-f]+)*) \|')


def rows_of(path):
    rows = []
    for match in re.finditer(r'"\d+"\s*\{(.*?)\}', Path(path).read_text(errors='replace'), re.S):
        row = dict(re.findall(r'"([^"]+)"\s+"([^"]*)"', match.group(1)))
        rows.append((tuple(row[f] for f in FIELDS), row.get('draw')))
    return rows


def real_draws(text):
    found = {}
    count = 0
    for m in TRACE.finditer(text):
        count += 1
        found.setdefault((m[1], m[4], m[2], m[5], m[3], m[6]), m[7])
    return found, len(re.findall(r'GL_DRAW_STATE t=', text)) - count


def check_list(factory, before, after, real):
    old = dict(rows_of(before))
    rows = rows_of(after)
    new = dict(rows)
    states, blank = collections.Counter(), collections.Counter()
    for key, state in old.items():
        if key not in new:
            (states if state else blank)['row dropped'] += 1
            continue
        got = new[key]
        if state:
            states['unchanged' if got == state else 'real draw' if got and got == real.get(key)
                   else 'lost' if not got else 'OTHER'] += 1
        else:
            blank['no state' if not got else 'real draw' if got == real.get(key)
                  else 'factory state' if got in factory.get(key, ()) else 'OTHER'] += 1
    return dict(rows_in=len(old), rows_out=len(rows), input_rows_missing=sum(k not in new for k in old),
                input_states=sum(bool(s) for s in old.values()),
                rows_with_state_out=sum(bool(s) for s in new.values()),
                states=dict(states), rows_without_state=dict(blank))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('root', type=Path)
    parser.add_argument('user', type=Path)
    parser.add_argument('--map', default='bm_c2a5a')
    parser.add_argument('--after', type=int, default=20)
    parser.add_argument('--port', type=int, default=28740)
    args = parser.parse_args()
    root = args.root.resolve()
    source = identity.source(root)
    stage = root / 's-userlist'
    if stage.exists():
        sys.exit('%s exists' % stage)
    probe.make_stage(source, stage)
    bms = stage / 'bms'
    (bms / 'glshaders.cfg').unlink(missing_ok=True)
    shutil.copyfile(args.user / 'glshaders.cfg', bms / 'glshaders.cfg')
    # Without saved video settings the engine auto-configures and disregards the user list.
    for name in ('config.cfg', 'videoconfig_mac.cfg'):
        text = (args.user / 'cfg' / name).read_text(errors='surrogateescape')
        if 'cl_cloud_settings' in text:
            sys.exit('%s sets cl_cloud_settings' % name)
        if name.startswith('video'):
            text = re.sub(r'("ScreenWindowed"\s+)"\d"', r'\g<1>"1"', text)
        target = bms / 'cfg' / name
        target.unlink(missing_ok=True)
        target.write_text(text, errors='surrogateescape')
    out = root / 'evidence' / ('userlist-%s' % args.map)
    out.mkdir(parents=True)
    scratch = root / 'tmp'
    scratch.mkdir(exist_ok=True)
    library = scratch / 'gltrace_hook.dylib'
    subprocess.run(['clang++', '-std=c++17', '-dynamiclib', '-arch', 'arm64', '-O1', '-DOSX',
                    '-I%s' % (HERE.parents[4] / 'public'), str(INT23 / 'gltrace_hook.cpp'), '-framework', 'OpenGL',
                    '-o', str(library)], check=True)
    subprocess.run(['codesign', '--force', '--sign', '-', str(library)], check=True, capture_output=True)
    shutil.copy2(bms / 'glshaders.cfg', out / 'glshaders-before.cfg')
    (bms / 'console.log').unlink(missing_ok=True)
    poll = bms / 'cfg/i30_poll.cfg'
    poll.write_text('i30_poll\n')
    (bms / 'cfg/i30_boot.cfg').write_text('\n'.join([
        'alias int23_hook ""',
        'alias i30_poll "wait 30; exec i30_poll"',
        'alias i30_map "echo I30_MAP_REQUEST; alias int23_hook i30_arrived; map %s"' % args.map,
        'alias i30_arrived "alias int23_hook echo; gameui_hide; hideconsole; wait 900; i30_end"',
        'alias i30_end "echo I30_MAP_RAN; status; getpos; jpeg i30_map 90; wait 60; i30_poll"',
        'echo I30_BOOT', 'i30_poll']) + '\n')
    command = [str(probe.LAUNCH), str(stage), '-port', str(args.port), '+clientport', str(args.port + 1),
               '+engine_no_focus_sleep', '0', '+con_timestamp', '1', '+exec', 'i30_boot',
               '-gl_trace_shader_links', '-gl_trace_draw_states']
    (out / 'command.json').write_text(json.dumps(command, indent=1))

    def send(line):
        fresh = poll.with_suffix('.tmp')
        fresh.write_text(line + '\n')
        fresh.replace(poll)

    def console():
        log = bms / 'console.log'
        return log.read_text(errors='replace') if log.is_file() else ''

    with open(out / 'stdout.log', 'wb') as stream, open(out / 'frontwatch.log', 'w') as front:
        watcher = subprocess.Popen([str(root / 'tools/frontpid'), '2400'], stdout=front)
        started = time.time()
        game = subprocess.Popen(command, stdout=stream, stderr=subprocess.STDOUT, start_new_session=True,
                                env=dict(os.environ, TMPDIR=str(scratch)))
        booted = requested = ran = asked = draws_at_request = None
        installed_before_request = False
        load = []
        try:
            # Attach only to the game started here, once the launcher script has become it.
            for _ in range(200):
                comm = subprocess.run(['ps', '-o', 'comm=', '-p', str(game.pid)], capture_output=True,
                                      text=True).stdout
                if comm.strip().endswith('bms_osx'):
                    break
                time.sleep(0.05)
            script = out / 'lldb.cmds'
            script.write_text('\n'.join([
                'settings set target.process.stop-on-exec false',
                'settings set target.preload-symbols false',
                # The debug info is in the build's object files, slow to read on a busy external drive.
                'settings set symbols.load-on-demand true',
                'process attach --pid %d' % game.pid,
                'process handle SIGUSR1 SIGUSR2 SIGPIPE SIGXFSZ -n false -p true -s false',
                'breakpoint set -o true -s libtogl.dylib -n GLMContext::Present',
                'continue',
                'expr -- (void *)dlopen("%s", 2)' % library,
                'expr -- ((int (*)(void *))dlsym((void *)-2, "r9_gltrace_install"))(*(void **)&gGL)',
                'process detach', 'quit']) + '\n')
            with open(out / 'lldb.log', 'wb') as log:
                subprocess.run(['lldb', '--no-lldbinit', '--batch', '-s', str(script)], stdout=log,
                               stderr=subprocess.STDOUT, timeout=900)
            while game.poll() is None:
                now = time.time()
                text = console()
                printed = (out / 'stdout.log').read_text(errors='replace')
                if booted is None and 'I30_BOOT' in text:
                    booted = now
                if requested is None and booted and now - booted >= args.after:
                    installed_before_request = 'R9_GLTRACE installed' in printed
                    draws_at_request = printed.count('GL_PRELOAD_DRAW ')
                    send('i30_map')
                    requested = now
                if requested and ran is None and 'I30_MAP_REQUEST' in text:
                    # The game stopped polling when it ran i30_map; i30_end starts it again.
                    send('i30_poll')
                    ran = False
                if ran is False and 'I30_MAP_RAN' in text:
                    ran = now
                    # The list as the map load saved it, before the quit writes it again.
                    shutil.copy2(bms / 'glshaders.cfg', out / 'glshaders-mid.cfg')
                if asked is None and ((ran and now - ran > 10) or now - started > 1500):
                    send('echo I30_QUIT; quit')
                    asked = now
                if asked and now - asked > 300:
                    os.killpg(game.pid, signal.SIGKILL)
                    break
                load.append(os.getloadavg()[0])
                time.sleep(1)
            status = game.wait()
        finally:
            for process in (game, watcher):
                if process.poll() is None:
                    process.kill()
                    process.wait()
    text = console()
    (out / 'console.log').write_text(text)
    shutil.copy2(bms / 'glshaders.cfg', out / 'glshaders-after.cfg')
    for jpg in (bms / 'screenshots').glob('i30_*.jpg'):
        shutil.copy2(jpg, out / jpg.name)
    stdout = (out / 'stdout.log').read_text(errors='replace')
    real, unparsed = real_draws(stdout)
    factory = collections.defaultdict(set)
    for key, state in rows_of(source / 'bms/glbaseshaders_osx.cfg'):
        if state:
            factory[key].add(state)
    lists = {name: check_list(factory, out / 'glshaders-before.cfg', out / ('glshaders-%s.cfg' % name), real)
             for name in ('mid', 'after') if (out / ('glshaders-%s.cfg' % name)).is_file()}
    load.sort()
    after_map = text.split('I30_MAP_RAN', 1)[-1] if 'I30_MAP_RAN' in text else ''
    result = dict(
        exit=status, seconds=round(time.time() - started, 1), map=args.map,
        map_requested_after_menu_seconds=requested and round(requested - booted, 1),
        draws_at_map_request=draws_at_request, warmup_draws_total=stdout.count('GL_PRELOAD_DRAW '),
        map_ran=bool(re.search(r'map\s*:\s*%s at:' % re.escape(args.map), after_map)),
        quit_ran='I30_QUIT' in text, installed=re.findall(r'R9_GLTRACE installed (\d+)', stdout),
        installed_before_map_request=installed_before_request,
        pending_at_install=re.findall(r'R9_GLTRACE pending at install (0x[0-9a-f]+)', stdout),
        gl_errors=len(re.findall(r'R9_GLTRACE error ', stdout)),
        renderer=sorted(set(re.findall(r'^Renderer: .*$', stdout, re.M))),
        gl_error_examples=re.findall(r'R9_GLTRACE error (.*)', stdout)[:20],
        call_counts=re.findall(r'R9_GLTRACE (?:end )?calls (\d+) errors (\d+)', stdout)[-1:],
        problems=sorted(set(re.findall(
            r'.*(?:GL background preload failed|Could not link|Invalid shader linkage|auto-configuration has been'
            r'|out-of-date shader cache|GL error 0x[1-9a-f]|GL_INVALID).*', stdout + text))),
        lists_loaded=sorted(set(re.findall(r'Loaded program cache file ".{1,40}?", total.{1,80}?linked: \d+',
                                           stdout + text))),
        pairs_really_drawn=len(real), unparsed_trace_lines=unparsed, lists=lists,
        suppressed=re.findall(r'.*\[nofocus\] suppressed.*', stdout),
        frontmost=[l for l in (out / 'frontwatch.log').read_text().splitlines()
                   if l.split()[1:2] == [str(game.pid)]],
        crash_reports=probe.crash_reports(started - 5, game.pid) if status else [],
        load_median=load and round(load[len(load) // 2], 1), load_max=load and round(load[-1], 1),
        identifier=probe.test_identifier(stage).decode())
    ok = (result['renderer'] == ['Renderer: OpenGL (default)'] and status == 0 and result['map_ran'] and result['quit_ran'] and installed_before_request
          and result['pending_at_install'] == ['0x0'] and not result['gl_errors'] and not result['problems']
          and set(lists) == {'mid', 'after'}
          and all(not l['input_rows_missing'] and not l['states'].get('lost') and not l['states'].get('OTHER')
                  and not l['rows_without_state'].get('OTHER') for l in lists.values())
          and not result['suppressed'] and not result['frontmost'] and not result['crash_reports'])
    result['passed'] = bool(ok)
    (out / 'result.json').write_text(json.dumps(result, indent=1))
    library.unlink()
    shutil.rmtree(stage)
    print(json.dumps(result, indent=1))
    sys.exit(0 if ok else 1)


if __name__ == '__main__':
    main()
