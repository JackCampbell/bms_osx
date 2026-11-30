#!/usr/bin/env python3
"""Integration 32: MSAA changed while the game runs (off -> 8x -> 4x -> 2x -> off), one background Metal game.

usage: msaa_switch.py <int32-dir> <staged game folder to clone (read)> <user bms folder (read)>
A private stage <int32-dir>/s-msaa gets the user's settings with MSAA off in a window. On bm_c1a0a it waits for the
startup pre-build, sets mat_antialias 8, loads bm_c1a2a, then sets 4, 2 and 0, waiting after each. tometal must queue
each sample count's shipped copies once (the pre-build loop starts again), build them without failures, pre-build
bm_c1a2a's list at 8x, and the game must quit cleanly. Skipped draws are counted per phase. Results:
<int32-dir>/evidence/msaa-switch/.
"""
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.dont_write_bytecode = True
sys.path[:0] = [str(HERE), str(HERE.parent / 'int23')]
import probe  # noqa: E402
import identity  # noqa: E402
import seed  # noqa: E402


def main():
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    root, source, user = (Path(a).resolve() for a in sys.argv[1:4])
    stage, out = root / 's-msaa', root / 'evidence/msaa-switch'
    seed.clone(source, stage)
    shutil.rmtree(stage / 'bms/save', ignore_errors=True)
    seed.user_data(stage, user, 'saved')
    bms = stage / 'bms'
    for name in ('videoconfig_mac.cfg', 'config.cfg'):
        path = bms / 'cfg' / name
        text = path.read_text(errors='surrogateescape')
        text = re.sub(r'("?(?:ScreenMSAA|mat_antialias)"?\s+)"\d+"', r'\g<1>"0"', text)
        path.write_text(text, errors='surrogateescape')
    probe.private_copy(bms / 'cfg/skill_manifest.cfg', 'msw_hook\n')
    # BMS runs skill_manifest.cfg (and so msw_hook) on every map load: each part disarms the hook at once.
    lines = ['con_timestamp 1', 'engine_no_focus_sleep 0', 'fps_max 90', 'alias msw_idle ""',
             # the 1x pre-build ends in the first wait (40 s at 90 fps), so the change starts the loop again;
             # the map loads 2 s after it, while the 8x copies are being built
             'alias msw_a "wait 3600; echo MSW_PHASE to8; mat_antialias 8; wait 180; msw_a2"',
             'alias msw_a2 "echo MSW_PHASE map8; alias msw_hook msw_second; map bm_c1a2a"',
             'alias msw_b "wait 3600; echo MSW_PHASE to4; mat_antialias 4; wait 2400; msw_c"',
             'alias msw_c "echo MSW_PHASE to2; mat_antialias 2; wait 2400; msw_d"',
             'alias msw_d "echo MSW_PHASE to0; mat_antialias 0; wait 900; echo MSW_DONE; quit"',
             'alias msw_first "alias msw_hook msw_idle; echo MSW_PHASE off; msw_a"',
             'alias msw_second "alias msw_hook msw_idle; msw_b"', 'alias msw_hook msw_first']
    (bms / 'cfg/msw.cfg').write_text('\n'.join(lines) + '\n')
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    shutil.copy2(bms / 'cfg/msw.cfg', out)
    cmd = [str(probe.LAUNCH), str(stage), '-gl_trace_frames', '+exec', 'msw', '+map', 'bm_c1a0a']
    with open(out / 'stdout.log', 'wb') as log:
        game = subprocess.Popen(cmd, stdout=log, stderr=subprocess.STDOUT, start_new_session=True,
                                env=dict(os.environ, BMS_STEAMSTUB='1'))
        try:
            code = game.wait(timeout=900)
        except subprocess.TimeoutExpired:
            game.kill()
            code = game.wait()
    console = (bms / 'console.log').read_text(errors='replace')
    (out / 'console.log').write_text(console)
    stdout = (out / 'stdout.log').read_text(errors='replace')
    phase, skips, seen = 'start', {}, []
    for line in stdout.splitlines():
        m = re.search(r'(?<!echo )MSW_PHASE (\w+)', line)
        if m and not line.startswith('alias'):
            phase = m[1]
            seen.append(phase)
        if line.startswith('GL_SKIPTARGETS '):
            for item in line.split()[2:]:
                target, _, draws = item.rsplit(':', 2)
                key = 'backbuffer' if target == 'backbuffer' else 'offscreen'
                total = skips.setdefault(phase, {}).setdefault(key, [0, 0])
                total[0] += 1
                total[1] += int(draws)
    both = console + stdout
    result = dict(
        exit=code, done='MSW_DONE' in console, phases=seen,
        resets=re.findall(r'IDirect3DDevice9::(?:Create|Reset): .*?MultisampleType: \d', stdout),
        queued=re.findall(r'pipeline pre-build: (\d+) shipped (\d+)x MSAA recipes queued', stdout),
        prebuilt=re.findall(r'pre-built (\d+) pipelines from the recipe lists \((\d+) failed', stdout),
        maps=re.findall(r'\[tometal\] (map .*)', stdout), skips=skips,
        failures=sorted(set(re.findall(r'.*tometal: pipeline .* failed.*', both)))[:10],
        suppressed=re.findall(r'.*\[nofocus\] suppressed.*', both), identifier=probe.test_identifier(stage).decode())
    (out / 'result.json').write_text(json.dumps(result, indent=1))
    print(json.dumps(result, indent=1))
    shutil.rmtree(stage)
    shutil.rmtree(seed.metal_cache(stage), ignore_errors=True)


if __name__ == '__main__':
    main()
