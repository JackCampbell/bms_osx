#!/usr/bin/env python3
"""Integration 31: screenshots on Metal have nothing missing, with every pipeline needed for the first time.

usage: shots_check.py <int31-dir> <user bms folder (read)> <run-name> [-- extra launch args]
A private stage <int31-dir>/s-<run-name> (identity.py: empty Metal cache, no tometal caches) with the user's settings
(ScreenWindowed 1) and saved renderer choice runs background10 at the parity harness's water_expensive view with
-mtl_noshippedshaders, expensive water off. Then, each time in the frame that first needs new pipelines:
  jpeg_first   expensive water with entity reflections switched on (its views are new, as in lane bms-metal-required's
               jpeg pair) and `jpeg` at once
  tga_first    `mat_fullbright 1` (new world shader combos) and `screenshot` (TGA) at once
each followed by the same capture 120 command passes later (jpeg_later, tga_later: everything built by then).
A capture that left out a draw differs from its later one in a whole object; animated water and particles differ a
little in any pair, so the report gives each pair's share of pixels off by more than 24 of 255 and the worst 32x32
block, and writes a sheet (first | later) to look at. The tometal session line counts the draws built for a capture.
Results: <int31-dir>/evidence/shots/<run-name>/.
"""
import json
import re
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.dont_write_bytecode = True
sys.path.insert(0, str(HERE.parent / 'int23'))
import probe  # noqa: E402
import identity  # noqa: E402
import seed  # noqa: E402

METAL = HERE.parents[1] / 'macos/metal'
VIEW = 'setpos_exact -150 -200 -150; setang_exact 15 225 0'
# (name, command that makes new pipelines needed, capture command). Both changes are client settings that apply to the
# frame the capture is in (a view change goes through the server and lands after it).
STEPS = [('jpeg', 'r_waterforceexpensive 1; r_waterforcereflectentities 1', 'jpeg mtl_%s 100'),
         ('tga', 'mat_fullbright 1', 'screenshot')]


def compare(out):
    """Per capture pair (first, later): size, share of pixels off by more than 24 of 255, worst 32x32 block's mean
    difference, and a sheet (first | later | difference x4) to look at."""
    import numpy
    from PIL import Image
    pairs, rows = {}, []
    tgas = sorted(out.glob('*.tga'), key=lambda f: f.name)
    for step, _, capture in STEPS:
        if capture == 'screenshot':
            files = tgas[:2]
        else:
            files = [out / ('mtl_%s_%s.jpg' % (step, which)) for which in ('first', 'later')]
        if len(files) != 2 or not all(f.is_file() for f in files):
            pairs[step] = dict(missing=True, files=[f.name for f in files if f.is_file()])
            continue
        a, b = (numpy.asarray(Image.open(f).convert('RGB'), dtype=numpy.int16) for f in files)
        if a.shape != b.shape:
            pairs[step] = dict(first=list(a.shape), later=list(b.shape))
            continue
        d = numpy.abs(a - b).max(axis=2)
        h, w = (d.shape[0] // 32) * 32, (d.shape[1] // 32) * 32
        blocks = d[:h, :w].reshape(h // 32, 32, w // 32, 32).mean(axis=(1, 3))
        pairs[step] = dict(files=[f.name for f in files], size=[a.shape[1], a.shape[0]],
                           off_by_24_pct=round(float((d > 24).mean()) * 100, 3), worst_block=round(float(blocks.max()), 1),
                           mean_first=round(float(a.mean()), 1), mean_later=round(float(b.mean()), 1))
        images = [Image.fromarray(a.astype(numpy.uint8)), Image.fromarray(b.astype(numpy.uint8)),
                  Image.fromarray(numpy.minimum(d * 4, 255).astype(numpy.uint8)).convert('RGB')]
        rows.append([i.resize((i.width * 360 // i.height, 360)) for i in images])
    if rows:
        sheet = Image.new('RGB', (sum(i.width + 6 for i in rows[0]), len(rows) * 366), (255, 0, 255))
        for y, row in enumerate(rows):
            x = 0
            for image in row:
                sheet.paste(image, (x, y * 366))
                x += image.width + 6
        sheet.save(out / 'sheet.jpg', quality=92)
    return pairs


def main():
    argv, extra = sys.argv[1:], []
    if '--' in argv:
        argv, extra = argv[:argv.index('--')], argv[argv.index('--') + 1:]
    if len(argv) != 3:
        sys.exit(__doc__)
    root, user, name = Path(argv[0]).resolve(), Path(argv[1]).resolve(), argv[2]
    stage, out = root / ('s-' + name), root / 'evidence/shots' / name
    seed.clone(identity.source(root), stage)
    seed.user_data(stage, user, 'saved')
    out.mkdir(parents=True)
    cache = seed.metal_cache(stage)
    assert not cache.exists(), cache
    commands = ['god', 'notarget', 'noclip', 'ent_fire env_fade Kill', 'ent_fire point_viewcontrol Disable',
                'gameui_hide', 'cl_drawhud 0', 'r_drawviewmodel 0', 'r_cheapwaterstart 10000',
                'r_cheapwaterend 20000', 'r_waterforceexpensive 0', 'r_waterforcereflectentities 0', 'wait 120',
                VIEW, 'wait 300']
    for step, change, capture in STEPS:
        # No "SHOT" in the markers: mtlrun.py splits the command list there.
        commands += ['echo CAP_%s_FIRST' % step, change, capture.replace('%s', step + '_first'), 'wait 120',
                     'echo CAP_%s_LATER' % step, capture.replace('%s', step + '_later'), 'wait 60']
    shutil.rmtree(stage / 'bms/screenshots', ignore_errors=True)
    run = subprocess.run(
        [sys.executable, '-I', str(METAL / 'mtlrun.py'), str(stage), str(out), '--map', 'background10', '--frames', '900',
         '--timeout', '900', '--cmds', '; '.join(commands), '--', '-mtl_noshippedshaders', '-gl_trace_frames',
         '+mtl_hitch_ms', '50', '+engine_no_focus_sleep', '0'] + extra, capture_output=True, text=True)
    print(run.stdout + run.stderr)
    shots = sorted(f for f in (stage / 'bms/screenshots').glob('*') if f.is_file())
    for f in shots:
        shutil.copy2(f, out / f.name)
    stdout = (out / 'stdout.log').read_text(errors='replace')
    console = (out / 'console.log').read_text(errors='replace') if (out / 'console.log').is_file() else ''
    both = stdout + console
    result = dict(
        run=name, driver=run.stdout.strip(), screenshots=[f.name for f in shots],
        renderer=sorted(set(re.findall(r'^.*?(Renderer: .*)$', both, re.M))),
        session=sorted(set(re.findall(r'\[tometal\] (session: (?:\d+ draws built for|budgeted waits|shader).*)', both))),
        hitches=re.findall(r'\[tometal\] (hitch .*)', stdout)[-12:],
        suppressed=re.findall(r'.*\[nofocus\] suppressed.*', both),
        problems=sorted({l for l in re.findall(
            r'.*(?:GL_INVALID|failed assertion|\[tometal\].*(?:fail|error)).*', both, re.I)
            if not identity.zero_failures_only(l) and 'left out of archive' not in l}),
        steps_run=[s for s, _, _ in STEPS if 'CAP_%s_LATER' % s in console],
        pairs=compare(out), identifier=probe.test_identifier(stage).decode())
    (out / 'result.json').write_text(json.dumps(result, indent=1))
    print(json.dumps(result, indent=1))
    shutil.rmtree(stage)
    shutil.rmtree(cache, ignore_errors=True)


if __name__ == '__main__':
    main()
