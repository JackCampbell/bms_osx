#!/usr/bin/env python3
"""Run against a fresh stage.py clone started by
GN_HANG_SECS=150 ./run.sh "$stage" "$out" 600 bms-175 -metal +developer 2 +fps_max 15 &
python3 regress.py "$stage"
"""
import re
import subprocess
import sys
import time
from pathlib import Path

stage = Path(sys.argv[1])
if b'com.crowbarcollective.gn' not in (stage / 'bms_osx').read_bytes():
    sys.exit('Expected a private Gonarch stage')
log = stage / 'bms/console.log'


def send(commands):
    subprocess.run([Path(__file__).with_name('ctl.sh'), stage, commands], check=True)


def wait(pattern, timeout=90):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        if log.exists():
            section = log.read_text(errors='replace').rsplit('Loading game from save/', 1)[-1]
            if section.startswith(save + '.sav') and re.search(pattern, section, re.S):
                return section
        time.sleep(0.5)
    sys.exit(f'{save}: timed out waiting for {pattern} in {log}')


for save in ('bms-175', 'bms-174', 'autosave-0334'):
    if save != 'bms-175':
        send('load ' + save)
    wait('CNewPostProcess::LevelInitPostEntity.*gn_beat', 600)
    if save == 'autosave-0334':
        send('sv_cheats 1; god')
        wait(r'input [^\n]*gonarch_hurt\.ChangeInternalState\(19\)')
        send('ent_create point_hurt targetname gnphase DamageTarget gonarch_hurt Damage 700; '
             'ent_create point_hurt targetname gntest1 DamageTarget gonarch_hurt Damage 5000; '
             'ent_create point_hurt targetname gntest2 DamageTarget gonarch_hurt Damage 5000; '
             'ent_fire gnphase Hurt; ent_fire gntest1 Hurt 0 15; ent_fire gntest2 Hurt 0 15')
        wait(r'input Final_Destination_relay: gonarch_hurt\.SetGoalTargetFinalArena3')
        wait(r'\(([0-9.]+)\) input : gntest1\.Hurt.*?\(\1\) input : gntest2\.Hurt.*?'
             r'input death_relay: script_burnout\.BeginSequence.*?input script_burnout: gonarch_hurt\.Break')

    wait(r'input script_burnout: final_lair_bottom\.SetAnimation\(cinephys\).*?'
         r'input script_burnout: exitbrush\.Break\(\).*?gn_beat')
    send('sv_cheats 1; echo gn_check; find_ent npc_gonarch; find_ent exitbrush')
    section = wait(r"gn_check.*?'npc_gonarch'.*?Found 0 matches.*?'exitbrush'.*?Found 0 matches")
    if section.count('input script_burnout: exitbrush.Break()') != 1:
        sys.exit(f'{save}: expected exactly one exit break')
    print(f'{save} passed', flush=True)
