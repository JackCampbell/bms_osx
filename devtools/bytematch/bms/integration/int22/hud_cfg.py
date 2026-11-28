#!/usr/bin/env python3
"""hud_cfg.py <out.cfg> [--size "W H"]: the bms-r11-hudglow HUD capture as a cfg (its tools/run.py with
--black): load a map, set the size, god/noclip, health 100, hide every 3D layer, wait, take a TGA.
Run it with lanecheck.py ... -- +mat_hdr_level 2 +mat_hidpi 1 +map bm_c1a1a ; hud_halo.py measures."""
import argparse
from pathlib import Path

ap = argparse.ArgumentParser(description=__doc__)
ap.add_argument('out')
ap.add_argument('--size', default='1920 1200')
ap.add_argument('--setup', action='append', default=[])
ap.add_argument('--step', action='append', default=[], help='label=cmd;cmd')
a = ap.parse_args()
a.black = True
steps = a.step or ['base=']
black = ['r_drawworld 0', 'r_drawentities 0', 'r_drawstaticprops 0', 'r_drawparticles 0', 'r_skybox 0', 'r_3dsky 0',
         'r_drawviewmodel 0', 'fog_override 1', 'fog_enable 0', 'r_drawdecals 0', 'r_drawropes 0', 'gl_clear 1'] if a.black else []
setmode = [f'mat_setvideomode {a.size} 1']
alias = [['sv_cheats 1'], ['wait 60'] + setmode + ['wait 60', 'god', 'noclip', 'notarget', 'give item_suit'],
         ['wait 100', 'ent_fire !player SetHealth 100', 'getpos']]
for i in range(0, len(black + a.setup), 4): alias.append((black + a.setup)[i:i+4])
alias.append(['wait 600'])
labels = []
for s in steps:
    label, _, cmds = s.partition('=')
    labels.append(label)
    c = [x.strip() for x in cmds.split(';') if x.strip()]
    for i in range(0, len(c), 3): alias.append(c[i:i+3])
    alias.append(['wait 90', f'echo HG_SHOT {label}', 'screenshot', 'wait 30'])
alias.append(['echo HG_DONE', 'wait 20', 'quit'])
lines = ['con_timestamp 1', 'fps_max 60', 'cl_showfps 0']
for k, s in enumerate(alias):
    nxt = [f'hg{k+1}'] if k+1 < len(alias) else []
    lines.append(f'alias hg{k} "' + '; '.join(s + nxt) + '"')
lines.append('alias hgstart "alias hgstart; hg0"')
lines.append('hgstart')
Path(a.out).write_text('\n'.join(lines) + '\n')
