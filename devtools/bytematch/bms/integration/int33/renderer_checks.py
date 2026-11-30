#!/usr/bin/env python3
"""Integration 33: choosing the renderer on the staged game, one background game per step.

usage: renderer_checks.py <int33-dir> <user bms folder (read)> <step> [...]
Steps run in order in one private stage, <int33-dir>/s-renderer, cloned from the staged game (identity.source) and
seeded with the user folder's shader list and settings (ScreenWindowed 1; the boot cfg sets a 1920x1200 window):
  ui-view      the Video options page as the game serves it (only a hook that opens it): screenshot
  ui-select    the same page with the test timer of metal/renderer_ui_hook.py: it logs the Renderer
               row, sets Metal through the page's own setValue + flushPendingChanges (Apply)
  saved-metal  no flag: menu, bm_c2a5a, quit; must run Metal from the saved setting
  flag-gl      -gl over the saved Metal: menu, bm_c2a5a, quit; the saved setting must stay
  no-module    shaderapimetal.dylib removed from this stage: falls back to OpenGL; put back after
Games run through playtest/nofocus/launch.sh only. The cfg polls cfg/i33_poll.cfg, through which
this script sends each command. Results go to <int33-dir>/evidence/renderer/<step>/.
"""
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

HERE = Path(__file__).resolve().parent
sys.dont_write_bytecode = True
sys.path[:0] = [str(HERE), str(HERE.parent / 'int23')]
import probe  # noqa: E402
import identity  # noqa: E402  (private i33 bundle identifier)

UI_HOOK = HERE.parents[1] / 'macos/metal/renderer_ui_hook.py'
MODULES = r'/bin/(libtogl|shaderapidx9|shaderapimetal|libtometal)\.dylib$'
# For the ui-select screenshot: scroll the page's list to the Renderer row after the hook's Apply.
APPLY_ANCHOR = '    function applyChanges() { videoOptions.flushPendingChanges(); }\n'
# It tries again until the row exists: on a busy drive the page's rows can arrive after the first try.
SCROLL = ('    Timer { id: i33Scroll; interval: 4000; running: true; repeat: true; onTriggered: { '
          'function find(o) { if (o.positionViewAtIndex) return o; for (var i = 0; i < o.children.length; i++) '
          '{ var r = find(o.children[i]); if (r) return r; } return null; } var l = find(videoOptions); '
          'for (var i = 0; l && i < l.count; i++) if (l.model.get(i).key === "video_renderer" + "_mac") '
          '{ l.positionViewAtIndex(i, ListView.Center); l.currentIndex = i; '
          'console.log("M7TEST scrolled to row " + i + " of " + l.count); i33Scroll.stop(); } } }\n')


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()[:16] if path.is_file() else None


def rows(path):
    found = {}
    for match in re.finditer(r'"\d+"\s*\{(.*?)\}', path.read_text(errors='replace'), re.S):
        row = dict(re.findall(r'"([^"]+)"\s+"([^"]*)"', match.group(1)))
        draw = row.pop('draw', None)
        found[tuple(sorted(row.items()))] = draw
    return found


def seed(stage, user):
    bms = stage / 'bms'
    (bms / 'glshaders.cfg').unlink(missing_ok=True)
    shutil.copyfile(user / 'glshaders.cfg', bms / 'glshaders.cfg')
    for name in ('config.cfg', 'videoconfig_mac.cfg'):
        text = (user / 'cfg' / name).read_text(errors='surrogateescape')
        if 'cl_cloud_settings' in text:
            sys.exit('%s sets cl_cloud_settings' % name)
        if name.startswith('video'):
            text = re.sub(r'("ScreenWindowed"\s+)"\d"', r'\g<1>"1"', text)
        target = bms / 'cfg' / name
        target.unlink(missing_ok=True)
        target.write_text(text, errors='surrogateescape')


# Each phase: (console marker or None, seconds to wait after it, command to send, marker it ends with).
def menu_phase():
    return ('I33_BOOT', 25, 'gameui_activate; hideconsole; wait 100; jpeg i33_menu 90; wait 60; echo I33_MENU_SHOT',
            'I33_MENU_SHOT')


def map_phases():
    return [('I33_MENU_SHOT', 2, 'alias int23_hook i33_arrived; map bm_c2a5a', 'I33_MAP_RAN')]


QUIT = 'echo I33_QUIT; quit'

STEPS = {
    'ui-view': dict(hook='view', phases=[
        ('M7TEST opening the Video page', 12, 'hideconsole; wait 60; jpeg i33_video_page 95; wait 60; echo I33_PAGE_SHOT',
         'I33_PAGE_SHOT')]),
    # Keyed on the Apply, not on the page scrolling to the row: on a loaded machine main.qml's hook can see the page
    # as the current route before Apply closes it, and then no second page ever scrolls (integration 31's first try).
    'ui-select': dict(hook='select', phases=[
        ('M7TEST applied', 30, 'hideconsole; wait 60; jpeg i33_video_applied 95; wait 60; echo I33_PAGE_SHOT',
         'I33_PAGE_SHOT')]),
    'saved-metal': dict(phases=[menu_phase()] + map_phases()),
    'flag-gl': dict(args=['-gl'], phases=[menu_phase()] + map_phases()),
    'no-module': dict(remove='bin/shaderapimetal.dylib', phases=[menu_phase()] + map_phases()),
}


def set_hook(stage, kind):
    custom = stage / 'bms/custom/m7test'
    shutil.rmtree(custom, ignore_errors=True)
    if not kind:
        return
    subprocess.run([sys.executable, '-I', str(UI_HOOK), str(stage), '1' if kind == 'select' else 'none'], check=True)
    page = custom / 'ui/themes/default/routeview-video.qml'
    if kind == 'view':      # open the page, but let the game serve it from its own files
        page.unlink()
        return
    text = page.read_text()
    assert text.count(APPLY_ANCHOR) == 1
    page.write_text(text.replace(APPLY_ANCHOR, APPLY_ANCHOR + SCROLL))


def run(root, stage, name, port):
    spec = STEPS[name]
    bms = stage / 'bms'
    out = root / 'evidence/renderer' / name
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    set_hook(stage, spec.get('hook'))
    removed = stage / spec['remove'] if 'remove' in spec else None
    if removed:
        removed.rename(root / ('tmp/' + removed.name))
    saved = bms / 'cfg/renderer_mac.cfg'
    pending = bms / 'cfg/renderer_mac.pending'
    before = dict(saved=saved.read_text().splitlines()[0] if saved.is_file() else None,
                  videoconfig=sha(bms / 'cfg/videoconfig_mac.cfg'), glshaders=sha(bms / 'glshaders.cfg'))
    shutil.copy2(bms / 'glshaders.cfg', out / 'glshaders-before.cfg')
    shutil.rmtree(bms / 'screenshots', ignore_errors=True)
    (bms / 'console.log').unlink(missing_ok=True)
    poll = bms / 'cfg/i33_poll.cfg'
    poll.write_text('i33_poll\n')
    (bms / 'cfg/i33_boot.cfg').write_text('\n'.join([
        'mat_setvideomode 1920 1200 1 0',   # the player's window size (launch.sh's -w 1280 -h 720 come first)
        'alias int23_hook ""',
        'alias i33_poll "wait 30; exec i33_poll"',
        'alias i33_arrived "alias int23_hook echo; gameui_hide; hideconsole; wait 900; i33_end"',
        'alias i33_end "status; getpos; jpeg i33_map 90; wait 60; echo I33_MAP_RAN; i33_poll"',
        'echo I33_BOOT', 'i33_poll']) + '\n')
    command = [str(probe.LAUNCH), str(stage), '-port', str(port), '+clientport', str(port + 1),
               '+engine_no_focus_sleep', '0', '+con_timestamp', '1', '+exec', 'i33_boot'] + spec.get('args', [])
    (out / 'command.json').write_text(json.dumps(command, indent=1))

    def send(line):
        fresh = poll.with_suffix('.tmp')
        fresh.write_text(line + '\n')
        fresh.replace(poll)

    def console():
        log = bms / 'console.log'
        return log.read_text(errors='replace') if log.is_file() else ''

    scratch = root / 'tmp'
    libraries, load = set(), []
    phases = list(spec['phases'])
    status = None
    with open(out / 'stdout.log', 'wb') as stream, open(out / 'frontwatch.log', 'w') as front:
        watcher = subprocess.Popen([str(root / 'tools/frontpid'), '1900'], stdout=front)
        started = time.time()
        game = subprocess.Popen(command, stdout=stream, stderr=subprocess.STDOUT, start_new_session=True,
                                env=dict(os.environ, TMPDIR=str(scratch), BMS_STEAMSTUB='1'))
        try:
            seen = sent = done = quitting = None
            number = 0
            heard, changed, sampled = '', time.time(), False
            while game.poll() is None:
                now = time.time()
                text = console() + (out / 'stdout.log').read_text(errors='replace')
                if text != heard:
                    heard, changed = text, now
                elif phases and 'I33_BOOT' in text and now - changed > 120 and not sampled:
                    # Two silent minutes in a phase: record what the threads are doing.
                    sampled = True
                    subprocess.run(['sample', str(game.pid), '3', '-mayDie', '-file', str(out / 'stall-sample.txt')],
                                   capture_output=True)
                if phases:
                    marker, delay, command_line, end = phases[0]
                    if seen is None and marker in text:
                        seen = now
                    if sent is None and seen and now - seen >= delay:
                        number += 1
                        send('echo I33_CMD%d; %s; i33_poll' % (number, command_line)
                             if 'map ' not in command_line else 'echo I33_CMD%d; %s' % (number, command_line))
                        sent = now
                    elif sent and done is None and 'I33_CMD%d' % number in text:
                        # Taken: poll again instead of repeating it.
                        send('i33_poll')
                        done = True
                    if done and end in text:
                        files = subprocess.run(['lsof', '-p', str(game.pid), '-Fn'], capture_output=True,
                                               text=True).stdout
                        libraries.update(m for line in files.splitlines() for m in re.findall(MODULES, line))
                        phases.pop(0)
                        seen = sent = done = None
                elif quitting is None:
                    send(QUIT)
                    quitting = now
                if now - started > 1800 or (quitting and now - quitting > 90):
                    os.killpg(game.pid, signal.SIGKILL)
                    status = 'timeout'
                    break
                load.append(os.getloadavg()[0])
                # Replace a taken command before its own waits end, or the poll would run it again.
                time.sleep(0.2)
            code = game.wait()
            status = status or code
        finally:
            for process in (game, watcher):
                if process.poll() is None:
                    process.kill()
                    process.wait()
            if removed:
                (root / ('tmp/' + removed.name)).rename(removed)
            set_hook(stage, None)
    text = console()
    (out / 'console.log').write_text(text)
    stdout = (out / 'stdout.log').read_text(errors='replace')
    both = stdout + text
    for jpg in (bms / 'screenshots').glob('i33_*.jpg'):
        shutil.copy2(jpg, out / jpg.name)
    shutil.copy2(bms / 'glshaders.cfg', out / 'glshaders-after.cfg')
    old, new = rows(out / 'glshaders-before.cfg'), rows(out / 'glshaders-after.cfg')
    after = dict(saved=saved.read_text().splitlines()[0] if saved.is_file() else None,
                 videoconfig=sha(bms / 'cfg/videoconfig_mac.cfg'), glshaders=sha(bms / 'glshaders.cfg'))
    metal = name == 'saved-metal'
    expected_line = {'ui-view': 'Renderer: OpenGL (default)', 'ui-select': 'Renderer: OpenGL (default)',
                     'saved-metal': 'Renderer: Metal (saved setting)', 'flag-gl': 'Renderer: OpenGL (-gl)',
                     'no-module': 'Renderer: OpenGL (fallback)'}[name]
    lines = sorted(set(re.findall(r'^Renderer(?:: | set ).*$', both, re.M)))
    result = dict(
        step=name, exit=status, seconds=round(time.time() - started, 1), renderer_lines=lines,
        expected=expected_line, libraries=sorted(libraries), saved_before=before['saved'],
        saved_after=after['saved'], pending_left=pending.exists(),
        videoconfig_unchanged=before['videoconfig'] == after['videoconfig'],
        glshaders_unchanged=before['glshaders'] == after['glshaders'], list_rows_in=len(old),
        list_rows_out=len(new), list_rows_lost=sum(k not in new for k in old),
        list_states_lost=sum(bool(v) and not new.get(k) for k, v in old.items() if k in new),
        phases_left=len(phases), quit_ran='I33_QUIT' in text,
        map_ran=bool(re.search(r'map\s*:\s*bm_c2a5a at:', text)),
        shots=sorted(f.name for f in out.glob('*.jpg')),
        ui=re.findall(r'M7TEST.*|Video options:.*', both),
        tometal=sorted(set(re.findall(r'^.*\[tometal\].*$', both, re.M)))[:60],
        prebuild=sorted(set(re.findall(r'\[tometal\] (pre-built .*|pipeline recipes: .*)', both))),
        shaders=re.findall(r'\[tometal\] (\d+ shaders created \([^)]*\))', stdout)[-1:],
        gl_renderer=sorted(set(re.findall(r'^.*GL_RENDERER.*$', both, re.M)))[:4],
        video_modes=sorted(set(re.findall(r'Changing resolutions from .*|IDirect3DDevice9::Reset: .*|'
                                          r'MSAA: \d+ samples requested, \d+ in use', both))),
        problems=sorted({l for l in re.findall(
            r'.*(?:map load failed(?!: background)|GL_INVALID|GL error 0x[1-9a-f]|Could not link|Invalid shader linkage'
            r'|auto-configuration has been|out-of-date shader cache|Could not save the renderer|failed assertion'
            r'|shader library .* unusable|\[tometal\].*(?:fail|error)).*', both, re.I)
            if not identity.zero_failures_only(l)}),
        suppressed=re.findall(r'.*\[nofocus\] suppressed.*', stdout),
        frontmost=[l for l in (out / 'frontwatch.log').read_text().splitlines()
                   if l.split()[1:2] == [str(game.pid)]],
        crash_reports=probe.crash_reports(started - 5, game.pid) if status != 0 else [],
        load_median=load and round(sorted(load)[len(load) // 2], 1), load_max=load and round(max(load), 1),
        identifier=probe.test_identifier(stage).decode())
    ok = (status == 0 and not phases and result['quit_ran'] and expected_line in lines
          and not result['suppressed'] and not result['frontmost'] and not result['crash_reports']
          and not result['pending_left'] and not result['list_rows_lost'] and not result['list_states_lost'])
    if name == 'ui-select':
        ok = ok and result['saved_after'] == 'renderer metal' and any('mat_renderer_mac now 1' in l
                                                                      for l in result['ui'])
    if name in ('saved-metal', 'flag-gl', 'no-module'):
        # launcher.dylib links libtogl, so that library is loaded under either renderer.
        ok = (ok and result['map_ran'] and result['saved_after'] == result['saved_before'] == 'renderer metal'
              and libraries - {'libtogl'} == ({'shaderapimetal', 'libtometal'} if metal else {'shaderapidx9'}))
    if metal:
        ok = ok and result['glshaders_unchanged']
    result['passed'] = bool(ok)
    (out / 'result.json').write_text(json.dumps(result, indent=1))
    print(json.dumps({k: v for k, v in result.items() if k != 'tometal'}, indent=1), flush=True)
    return result['passed']


def main():
    if len(sys.argv) < 4 or any(s not in STEPS for s in sys.argv[3:]):
        sys.exit(__doc__)
    root, user = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve()
    stage = root / 's-renderer'
    (root / 'tmp').mkdir(exist_ok=True)
    if not stage.exists():
        probe.make_stage(identity.source(root), stage)
        seed(stage, user)
    passed = [run(root, stage, name, 28950 + 2 * k) for k, name in enumerate(sys.argv[3:])]
    print('passed %d / %d' % (sum(passed), len(passed)))
    sys.exit(0 if all(passed) else 1)


if __name__ == '__main__':
    main()
