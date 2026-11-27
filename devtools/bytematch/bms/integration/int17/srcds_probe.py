#!/usr/bin/env python3
"""Integration 17: a dedicated server with a bot, driven over a PTY, quits with exit 0.

usage: srcds_probe.py <int17-dir> [--source GAME]
In a private stage the launcher's executable name points at the staged srcds_osx, so the server
runs through playtest/nofocus/launch.sh like every other test (Steam app 480, bound to loopback).
The server changes settings, writes a ban list and a log, then gets `quit`. Checked afterwards:
exit status 0, console.log complete up to shutdown, the ban list and the closed log on disk, and
that no config.cfg appears (a dedicated server never writes one). Results go to
<int17-dir>/evidence/dedicated-bot/.
"""
import argparse
import json
import os
import pty
import re
import select
import shutil
import signal
import subprocess
import sys
import time
from pathlib import Path

LAUNCH = Path('/Volumes/Expansion/mac-ports/blackmesa-work/playtest/nofocus/launch.sh')
PORT = '28751'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('root', type=Path)
    parser.add_argument('--source', type=Path)
    args = parser.parse_args()
    root = args.root.resolve()
    stage = root / 'stage-srcds'
    out = root / 'evidence/dedicated-bot'
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    if not stage.exists():
        subprocess.run(['cp', '-c', '-R', str(args.source or root / 'mac-game/game'), str(stage)], check=True)
    (stage / 'bms_osx').unlink()
    os.link(stage / 'srcds_osx', stage / 'bms_osx')
    bms = stage / 'bms'
    for name in ('console.log', 'cfg/config.cfg', 'cfg/banned_ip.cfg'):
        (bms / name).unlink(missing_ok=True)
    shutil.rmtree(bms / 'logs', ignore_errors=True)
    command = [str(LAUNCH), str(stage), '-insecure', '-ip', '127.0.0.1', '-port', PORT, '-maxplayers', '4',
               '+clientport', '0', '+tv_enable', '0', '+net_usesocketsforloopback', '1', '+sv_lan', '1',
               '+map', 'dm_crossfire']
    (out / 'command.json').write_text(json.dumps(command, indent=1))
    master, slave = pty.openpty()
    front = open(out / 'frontwatch.log', 'w')
    watcher = subprocess.Popen([str(LAUNCH.with_name('frontwatch')), '600'], stdout=front)
    process = subprocess.Popen(command, stdin=slave, stdout=slave, stderr=slave, start_new_session=True)
    os.close(slave)
    got = bytearray()
    log = open(out / 'pty.log', 'wb', buffering=0)

    def drain(seconds, until=None, start=0):
        deadline = time.time() + seconds
        while time.time() < deadline:
            if until and until in got[start:]:
                return True
            if not select.select([master], [], [], 0.25)[0]:
                if process.poll() is not None:
                    break
                continue
            try:
                chunk = os.read(master, 65536)
            except OSError:
                break
            if not chunk:
                break
            got.extend(chunk)
            log.write(re.sub(rb'(Steam\s*ID:\s*)[0-9]+', rb'\1[redacted]', chunk))
        return until is not None and until in got[start:]

    try:
        ready = drain(400, b'Server is hibernating')
        print('hibernating' if ready else 'no hibernation message', flush=True)
        for line, seconds in (('sv_cheats 1', 2), ('bot_add', 8), ('status', 3), ('hostname int17-dedicated', 1),
                              ('mp_friendlyfire 1', 1), ('log on', 2), ('say int17 before quit', 2),
                              ('addip 0 192.0.2.17', 1), ('writeip', 2), ('echo INT17_STATUS', 1), ('status', 3)):
            os.write(master, (line + '\n').encode())
            drain(seconds)
        os.write(master, b'echo INT17_QUIT_MARK\nquit\n')
        started = time.time()
        while process.poll() is None and time.time() - started < 120:
            drain(1)
        drain(2)
        status = process.poll()
        if status is None:
            os.killpg(process.pid, signal.SIGKILL)
            process.wait()
            status = 'timeout'
    finally:
        if process.poll() is None:
            os.killpg(process.pid, signal.SIGKILL)
            process.wait()
        watcher.terminate()
        watcher.wait()
        front.close()
        log.close()
        os.close(master)
    text = (bms / 'console.log').read_text(errors='replace') if (bms / 'console.log').exists() else ''
    (out / 'console.log').write_text(text)
    logs = sorted((bms / 'logs').glob('*.log')) if (bms / 'logs').is_dir() else []
    for path in logs:
        shutil.copy2(path, out)
    bans = (bms / 'cfg/banned_ip.cfg')
    if bans.is_file():
        shutil.copy2(bans, out)
    pty_text = (out / 'pty.log').read_text(errors='replace')
    checks = {
        'exit 0': status == 0,
        'bot in status': bool(re.search(r'INT17_STATUS[\s\S]*?"Bot\d+"[\s\S]*?BOT', pty_text)),
        'console.log reaches the quit marker and shutdown': bool(
            re.search(r'INT17_QUIT_MARK[\s\S]*InstallChangeCallback called with NULL callback', text)),
        'ban list written': bans.is_file() and '192.0.2.17' in bans.read_text(),
        'server log closed': any('Log file closed' in p.read_text(errors='replace') for p in logs),
        'no config.cfg (dedicated)': not (bms / 'cfg/config.cfg').exists(),
        'no suppressed dialog': '[nofocus] suppressed' not in pty_text,
        'never frontmost': not re.search(r'bms_osx|srcds|black mesa', (out / 'frontwatch.log').read_text(), re.I),
    }
    result = dict(exit=status, checks=checks, passed=all(checks.values()))
    (out / 'result.json').write_text(json.dumps(result, indent=1))
    print(json.dumps(result, indent=1))
    sys.exit(0 if result['passed'] else 1)


if __name__ == '__main__':
    main()
