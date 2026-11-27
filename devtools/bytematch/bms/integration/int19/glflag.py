#!/usr/bin/env python3
"""Is a GL error flag raised by ordinary gameplay rendering? (control for glcheck.py)

usage: glflag.py <int19-dir> <label> <source GAME> [map]
One background game through playtest/nofocus/launch.sh in a private stage. After the map has
rendered for a while, lldb stops it in SDL_GL_SwapWindow on the thread that owns the GL context,
reads glGetError, lets 300 more frames pass and reads it again, then detaches. Works with any
build, so integration 18 can be compared. Results go to <int19-dir>/evidence/glflag-<label>/.
"""
import json
import re
import subprocess
import sys
import time
from pathlib import Path

import probe

CFG = '''alias int19_hook gf_0
alias gf_0 "alias int19_hook gf_idle; gameui_hide; wait 600; echo GF_READY; wait 2400; gf_1"
alias gf_1 "echo GF_DONE; wait 30; quit"
alias gf_idle ""
'''


def main():
    root, label, source = Path(sys.argv[1]).resolve(), sys.argv[2], Path(sys.argv[3])
    mapname = sys.argv[4] if len(sys.argv) > 4 else 'bm_c1a0a'
    stage = root / ('stage-flag-%s' % label)
    probe.make_stage(source, stage)
    out = root / 'evidence' / ('glflag-%s' % label)
    out.mkdir(parents=True)
    bms = stage / 'bms'
    for name in ('console.log', 'glshaders.cfg'):
        (bms / name).unlink(missing_ok=True)
    (bms / 'cfg/int19_flag.cfg').write_text(CFG)
    server = ['+sv_lan', '1', '+maxplayers', '8'] if mapname.startswith('dm_') else []
    command = [str(probe.LAUNCH), str(stage), '-port', '28730', '+clientport', '28731', '+engine_no_focus_sleep', '0',
               '+mat_queue_mode', '2', '+fps_max', '60', '+exec', 'int19_flag'] + server + ['+map', mapname]
    (out / 'command.json').write_text(json.dumps(command, indent=1))
    read = 'expr -- (unsigned int)glGetError()'
    with open(out / 'stdout.log', 'wb') as stream, open(out / 'frontwatch.log', 'w') as front:
        watcher = subprocess.Popen([str(probe.LAUNCH.with_name('frontwatch')), '400'], stdout=front)
        game = subprocess.Popen(command, stdout=stream, stderr=subprocess.STDOUT)
        try:
            deadline = time.time() + 300
            log = bms / 'console.log'
            while not (log.exists() and 'GF_READY' in log.read_text(errors='replace')):
                if time.time() > deadline or game.poll() is not None:
                    sys.exit('the map never became ready')
                time.sleep(0.5)
            script = out / 'lldb.cmds'
            script.write_text('\n'.join([
                'settings set target.process.stop-on-exec false',
                'settings set target.preload-symbols false',
                'process attach --pid %d' % game.pid,
                'process handle SIGUSR1 SIGUSR2 SIGPIPE SIGXFSZ -n false -p true -s false',
                'breakpoint set -n SDL_GL_SwapWindow', 'continue', read,
                # the flag is now clear: what do the next 300 frames raise?
                'breakpoint modify -i 300 1', 'continue', read,
                'breakpoint delete -f', 'process detach', 'quit']) + '\n')
            with open(out / 'lldb.log', 'wb') as lldb_log:
                subprocess.run(['lldb', '--no-lldbinit', '--batch', '-s', str(script)], stdout=lldb_log,
                               stderr=subprocess.STDOUT, timeout=180)
            game.wait(timeout=200)
        finally:
            for process in (game, watcher):
                if process.poll() is None:
                    process.kill()
                    process.wait()
    text = (out / 'lldb.log').read_text(errors='replace')
    console = (bms / 'console.log').read_text(errors='replace')
    (out / 'console.log').write_text(console)
    stdout = (out / 'stdout.log').read_text(errors='replace')
    flags = [int(v) for v in re.findall(r'\(unsigned int\) \$\d+ = (\d+)', text)]
    result = dict(label=label, source=str(source), map=mapname, flag_after_load=flags[:1],
                  flag_after_next_300_frames=flags[1:2], done='GF_DONE' in console,
                  suppressed=re.findall(r'.*\[nofocus\] suppressed.*', stdout),
                  frontmost=[l for l in (out / 'frontwatch.log').read_text().splitlines()
                             if re.search(r'bms_osx|black mesa', l, re.I)])
    (out / 'result.json').write_text(json.dumps(result, indent=1))
    print(json.dumps(result))
    sys.exit(0 if len(flags) == 2 and result['done'] else 1)


if __name__ == '__main__':
    main()
