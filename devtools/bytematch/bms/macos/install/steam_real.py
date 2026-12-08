#!/usr/bin/env python3
"""Make Steam's own Black Mesa entry (app 362890) install and play the macOS build, unattended.

usage: steam_real.py setup   [--stage DIR] [--dry-run DIR]
       steam_real.py repatch [--dry-run DIR]
       steam_real.py status
       steam_real.py agent   on|off

setup    once: quit Steam; turn the install folder into a Steam install (the Linux depots' files as real APFS
         clones from the depot store instead of links, Black Mesa.app and steam_appid.txt gone, saves and settings
         kept); install the stage over it (install.py); patch Steam's app info (appinfo.py); add
         appmanifest_362890.acf (an install in progress) and the library entry; move the Workshop items (Blue Shift)
         next to the game; start Steam in the background, which finds the files, verifies them and downloads only
         what is missing; if Steam refreshed 362890's app info meanwhile, quit, patch and start it again.
repatch  when Steam has replaced the patched app info (Valve changes 362890 about daily): quit Steam, patch, start
         it again in the background. Nothing happens when the patch is in place.
status   the patch, the install state and the Steam processes; changes nothing.
agent    on: a LaunchAgent runs "repatch" whenever Steam rewrites appinfo.vdf (and every 30 minutes), from a copy
         of these tools in the work folder; off removes it.
--stage   the build to install (default: the newest intNN/mac-game/game in the work folder)
--dry-run DIR  do everything on copies in DIR (an APFS clone of the install folder, copies of appinfo.vdf,
         libraryfolders.vdf and the manifests); Steam is neither quit nor started, the commands are printed.

Every step refuses while a Black Mesa game or any game Steam started is running, or while Steam is downloading.
No steam_dev.cfg / forced platform: that would switch every installed game to its Linux depots for the session.
The user only sees Steam quit and come back (in the background, without its window).
"""
import argparse
import os
import re
import shutil
import struct
import subprocess
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import appinfo  # noqa: E402
from steamfiles import (APPINFO, MAP, STEAM, STRING, AppInfo, find, manifest_files, parse_text_vdf,  # noqa: E402
                        sha1_file, steam_processes, steam_running, text_vdf)

APPID = appinfo.APPID
LIBRARY = Path('/Volumes/Expansion/SteamLibrary')
WORK = Path('/Volumes/Expansion/mac-ports/blackmesa-work')
DEPOT_STORE = Path('/Volumes/Expansion/mac-ports/blackmesa-depot')
LINUX_DEPOTS = ('362891', '362892', '362895')
STEAM_APP = Path('/Applications/Steam.app')
LIBRARY_FOLDERS = STEAM / 'steamapps/libraryfolders.vdf'
LOGS = STEAM / 'logs'
LEFTOVERS = ('Black Mesa.app', 'steam_appid.txt')
AGENT = Path.home() / 'Library/LaunchAgents/org.sourceport.bms-steamreal.plist'
AGENT_TOOLS = WORK / 'steam-real-agent'
# EAppState bits that mean Steam is working on an app's files
BUSY = 256 | 1024 | 131072 | 262144 | 524288 | 1048576 | 2097152 | 4194304
SMALL = 64 << 20


def log(msg):
    print('[%s] %s' % (time.strftime('%H:%M:%S'), msg), flush=True)


class Paths:
    """Where each step reads and writes: Steam's real files, or copies for a dry run."""

    def __init__(self, dry, clone_dest=False):
        self.dry = dry
        if not dry:
            self.appinfo, self.libraryfolders = APPINFO, LIBRARY_FOLDERS
            self.steamapps = LIBRARY / 'steamapps'
            self.dest = self.steamapps / 'common/Black Mesa'
            self.main_workshop = STEAM / 'steamapps/workshop'
            return
        dry.mkdir(parents=True, exist_ok=True)
        for old in ('steamapps', 'main-workshop', 'backups'):
            if (dry / old).exists():
                shutil.rmtree(dry / old)
        self.appinfo, self.libraryfolders = dry / 'appinfo.vdf', dry / 'libraryfolders.vdf'
        self.steamapps = dry / 'steamapps'
        self.dest = self.steamapps / 'common/Black Mesa'
        self.main_workshop = dry / 'main-workshop'
        shutil.copy2(APPINFO, self.appinfo)
        shutil.copy2(LIBRARY_FOLDERS, self.libraryfolders)
        for sub in ('common', 'workshop'):
            (self.steamapps / sub).mkdir(parents=True, exist_ok=True)
        self.main_workshop.mkdir(exist_ok=True)
        acf = STEAM / ('steamapps/workshop/appworkshop_%d.acf' % APPID)
        if acf.exists():
            shutil.copy2(acf, self.main_workshop / acf.name)
        real_dest = LIBRARY / 'steamapps/common/Black Mesa'
        if clone_dest and real_dest.exists():
            log('dry run: APFS clone of %s -> %s' % (real_dest, self.dest))
            subprocess.run(['cp', '-c', '-R', str(real_dest), str(self.dest)], check=True)


# ---- checks -------------------------------------------------------------------------------------------------------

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
        for acf in (lib / 'steamapps').glob('appmanifest_*.acf'):
            text = acf.read_text(errors='replace')
            flags = re.search(r'"StateFlags"\s+"(\d+)"', text)
            if flags and int(flags.group(1)) & BUSY:
                out.append('%s (StateFlags %s)' % (acf.name, flags.group(1)))
    return out


def preflight(strict=True):
    from install import game_running
    problems = ['Black Mesa running: ' + g for g in game_running()]
    problems += ['game started by Steam running: ' + g for g in steam_games()]
    problems += ['Steam download or verify in progress: ' + a for a in busy_apps()]
    for p in problems:
        log(p)
    if problems and strict:
        sys.exit('nothing changed')
    return not problems


# ---- Steam control ------------------------------------------------------------------------------------------------

def quit_steam(paths, timeout=180):
    if paths.dry:
        log('dry run: would quit Steam: osascript -e \'tell application id "com.valvesoftware.steam" to quit\'')
        return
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


def start_steam(paths):
    command = ['open', '-g', '-a', str(STEAM_APP), '--args', '-silent']
    if paths.dry:
        log('dry run: would start Steam in the background: ' + ' '.join(command))
        return time.time()
    started = time.time()
    subprocess.run(command, check=True)
    deadline = time.time() + 120
    while not steam_running() and time.time() < deadline:
        time.sleep(2)
    if not steam_running():
        sys.exit('Steam did not start')
    log('Steam started in the background')
    return started


def log_lines(name, since):
    """Lines of a Steam log written after `since` (epoch seconds)."""
    path = LOGS / name
    if not path.exists():
        return []
    out = []
    for line in path.read_text(errors='replace').splitlines():
        m = re.match(r'\[(\d{4}-\d\d-\d\d \d\d:\d\d:\d\d)\]', line)
        if m and time.mktime(time.strptime(m.group(1), '%Y-%m-%d %H:%M:%S')) >= int(since):
            out.append(line)
    return out


def change_number(path):
    return struct.unpack_from('<I', AppInfo.load(path).app(APPID)['header'], 36)[0]


def refreshed_since(since, change):
    """Steam logged a newer app info for 362890 than `change` since `since` (it then replaced the patched one)."""
    return any(int(n) > change for line in log_lines('appinfo_log.txt', since)
               for n in re.findall(r'\b%d=(\d+)' % APPID, line))


# ---- the install folder -------------------------------------------------------------------------------------------

def public_manifests(tree):
    """{depot: (gid, store manifest or None, store build folders holding that manifest)} for the Linux depots'
    public build."""
    out = {}
    for depot in LINUX_DEPOTS:
        gid = find(tree, 'appinfo', 'depots', depot, 'manifests', 'public', 'gid')
        gid = gid[2] if gid else None
        found = sorted(DEPOT_STORE.glob('depots/*/*/.DepotDownloader/%s_%s.manifest' % (depot, gid)))
        out[depot] = (gid, found[0] if found else None, [f.parent.parent for f in found])
    return out


def store_source(depot, builds, rel, size, sha):
    """A depot-store file with this content: from a build folder the manifest came with (size checked, SHA-1 too
    when small), else from any other build of the depot when its SHA-1 matches."""
    for build in builds:
        f = build / rel
        if f.is_file() and f.stat().st_size == size and (size > SMALL or sha1_file(f) == sha):
            return f
    if size > SMALL:
        return None
    for other in sorted(DEPOT_STORE.glob('depots/%s/*' % ('362891' if depot == '362895' else depot))):
        f = other / rel
        if other not in builds and f.is_file() and f.stat().st_size == size and sha1_file(f) == sha:
            return f
    return None


def seed(dest, tree):
    """Depot files as real files (APFS clones from the depot store); links into the store removed, so Steam never
    writes through them; returns (cloned, kept, left for Steam, bytes left, total bytes)."""
    from install import clone
    store = os.path.realpath(DEPOT_STORE) + '/'
    cloned = kept = left = left_bytes = total = 0
    for depot, (gid, manifest, builds) in public_manifests(tree).items():
        if manifest is None:
            log('depot %s: manifest %s is not in the depot store; Steam downloads that depot' % (depot, gid))
            continue
        for rel, (size, sha) in manifest_files(manifest).items():
            total += size
            target = dest / rel
            if target.is_file() and not target.is_symlink() and target.stat().st_size == size and \
                    (size > SMALL or sha1_file(target) == sha):
                kept += 1
                continue
            source = store_source(depot, builds, rel, size, sha)
            if source is None:
                if os.path.lexists(target):
                    target.unlink()
                left += 1
                left_bytes += size
                continue
            target.parent.mkdir(parents=True, exist_ok=True)
            clone(source, target)
            os.chmod(target, 0o755 if source.stat().st_mode & 0o111 else 0o644)
            cloned += 1
    for folder, dirs, files in os.walk(dest):
        for name in dirs + files:
            p = os.path.join(folder, name)
            if os.path.islink(p) and os.path.realpath(p).startswith(store):
                os.unlink(p)
    for name in LEFTOVERS:
        p = dest / name
        if p.is_dir() and not p.is_symlink():
            shutil.rmtree(p)
        elif os.path.lexists(p):
            p.unlink()
    return cloned, kept, left, left_bytes, total


def backup_userdata(dest, out):
    """APFS clones of the saves and settings."""
    for rel in ('bms/save', 'bms/cfg', 'bshift/save', 'bshift/cfg'):
        if (dest / rel).is_dir():
            (out / rel).parent.mkdir(parents=True, exist_ok=True)
            subprocess.run(['cp', '-c', '-R', str(dest / rel), str(out / rel)], check=True)
    return out


# ---- Steam's files ------------------------------------------------------------------------------------------------

def steam_id64():
    users = parse_text_vdf((STEAM / 'config/loginusers.vdf').read_text(errors='replace'))[0][2]
    recent = [u for u in users if find(u[2], 'MostRecent') and find(u[2], 'MostRecent')[2] == '1']
    return (recent or users)[0][1]


def write_appmanifest(paths, tree, size):
    acf = paths.steamapps / ('appmanifest_%d.acf' % APPID)
    if acf.exists():
        log('%s exists, left as it is' % acf)
        return
    build = find(tree, 'appinfo', 'depots', 'branches', 'public', 'buildid')
    state = [[STRING, k, str(v)] for k, v in (
        ('appid', APPID), ('Universe', 1), ('name', find(tree, 'appinfo', 'common', 'name')[2]),
        # 1026 = Update Required + Update Started: Steam resumes the "update" at start, checks the files that are
        # already there and downloads only what is missing or different
        ('StateFlags', 1026), ('installdir', find(tree, 'appinfo', 'config', 'installdir')[2]),
        # LastPlayed now: Steam delays updates of games not played lately by days (ScheduledAutoUpdate)
        ('LastUpdated', int(time.time())), ('LastPlayed', int(time.time())), ('SizeOnDisk', 0), ('StagingSize', 0),
        ('buildid', 0), ('LastOwner', steam_id64()), ('UpdateResult', 0),
        ('BytesToDownload', 0), ('BytesDownloaded', 0), ('BytesToStage', 0), ('BytesStaged', 0),
        ('TargetBuildID', build[2] if build else 0), ('AutoUpdateBehavior', 0),
        ('AllowOtherDownloadsWhileRunning', 0), ('ScheduledAutoUpdate', 0))]
    state += [[MAP, 'InstalledDepots', []], [MAP, 'UserConfig', [[STRING, 'language', 'english']]],
              [MAP, 'MountedConfig', [[STRING, 'language', 'english']]]]
    acf.write_text(text_vdf([[MAP, 'AppState', state]]))
    log('wrote %s (StateFlags 1026, target build %s, %d bytes expected)' % (acf, build[2] if build else '?', size))


def add_library_entry(paths, size):
    data = parse_text_vdf(paths.libraryfolders.read_text(errors='replace'))
    for lib in data[0][2]:
        if find(lib[2], 'path') and Path(find(lib[2], 'path')[2]) == LIBRARY:
            apps = find(lib[2], 'apps')
            if apps is None:
                apps = [MAP, 'apps', []]
                lib[2].append(apps)
            if find(apps[2], str(APPID)) is None:
                apps[2].append([STRING, str(APPID), str(size)])
                paths.libraryfolders.write_text(text_vdf(data))
                log('libraryfolders.vdf: %d added to %s' % (APPID, LIBRARY))
            return
    sys.exit('%s is not a Steam library in libraryfolders.vdf' % LIBRARY)


def workshop_acfs(paths):
    src = paths.main_workshop / ('appworkshop_%d.acf' % APPID)
    return src, paths.steamapps / 'workshop' / src.name


def copy_workshop(paths):
    """Workshop items live in the library of their game: copy the installed ones (Blue Shift) there; Steam does not
    look at that folder before it has the acf (move_workshop_acf)."""
    src_acf, dst_acf = workshop_acfs(paths)
    if not src_acf.exists() or dst_acf.exists():
        return
    items = find(parse_text_vdf(src_acf.read_text(errors='replace')), 'AppWorkshop', 'WorkshopItemsInstalled')
    for item in (items[2] if items else []):
        src = STEAM / 'steamapps/workshop/content' / str(APPID) / item[1]
        dst = LIBRARY / 'steamapps/workshop/content' / str(APPID) / item[1]
        size = int(find(item[2], 'size')[2])
        if paths.dry:
            log('dry run: would copy Workshop item %s (%.1f GB) %s -> %s' % (item[1], size / 1e9, src, dst))
            continue
        if dst.exists():
            continue
        log('copying Workshop item %s (%.1f GB) to %s' % (item[1], size / 1e9, dst))
        dst.parent.mkdir(parents=True, exist_ok=True)
        tmp = dst.with_name(dst.name + '.copying')
        subprocess.run(['ditto', str(src), str(tmp)], check=True)
        tmp.rename(dst)


def move_workshop_acf(paths, backups):
    src_acf, dst_acf = workshop_acfs(paths)
    if not src_acf.exists() or dst_acf.exists():
        return
    shutil.copy2(src_acf, dst_acf)
    if not paths.dry:
        shutil.move(str(src_acf), str(backups / src_acf.name))
    log('Workshop acf moved to %s (the old copy of the content in the main library can be deleted later)' % dst_acf)


# ---- steps --------------------------------------------------------------------------------------------------------

def patch_appinfo(paths):
    info = AppInfo.load(paths.appinfo)
    if appinfo.patch(info):
        data = info.dump()
        if paths.dry:
            paths.appinfo.write_bytes(data)
        else:
            appinfo.write_steam_file(paths.appinfo, data)
        log('appinfo.vdf patched')
    else:
        log('appinfo.vdf already patched')
    return info.app(APPID)['tree']


def wait_installed(paths, started, change, timeout):
    """Follow Steam until 362890 is fully installed on its target build; repatch and restart when Steam replaces
    the app info (change number `change` when patched) meanwhile."""
    acf = paths.steamapps / ('appmanifest_%d.acf' % APPID)
    deadline, nudged, restarts, seen = time.time() + timeout, False, 0, 0
    while time.time() < deadline:
        time.sleep(15)
        lines = [l for l in log_lines('content_log.txt', started) if 'AppID %d' % APPID in l]
        for line in lines[seen:]:
            log('steam: ' + line)
            if 'update canceled' in line:
                sys.exit('Steam stopped the install; see %s' % (LOGS / 'content_log.txt'))
        seen = len(lines)
        text = acf.read_text(errors='replace') if acf.exists() else ''
        flags = re.search(r'"StateFlags"\s+"(\d+)"', text)
        build = re.search(r'"buildid"\s+"(\d+)"', text)
        target = re.search(r'"TargetBuildID"\s+"(\d+)"', text)
        if flags and flags.group(1) == '4' and build and build.group(1) != '0' and \
                (not target or target.group(1) in ('0', build.group(1))):
            log('Black Mesa is installed (build %s)' % build.group(1))
            return
        if refreshed_since(started, change):
            if restarts == 3:
                sys.exit('Steam keeps replacing the app info; run "steam_real.py repatch" later')
            restarts += 1
            log('Steam refreshed the app info of %d: quit, patch, start again' % APPID)
            quit_steam(paths)
            patch_appinfo(paths)
            change = change_number(paths.appinfo)
            started = start_steam(paths)
            seen = 0
        elif not lines and not nudged and time.time() - started > 300:
            nudged = True
            log('no install activity after 5 minutes: asking Steam to verify (steam://validate/%d)' % APPID)
            subprocess.run(['open', '-g', 'steam://validate/%d' % APPID], capture_output=True)
    sys.exit('the install did not finish within %d minutes; Steam is left running' % (timeout // 60))


def newest_stage():
    stages = sorted(WORK.glob('int*/mac-game/game'), key=lambda p: int(re.sub(r'\D', '', p.parts[-3]) or 0))
    if not stages:
        sys.exit('no intNN/mac-game/game in %s' % WORK)
    return stages[-1]


def setup(args):
    from install import install
    paths = Paths(args.dry_run, clone_dest=True)
    preflight(strict=not paths.dry)
    stage = (args.stage or newest_stage()).resolve()
    tree = AppInfo.load(paths.appinfo).app(APPID)['tree']
    for depot, (gid, manifest, _) in public_manifests(tree).items():
        log('depot %s public manifest %s: %s' % (depot, gid, manifest or 'not in the depot store'))
    stamp = time.strftime('%Y%m%d-%H%M%S')
    backups = paths.dry / 'backups' if paths.dry else WORK / 'steam-backups' / stamp
    backups.mkdir(parents=True, exist_ok=True)
    backup_userdata(paths.dest, backups)
    log('saves and settings cloned to %s' % backups)
    # Steam has no record of this folder or of the Workshop folder yet: these run while it is up
    cloned, kept, left, left_bytes, total = seed(paths.dest, tree)
    log('install folder: %d depot files cloned from the store, %d already right, %d (%.0f MB) left for Steam '
        'to download, %.1f GB in all' % (cloned, kept, left, left_bytes / 1e6, total / 1e9))
    install(stage, paths.dest)
    copy_workshop(paths)
    was_running = steam_running()
    preflight(strict=not paths.dry)
    quit_steam(paths)
    for f in (paths.appinfo, paths.libraryfolders):
        shutil.copy2(f, backups / f.name)
    tree = patch_appinfo(paths)
    write_appmanifest(paths, tree, total)
    add_library_entry(paths, total)
    move_workshop_acf(paths, backups)
    if paths.dry:
        log('dry run done in %s; Steam was not touched%s' % (paths.dry, ' (it is running)' if was_running else ''))
        return
    change = change_number(paths.appinfo)
    started = start_steam(paths)
    wait_installed(paths, started, change, args.timeout)
    log('done: press Play on Black Mesa in Steam')


def repatch(args):
    paths = Paths(args.dry_run)
    if not appinfo.missing(AppInfo.load(paths.appinfo).app(APPID)['tree']):
        log('appinfo.vdf is patched, nothing to do')
        return
    if not preflight(strict=False):
        sys.exit(1)
    was_running = steam_running()
    last = WORK / 'steam-backups/last-repatch'
    if was_running and not paths.dry:
        if last.exists() and time.time() - last.stat().st_mtime < 1200:
            sys.exit('Steam was restarted for a repatch less than 20 minutes ago; not again yet')
        last.parent.mkdir(parents=True, exist_ok=True)
        last.touch()
    quit_steam(paths)
    patch_appinfo(paths)
    if was_running or paths.dry:
        start_steam(paths)


def status(_args):
    info = AppInfo.load(APPINFO)
    gaps = appinfo.missing(info.app(APPID)['tree']) if info.app(APPID) else ['app not in the cache']
    print('appinfo patch: %s' % ('present' if not gaps else 'missing (%s)' % '; '.join(gaps)))
    acf = LIBRARY / 'steamapps' / ('appmanifest_%d.acf' % APPID)
    if acf.exists():
        text = acf.read_text(errors='replace')
        print('install: StateFlags %s, build %s' % (re.search(r'"StateFlags"\s+"(\d+)"', text).group(1),
                                                     re.search(r'"buildid"\s+"(\d+)"', text).group(1)))
    else:
        print('install: no %s' % acf)
    print('Steam: %s; games started by Steam: %s; busy: %s' % (
        'running' if steam_running() else 'not running', steam_games() or 'none', busy_apps() or 'none'))


def agent(args):
    if args.state == 'off':
        subprocess.run(['launchctl', 'bootout', 'gui/%d' % os.getuid(), str(AGENT)], capture_output=True)
        if AGENT.exists():
            AGENT.unlink()
        print('agent removed')
        return
    AGENT_TOOLS.mkdir(parents=True, exist_ok=True)
    for name in ('steam_real.py', 'appinfo.py', 'steamfiles.py', 'install.py', 'bms_mac.sh'):
        shutil.copy2(HERE / name, AGENT_TOOLS / name)
    import plistlib
    AGENT.parent.mkdir(parents=True, exist_ok=True)
    with open(AGENT, 'wb') as f:
        plistlib.dump({'Label': AGENT.stem, 'ProgramArguments': [sys.executable,
                                                                 str(AGENT_TOOLS / 'steam_real.py'), 'repatch'],
                       'WatchPaths': [str(APPINFO)], 'StartInterval': 1800, 'RunAtLoad': True,
                       'StandardOutPath': str(WORK / 'steam-backups/agent.log'),
                       'StandardErrorPath': str(WORK / 'steam-backups/agent.log')}, f)
    subprocess.run(['launchctl', 'bootout', 'gui/%d' % os.getuid(), str(AGENT)], capture_output=True)
    subprocess.run(['launchctl', 'bootstrap', 'gui/%d' % os.getuid(), str(AGENT)], check=True)
    print('agent on: %s runs %s repatch' % (AGENT, AGENT_TOOLS / 'steam_real.py'))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest='command', required=True)
    p = sub.add_parser('setup')
    p.add_argument('--stage', type=Path)
    p.add_argument('--dry-run', type=Path)
    p.add_argument('--timeout', type=int, default=4 * 3600)
    p.set_defaults(run=setup)
    p = sub.add_parser('repatch')
    p.add_argument('--dry-run', type=Path)
    p.set_defaults(run=repatch)
    sub.add_parser('status').set_defaults(run=status)
    p = sub.add_parser('agent')
    p.add_argument('state', choices=('on', 'off'))
    p.set_defaults(run=agent)
    args = parser.parse_args()
    args.run(args)


if __name__ == '__main__':
    main()
