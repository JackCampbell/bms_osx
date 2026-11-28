#!/usr/bin/env python3
"""Mac client against a retail Linux i386 dedicated server for about 30 s of play (integration 22).

usage: mpcheck.py <stage-source GAME> <stage-dir> <out-dir> --frontpid <tool> [--port N]
The server is the retail depot (smoke/inner.sh in the scout image, two CPUs, sv_lan 1, dm_crossfire),
published on 127.0.0.1 only. The client runs in a private stage through playtest/nofocus/launch.sh.
It joins from the main menu; once the join is in the logs this driver writes the play cfg, which the
client's poll alias execs: cl_showerror 2, then move, jump, turn and fire for 30 s, status and quit.
"""
import argparse
import json
import os
import re
import shutil
import signal
import subprocess
import sys
import time
from pathlib import Path

import probe

DEPOT = Path('/Volumes/Expansion/mac-ports/blackmesa-depot/depots')
IMAGE = 'registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0'
HARNESS = probe.HERE.parents[1] / 'smoke'

# (seconds, commands held during the segment)
SEGMENTS = [(5, ['forward'], 0), (5, ['moveright'], 90), (5, ['back'], 90), (5, ['moveleft'], 180),
            (5, ['forward', 'jump'], 270), (5, ['forward', 'moveright'], 45)]


def play_cfg():
    lines = ['alias mp_go mp_g0']
    chain = ['alias mp_go; gameui_hide; hideconsole; cmd jointeam 0; wait 120',
             'cl_showerror 2; net_graph 0; echo MP_PLAY_START; status; getpos; +attack']
    for seconds, keys, yaw in SEGMENTS:
        chain.append('setang 0 %d 0; %s; wait %d' % (yaw, '; '.join('+' + k for k in keys), seconds * 60))
        chain.append('%s; -attack; getpos; echo MP_SEGMENT; wait 10; +attack' % '; '.join('-' + k for k in keys))
    chain.append('-attack; echo MP_PLAY_END; cl_showerror 0; getpos; status; ping; net_channels; wait 120')
    chain.append('jpeg mp_end 90; wait 60; echo MP_DONE; disconnect; wait 60; quit')
    for k, body in enumerate(chain):
        following = '; mp_g%d' % (k + 1) if k + 1 < len(chain) else ''
        line = 'alias mp_g%d "%s%s"' % (k, body, following)
        assert len(line) < 480
        lines.append(line)
    lines.append('mp_go')
    return '\n'.join(lines) + '\n'


def wait_for(path, pattern, limit, alive):
    end = time.time() + limit
    while time.time() < end:
        if path.is_file() and re.search(pattern, path.read_text(errors='replace')):
            return True
        if alive() is not None:
            return False
        time.sleep(1)
    return False


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('stage', type=Path)
    parser.add_argument('out', type=Path)
    parser.add_argument('--frontpid', type=Path, required=True)
    parser.add_argument('--port', type=int, default=27582)
    args = parser.parse_args()
    stage, out = args.stage.resolve(), args.out.resolve()
    if not stage.exists():
        subprocess.run(['cp', '-c', '-R', str(args.source), str(stage)], check=True)
    out.mkdir(parents=True)
    srv = out / 'server'
    srv.mkdir()
    name = 'int22-mp-%d' % os.getpid()
    docker = ['docker', 'run', '-i', '--rm', '--cpus', '2', '--name', name, '--platform', 'linux/amd64',
              '-p', '127.0.0.1:%d:%d/udp' % (args.port, args.port),
              '-v', '%s:/retail:ro' % (DEPOT / '362892/26713286'), '-v', '%s:/content:ro' % (DEPOT / '362891/26768221'),
              '-v', '%s:/harness:ro' % HARNESS, '-v', '%s:/out' % srv, IMAGE, 'bash', '/harness/inner.sh',
              '-game', 'bms', '-console', '-insecure', '-nobreakpad', '-norestart', '-condebug', '-nohltv',
              '-port', str(args.port), '+sv_lan', '1', '+maxplayers', '4', '+sv_hibernate_when_empty', '0',
              '+sv_allow_wait_command', '1', '+sv_timeout', '600', '+log', 'on', '+map', 'dm_crossfire']
    server_log = srv / 'server.log'
    result = dict(server_command=docker)
    with open(server_log, 'wb') as stream:
        server = subprocess.Popen(docker, stdin=subprocess.PIPE, stdout=stream, stderr=subprocess.STDOUT)
    game = watcher = None
    try:
        result['server_ready'] = wait_for(server_log, r'Network: IP .*dedicated Yes', 600, server.poll)
        time.sleep(30)  # map spawn finishes after the network line
        bms = stage / 'bms'
        (bms / 'console.log').unlink(missing_ok=True)
        shutil.rmtree(bms / 'screenshots', ignore_errors=True)
        (bms / 'cfg/int22_mp_action.cfg').write_text('\n')
        (bms / 'cfg/int22_mp.cfg').write_text('\n'.join([
            'con_timestamp 1', 'cl_timeout 300', 'net_usesocketsforloopback 1', 'fps_max 60',
            'alias mp_go', 'alias mp_poll "exec int22_mp_action; wait 120; mp_poll"',
            'alias mp_join "wait 600; echo MP_CONNECT; connect 127.0.0.1:%d; wait 60; mp_poll"' % args.port,
            'mp_join']) + '\n')
        command = [str(probe.LAUNCH), str(stage), '-port', '28740', '+clientport', '28741',
                   '+engine_no_focus_sleep', '0', '+exec', 'int22_mp']
        (out / 'command.json').write_text(json.dumps(command, indent=1))
        started = time.time()
        scratch = stage.parent / 'tmp'
        scratch.mkdir(exist_ok=True)
        with open(out / 'stdout.log', 'wb') as stream, open(out / 'frontwatch.log', 'w') as front:
            watcher = subprocess.Popen([str(args.frontpid.resolve()), '900'], stdout=front)
            game = subprocess.Popen(command, stdout=stream, stderr=subprocess.STDOUT, start_new_session=True,
                                    env=dict(os.environ, TMPDIR=str(scratch)))
        console = bms / 'console.log'
        joined = wait_for(server_log, r'" entered the game|Client ".*" connected|connected, address', 600, game.poll)
        result['server_saw_connect'] = joined
        result['active'] = wait_for(server_log, r'entered the game', 480, game.poll)
        result['join_seconds'] = round(time.time() - started, 1)
        time.sleep(15)
        tmp = bms / 'cfg/int22_mp_action.tmp'
        tmp.write_text(play_cfg())
        tmp.rename(bms / 'cfg/int22_mp_action.cfg')
        try:
            result['exit'] = game.wait(timeout=420)
        except subprocess.TimeoutExpired:
            result['exit'] = 'timeout'
    finally:
        if game and game.poll() is None:
            os.killpg(game.pid, signal.SIGKILL)
            game.wait()
        if watcher:
            watcher.terminate()
            watcher.wait()
        if server.poll() is None:
            try:
                server.stdin.write(b'status\nquit\n')
                server.stdin.flush()
                server.wait(timeout=120)
            except (OSError, subprocess.TimeoutExpired):
                subprocess.run(['docker', 'kill', name], capture_output=True)
                server.wait(timeout=60)
    bms = stage / 'bms'
    text = (bms / 'console.log').read_text(errors='replace') if (bms / 'console.log').is_file() else ''
    (out / 'console.log').write_text(text)
    for jpg in (bms / 'screenshots').glob('mp_*.jpg'):
        shutil.copy2(jpg, out / jpg.name)
    play = text.split('MP_PLAY_START', 1)[-1].split('MP_PLAY_END', 1)[0] if 'MP_PLAY_START' in text else ''
    stdout = (out / 'stdout.log').read_text(errors='replace')
    server_text = server_log.read_text(errors='replace')
    bad = r'(?i)bad entity|CRC|class tables|SendTable|string table.*(?:error|mismatch)|overflow|Host_Error|bad message'
    result.update(
        done='MP_DONE' in text, positions=re.findall(r'setpos ([-\d.]+ [-\d.]+ [-\d.]+);', play),
        prediction_lines=[l for l in play.splitlines() if re.search(r' differs \(net ', l)],
        client_errors=[l for l in text.splitlines() if re.search(bad, l)][:40],
        server_errors=[l for l in server_text.splitlines() if re.search(bad, l)][:40],
        suppressed=[l for l in stdout.splitlines() if '[nofocus] suppressed' in l],
        frontmost=[l for l in (out / 'frontwatch.log').read_text().splitlines()
                   if game and l.split()[1:2] == [str(game.pid)]])
    (out / 'result.json').write_text(json.dumps(result, indent=1))
    short = {k: v for k, v in result.items() if k not in ('server_command', 'prediction_lines')}
    print(json.dumps(short, indent=1))
    print('prediction lines: %d' % len(result['prediction_lines']))


if __name__ == '__main__':
    main()
