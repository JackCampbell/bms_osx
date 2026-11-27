#!/usr/bin/env python3
"""GL errors across the whole macOS shader warm-up (integration 18).

usage: glcheck.py <int18-dir> [--source GAME]
One background game through playtest/nofocus/launch.sh, in a private stage with an empty user
shader cache: a short stay on the menu, a map load (the bounded warm-up slice), back to the menu
until the factory list is done, then `quit`. As soon as ToGL is about to make its first warm-up
draw, lldb loads glcheck_hook.c, which reads glGetError before and after every warm-up draw.
Results go to <int18-dir>/evidence/glcheck/.
"""
import argparse
import json
import re
import subprocess
import sys
import time
from pathlib import Path

import probe

CFG = '''alias gl_idle ""
alias gl_hook gl_idle
alias gl_0 "gameui_activate; hideconsole; fps_max 60; echo GL_MENU_BEGIN; wait 180; gl_1"
alias gl_1 "alias gl_hook gl_map0; echo GL_MAP_REQUEST; map bm_c1a0a"
alias gl_map0 "alias gl_hook gl_idle; gameui_hide; wait 600; echo GL_IN_MAP; jpeg glcheck_map 90; wait 30; gl_map1"
alias gl_map1 "disconnect; wait 60; gameui_activate; hideconsole; echo GL_MENU_AGAIN; wait 5400; gl_2"
alias gl_2 "echo GL_DONE; jpeg glcheck_menu 90; wait 30; quit"
// probe.make_stage runs int18_hook after the skill manifest on every map load.
alias int18_hook gl_hook
gl_0
'''


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('root', type=Path)
    parser.add_argument('--source', type=Path)
    args = parser.parse_args()
    root = args.root.resolve()
    stage = root / 'stage-gl'
    probe.make_stage(args.source or root / 'mac-game/game', stage)
    out = root / 'evidence/glcheck'
    out.mkdir(parents=True)
    library = out / 'glcheck_hook.dylib'
    subprocess.run(['clang', '-dynamiclib', '-arch', 'arm64', '-O1',
                    str(probe.HERE / 'glcheck_hook.c'), '-framework', 'OpenGL', '-o', str(library)], check=True)
    subprocess.run(['codesign', '--force', '--sign', '-', str(library)], check=True, capture_output=True)
    bms = stage / 'bms'
    for name in ('console.log', 'glshaders.cfg'):
        (bms / name).unlink(missing_ok=True)
    (bms / 'cfg/int18_gl.cfg').write_text(CFG)
    command = [str(probe.LAUNCH), str(stage), '-port', '28720', '+clientport', '28721', '-console', '-hideconsole',
               '-gl_trace_shader_links', '+engine_no_focus_sleep', '0', '+mat_queue_mode', '2',
               '+exec', 'int18_gl']
    (out / 'command.json').write_text(json.dumps(command, indent=1))
    watcher = None
    with open(out / 'stdout.log', 'wb') as stream, open(out / 'frontwatch.log', 'w') as front:
        watcher = subprocess.Popen([str(probe.LAUNCH.with_name('frontwatch')), '700'], stdout=front)
        game = subprocess.Popen(command, stdout=stream, stderr=subprocess.STDOUT)
        try:
            # Attach only to the game started here, once the launcher script has become it.
            for _ in range(200):
                comm = subprocess.run(['ps', '-o', 'comm=', '-p', str(game.pid)], capture_output=True, text=True).stdout
                if comm.strip().endswith('bms_osx'):
                    break
                time.sleep(0.05)
            script = out / 'lldb.cmds'
            script.write_text('\n'.join([
                'settings set target.process.stop-on-exec false',
                'settings set target.preload-symbols false',
                'process attach --pid %d' % game.pid,
                'process handle SIGUSR1 SIGUSR2 SIGPIPE SIGXFSZ -n false -p true -s false',
                'breakpoint set -o true -s libtogl.dylib -n GLMContext::DrawPreloadedShaderPair',
                'continue',
                'expr -- (void *)dlopen("%s", 2)' % library,
                'expr -- ((int (*)(void *))dlsym((void *)-2, "r9_glcheck_install"))(*(void **)&gGL)',
                'process detach', 'quit']) + '\n')
            with open(out / 'lldb.log', 'wb') as log:
                subprocess.run(['lldb', '--no-lldbinit', '--batch', '-s', str(script)], stdout=log,
                               stderr=subprocess.STDOUT, timeout=180)
            status = game.wait(timeout=500)
        finally:
            for process in (game, watcher):
                if process.poll() is None:
                    process.kill()
                    process.wait()
    # While lldb was attached the game was its child; take the exit status from the engine's log.
    console = (bms / 'console.log').read_text(errors='replace')
    (out / 'console.log').write_text(console)
    for jpg in (bms / 'screenshots').glob('glcheck_*.jpg'):
        (out / jpg.name).write_bytes(jpg.read_bytes())
    stdout = (out / 'stdout.log').read_text(errors='replace')
    text = stdout + console
    draws = [(int(m[1]), int(m[2], 16)) for m in re.finditer(r'R9_GLCHECK draw (\d+) error 0x([0-9a-f]+)', stdout)]
    result = dict(
        exit=status,
        installed=re.findall(r'R9_GLCHECK installed (\d+)', stdout),
        checked_draws=len(draws), draws_with_error=sum(1 for _, error in draws if error),
        pending_before=re.findall(r'R9_GLCHECK pending.*', stdout),
        after_restore=re.findall(r'R9_GLCHECK restore.*', stdout),
        traced_preload_draws=len(re.findall(r'GL_PRELOAD_DRAW ', stdout)),
        traced_not_drawn=len(re.findall(r'GL_PRELOAD_DRAW [\d.]+ 0 ', stdout)),
        factory_finished='Loaded program cache file "glbaseshaders_osx.cfg"' in text,
        factory_lines=sorted(set(re.findall(r'.*glbaseshaders_osx\.cfg.*', text))),
        link_failures=re.findall(r'Could not link OpenGL shaders.*', text),
        gl_error_lines=sorted(set(re.findall(r'.*(?:GL ERROR|GL Error|GL_INVALID).*', text))),
        done=bool(re.search(r'GL_DONE', console)),
        suppressed=re.findall(r'.*\[nofocus\] suppressed.*', stdout),
        frontmost=[l for l in (out / 'frontwatch.log').read_text().splitlines()
                   if re.search(r'bms_osx|black mesa', l, re.I)])
    (out / 'result.json').write_text(json.dumps(result, indent=1))
    print(json.dumps(result, indent=1))
    ok = (result['installed'] == ['3'] and draws and not result['draws_with_error'] and result['factory_finished']
          and not result['link_failures'] and result['done'] and not result['suppressed'] and not result['frontmost'])
    sys.exit(0 if ok else 1)


if __name__ == '__main__':
    main()
