#!/usr/bin/env python3
"""Give Black Mesa (app 362890) a macOS entry in Steam's app info cache, so the macOS Steam client installs,
updates and plays it.

usage: appinfo.py check  [--file F]
       appinfo.py patch  [--file F] [--out F2]
       appinfo.py verify ORIGINAL PATCHED

  check   exit 0 when the patch is present, 1 when Steam's app info lacks it (Steam refreshed 362890), 2 when the
          app is not in the cache at all
  patch   apply the patch (idempotent). Writing Steam's own file needs Steam quit; the file is backed up first.
  verify  prove PATCHED is ORIGINAL plus the patch: every other app byte-identical, all hashes valid, re-patching
          changes nothing
  F defaults to ~/Library/Application Support/Steam/appcache/appinfo.vdf.

The patch, modelled on HL2's macOS entry (hl2.sh, config/oslist macos):
  common/oslist             gains macos
  config/launch/N           executable bms_mac.sh, arguments "-game bms -steam", oslist macos, "Black Mesa"
  depots/362892 (Linux bin) config/oslist linux,macos: the Mac client installs and updates the same depots as
                            Linux (362891 shared, 362892, 362895 English voices) and never removes 362892
  depots/362893             removed: an empty macOS placeholder without manifests
Steam keeps the edit until Valve's app info for 362890 changes (its change number goes up, roughly daily), then
overwrites it in memory and on disk; check finds that and steam_real.py --repatch puts it back.
"""
import argparse
import shutil
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from steamfiles import APPINFO, MAP, STRING, AppInfo, find, steam_running  # noqa: E402

APPID = 362890
EXECUTABLE = 'bms_mac.sh'
ARGUMENTS = '-game bms -steam'
DESCRIPTION = 'Black Mesa'
SHARED_LINUX_DEPOT = '362892'
MAC_PLACEHOLDER_DEPOT = '362893'
# on the internal disk: the agent runs from launchd, which may not open files on external volumes
AGENT_HOME = Path.home() / 'Library/Application Support/bms-steamreal'
BACKUPS = AGENT_HOME / 'appinfo-backups'


def launch_entry():
    return [[STRING, 'executable', EXECUTABLE], [STRING, 'arguments', ARGUMENTS],
            [MAP, 'config', [[STRING, 'oslist', 'macos']]],
            [MAP, 'description_loc', [[STRING, 'english', DESCRIPTION]]], [STRING, 'description', DESCRIPTION]]


def oslist_has(entry, name):
    return entry is not None and name in entry[2].split(',')


def missing(tree):
    """What the patch would still change, as short strings (empty when the patch is present)."""
    out = []
    if not oslist_has(find(tree, 'appinfo', 'common', 'oslist'), 'macos'):
        out.append('common/oslist lacks macos')
    launch = find(tree, 'appinfo', 'config', 'launch')
    ours = [e for e in (launch[2] if launch else []) if find(e[2], 'executable') and
            find(e[2], 'executable')[2] == EXECUTABLE]
    if not ours or ours[0][2] != launch_entry():
        out.append('config/launch has no %s entry' % EXECUTABLE)
    if not oslist_has(find(tree, 'appinfo', 'depots', SHARED_LINUX_DEPOT, 'config', 'oslist'), 'macos'):
        out.append('depot %s is Linux-only' % SHARED_LINUX_DEPOT)
    if find(tree, 'appinfo', 'depots', MAC_PLACEHOLDER_DEPOT):
        out.append('depot %s (empty macOS placeholder) present' % MAC_PLACEHOLDER_DEPOT)
    return out


def patched(tree):
    """A patched copy of an app's tree."""
    import copy
    tree = copy.deepcopy(tree)
    oslist = find(tree, 'appinfo', 'common', 'oslist')
    if oslist is None:
        find(tree, 'appinfo', 'common')[2].append([STRING, 'oslist', 'macos'])
    elif not oslist_has(oslist, 'macos'):
        oslist[2] = ','.join([s for s in oslist[2].split(',') if s] + ['macos'])
    config = find(tree, 'appinfo', 'config')
    launch = find(tree, 'appinfo', 'config', 'launch')
    if launch is None:
        launch = [MAP, 'launch', []]
        config[2].insert(0, launch)
    launch[2][:] = [e for e in launch[2] if not (find(e[2], 'executable') and
                                                  find(e[2], 'executable')[2] == EXECUTABLE)]
    used = {e[1] for e in launch[2]}
    key = next(str(n) for n in range(1000) if str(n) not in used)
    launch[2].append([MAP, key, launch_entry()])
    launch[2].sort(key=lambda e: int(e[1]) if e[1].isdigit() else 1 << 30)
    depot = find(tree, 'appinfo', 'depots', SHARED_LINUX_DEPOT)
    depot_os = find(depot[2], 'config', 'oslist')
    if not oslist_has(depot_os, 'macos'):
        depot_os[2] = ','.join([s for s in depot_os[2].split(',') if s] + ['macos'])
    depots = find(tree, 'appinfo', 'depots')
    depots[2][:] = [e for e in depots[2] if e[1] != MAC_PLACEHOLDER_DEPOT]
    return tree


def patch(info):
    """Patch app 362890 in an AppInfo; returns False when it was already patched."""
    app = info.app(APPID)
    if app is None:
        raise SystemExit('app %d is not in the app info cache: open its page in Steam once' % APPID)
    if not missing(app['tree']):
        return False
    info.set_tree(app, patched(app['tree']))
    return True


def write_steam_file(path, data):
    """Back up and replace Steam's appinfo.vdf; only while Steam is quit."""
    if steam_running():
        raise SystemExit('Steam is running: it keeps the app info in memory and would overwrite the patch')
    BACKUPS.mkdir(parents=True, exist_ok=True)
    backup = BACKUPS / ('appinfo.vdf.%s' % time.strftime('%Y%m%d-%H%M%S'))
    shutil.copy2(path, backup)
    for old in sorted(BACKUPS.glob('appinfo.vdf.*'))[:-5]:
        old.unlink()
    tmp = path.with_name(path.name + '.patching')
    tmp.write_bytes(data)
    shutil.copymode(path, tmp)
    tmp.replace(path)
    return backup


def verify(original, patched_path):
    a, b = AppInfo.load(original), AppInfo.load(patched_path)  # loading checks every app's size and binary SHA-1
    assert [x['appid'] for x in a.apps] == [x['appid'] for x in b.apps], 'app list differs'
    for x, y in zip(a.apps, b.apps):
        if x['appid'] == APPID:
            assert not missing(y['tree']), missing(y['tree'])
            assert y['tree'] == patched(x['tree']), 'patched app differs from the patch'
            assert x['header'][:16] == y['header'][:16] and x['header'][36:40] == y['header'][36:40]
        else:
            assert x['header'] == y['header'] and x['raw'] == y['raw'], 'app %d changed' % x['appid']
            assert a.encode_tree(x['tree']) == x['raw'], 'app %d does not re-encode identically' % x['appid']
    assert b.strings[:len(a.strings)] == a.strings, 'string table reordered'
    again = AppInfo.load(patched_path)
    assert not patch(again) and again.dump() == Path(patched_path).read_bytes(), 'patch is not idempotent'
    return len(a.apps), len(b.strings) - len(a.strings)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('action', choices=('check', 'patch', 'verify'))
    parser.add_argument('files', nargs='*', type=Path)
    parser.add_argument('--file', type=Path, default=APPINFO)
    parser.add_argument('--out', type=Path)
    args = parser.parse_args()
    if args.action == 'verify':
        if len(args.files) != 2:
            parser.error('verify takes ORIGINAL PATCHED')
        apps, added = verify(*args.files)
        print('verified: %d apps, only %d changed, %d strings added, re-patch is a no-op' % (apps, APPID, added))
        return
    info = AppInfo.load(args.file)
    app = info.app(APPID)
    if app is None:
        print('app %d is not in %s' % (APPID, args.file))
        sys.exit(2)
    if args.action == 'check':
        gaps = missing(app['tree'])
        print('patched' if not gaps else 'not patched: ' + '; '.join(gaps))
        sys.exit(1 if gaps else 0)
    changed = patch(info)
    out = args.out or args.file
    if not changed and out == args.file:
        print('already patched: %s' % args.file)
        return
    data = info.dump()
    if out.resolve() == APPINFO.resolve():
        print('backup: %s' % write_steam_file(out, data))
    else:
        out.write_bytes(data)
    print('patched app %d -> %s' % (APPID, out))


if __name__ == '__main__':
    main()
