"""Steam's paths, its processes and text VDF files (libraryfolders.vdf, .acf), and quitting and starting Steam: what
notproton_tool.py needs to edit Steam's config.vdf while Steam is not running.
"""
import os
import re
import subprocess
import sys
import time
from pathlib import Path

STEAM = Path.home() / 'Library/Application Support/Steam'
STEAM_APP = Path('/Applications/Steam.app')
LIBRARY_FOLDERS = STEAM / 'steamapps/libraryfolders.vdf'
# EAppState bits that mean Steam is working on an app's files
BUSY = 256 | 1024 | 131072 | 262144 | 524288 | 1048576 | 2097152 | 4194304

# Text VDF item types
MAP, STRING = 0, 1


def log(msg):
    print('[%s] %s' % (time.strftime('%H:%M:%S'), msg), flush=True)


def find(tree, *path):
    """The [type, key, value] entry at a key path, or None."""
    entry = None
    for key in path:
        items = tree if entry is None else entry[2]
        if not isinstance(items, list):
            return None
        entry = next((e for e in items if e[1] == key), None)
        if entry is None:
            return None
    return entry


def parse_text_vdf(text):
    """Text VDF (no escapes, as Steam writes .acf and libraryfolders.vdf) to [MAP|STRING, key, value] items."""
    tokens, i = [], 0
    while i < len(text):
        c = text[i]
        if c == '"':
            end = text.index('"', i + 1)
            tokens.append(text[i + 1:end])
            i = end + 1
        elif c in '{}':
            tokens.append(c)
            i += 1
        else:
            i += 1

    def block(pos):
        items = []
        while pos < len(tokens) and tokens[pos] != '}':
            key = tokens[pos]
            if tokens[pos + 1] == '{':
                value, pos = block(pos + 2)
                items.append([MAP, key, value])
                pos += 1
            else:
                items.append([STRING, key, tokens[pos + 1]])
                pos += 2
        return items, pos

    return block(0)[0]


def steam_processes():
    """(pid, executable) of steam_osx and every process it started."""
    rows = {}
    for line in subprocess.run(['ps', '-axo', 'pid=,ppid=,comm='], capture_output=True, text=True).stdout.splitlines():
        parts = line.strip().split(None, 2)
        if len(parts) == 3:
            rows[parts[0]] = (parts[1], parts[2])
    roots = {pid for pid, (_, exe) in rows.items() if os.path.basename(exe) == 'steam_osx'}
    found = []
    for pid, (_, exe) in rows.items():
        p = pid
        while p in rows and p not in roots and p != '1':
            p = rows[p][0]
        if p in roots:
            found.append((pid, exe))
    return found


def steam_running():
    return any(os.path.basename(exe) == 'steam_osx' for _, exe in steam_processes())


def game_running():
    """The player's Black Mesa games (test games run with -nobreakpad and do not count)."""
    running = []
    out = subprocess.run(['ps', '-axo', 'pid=,comm='], capture_output=True, text=True).stdout
    for pid, _, exe in (line.strip().partition(' ') for line in out.splitlines()):
        if os.path.basename(exe.strip()) in ('bms_osx', 'srcds_osx'):
            command = subprocess.run(['ps', '-o', 'command=', '-p', pid], capture_output=True, text=True).stdout
            if '-nobreakpad' not in command:
                running.append('%s %s' % (pid, command.strip()))
    return running


def steam_games():
    """Processes Steam started that are not Steam itself (games, their scripts)."""
    own = (str(STEAM), str(STEAM_APP))
    return ['%s %s' % (pid, exe) for pid, exe in steam_processes() if not exe.startswith(own)]


def libraries():
    data = parse_text_vdf(LIBRARY_FOLDERS.read_text(errors='replace'))
    return [Path(find(lib[2], 'path')[2]) for lib in data[0][2] if find(lib[2], 'path')]


def busy_apps():
    out = []
    for lib in libraries():
        try:
            acfs = [(acf, acf.read_text(errors='replace')) for acf in (lib / 'steamapps').glob('appmanifest_*.acf')]
        except OSError as e:
            log('cannot read %s (%s); not checked for downloads' % (lib, e))
            continue
        for acf, text in acfs:
            flags = re.search(r'"StateFlags"\s+"(\d+)"', text)
            if flags and int(flags.group(1)) & BUSY:
                out.append('%s (StateFlags %s)' % (acf.name, flags.group(1)))
    return out


def preflight():
    """Exit, changing nothing, while a Black Mesa game or any game Steam started is running, or while Steam is
    downloading or verifying."""
    problems = ['Black Mesa running: ' + g for g in game_running()]
    problems += ['game started by Steam running: ' + g for g in steam_games()]
    problems += ['Steam download or verify in progress: ' + a for a in busy_apps()]
    for p in problems:
        log(p)
    if problems:
        sys.exit('nothing changed')


def quit_steam(timeout=180):
    if not steam_running() and not steam_processes():
        return
    log('quitting Steam')
    subprocess.run(['osascript', '-e', 'if application id "com.valvesoftware.steam" is running then '
                    'tell application id "com.valvesoftware.steam" to quit'], capture_output=True)
    deadline, nudged = time.time() + timeout, False
    while steam_processes() and time.time() < deadline:
        if not nudged and time.time() > deadline - timeout / 2:
            nudged = True
            subprocess.run(['open', '-g', 'steam://exit'], capture_output=True)
        time.sleep(2)
    if steam_processes():
        sys.exit('Steam did not quit within %d s; nothing more done' % timeout)
    log('Steam has quit')


def start_steam():
    """Start Steam in the background, without its window."""
    subprocess.run(['open', '-g', '-a', str(STEAM_APP), '--args', '-silent'], check=True)
    deadline = time.time() + 120
    while not steam_running() and time.time() < deadline:
        time.sleep(2)
    if not steam_running():
        sys.exit('Steam did not start')
    log('Steam started in the background')
