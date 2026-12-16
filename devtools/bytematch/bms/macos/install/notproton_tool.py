#!/usr/bin/env python3
"""Black Mesa (native macOS) as a Steam Play tool, for Steam with NotProton (github.com/NotProtonNot/NotProton).

usage: notproton_tool.py install [--tools DIR]
       notproton_tool.py map
       notproton_tool.py status
       notproton_tool.py uninstall [--tools DIR]

install    write the tool, without a build, to Steam's compatibilitytools.d (Steam picks it up at its next start);
           `waf install --destdir=<compatibilitytools.d>/blackmesa_native` writes it with the build
map        make it Black Mesa's compatibility tool (CompatToolMapping in config/config.vdf, which needs Steam quit:
           Steam is quit and started again in the background) and turn off steam_real.py's repatch agent
status     the tool, the mapping and NotProton
uninstall  remove the tool (and the mapping, Steam quit and started again)

Steam for Mac has Linux Steam's compatibility-tool support, switched off; NotProton switches it on. With this tool
chosen for Black Mesa, Steam installs the Windows release (the shared content and language depots plus 227 MB of
Windows binaries we never use) and Play on Black Mesa's own entry runs the tool: run <verb> <bms.exe> <args>. The
tool copies the Mac build it carries (<tool>/game) into the install folder, then starts bms_mac.sh there with
Steam's arguments, minus the Windows-only ones. Steam leaves files that are not in its depots alone, and the copy
is repeated at every launch, so Steam repairs and updates never remove the Mac build.
Black Mesa Dedicated Server (346680) runs srcds_mac.sh from its own install folder. Anything else
Steam runs through it (DirectX and VC++ installers) exits 0 at once. Achievements, Workshop, Cloud (gameinstall
/bms/save), playtime and the overlay go through the real entry, and Valve's app info stays untouched: no appinfo.vdf
patch, no agent, no restarts. This is how DOOM Eternal Recomp's NightSight Recomp tool works.
"""
import argparse
import re
import shutil
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from steamfiles import STEAM, steam_running  # noqa: E402

APPID = '362890'
SERVER_APPID = '346680'
TOOL_ID = 'blackmesa_native'
DISPLAY = 'Black Mesa (native macOS)'
TOOLS = STEAM / 'compatibilitytools.d'
CONFIG = STEAM / 'config/config.vdf'
NOTPROTON = Path.home() / 'Library/Application Support/notproton'

DECLARATION = '''"compatibilitytools"
{
  "compat_tools"
  {
    "%s"
    {
      "install_path" "."
      "display_name" "%s"
      "from_oslist" "windows"
      "to_oslist" "macos"
    }
  }
}
''' % (TOOL_ID, DISPLAY)

MANIFEST = '''"manifest"
{
  "version" "2"
  "commandline" "/run %verb%"
}
'''

# A shell script is enough: macOS strips DYLD_* when Steam starts /bin/sh, and bms_mac.sh puts Steam's overlay back
# from STEAM_DYLD_INSERT_LIBRARIES, as it does for a native launch.
RUN = r'''#!/bin/sh
# Black Mesa (native macOS) Steam Play tool. Steam runs: run <verb> <Windows exe> [arguments], SteamAppId set.
log="$HOME/Library/Logs/%(id)s.log"
mkdir -p "${log%%/*}" 2>/dev/null
verb=${1-}
[ $# -gt 0 ] && shift
case $verb in
  getcompatpath|getnativepath) printf '%%s\n' "${1-}"; exit 0 ;;
  run|waitforexitandrun|waitforexit) ;;
  *) exit 0 ;;
esac
exe=${1-}
[ $# -gt 0 ] && shift
tool=$(cd "$(dirname "$0")" && pwd)
# Server launch arguments may contain passwords. Log only the executable.
echo "$(date '+%%F %%T') app ${SteamAppId-?} $verb $exe" >> "$log"

# Redistributable installers and helpers are not the game.
case $(basename "$exe" | tr '[:upper:]' '[:lower:]') in
  bms.exe) app=%(appid)s; launcher=bms_mac.sh; install_args= ;;
  srcds.exe) app=%(server_appid)s; launcher=srcds_mac.sh; install_args=" (--bms-dedicated)" ;;
  *) echo "  not the game, skipped" >> "$log"; exit 0 ;;
esac
if [ "${SteamAppId-$app}" != "$app" ]; then
  echo "  app $SteamAppId does not match $exe" >> "$log"
  exit 1
fi

game=${STEAM_COMPAT_INSTALL_PATH:-$(dirname "$exe")}
# The game's Mac build travels with this tool. Copy what changed into the install folder, where the game's files are.
if [ "$app" = %(appid)s ] && [ -x "$tool/game/bms_osx" ]; then
  if ! rsync -rlpt "$tool/game/" "$game/" >> "$log" 2>&1; then
    echo "  copying $tool/game to $game failed" >> "$log"
    exit 1
  fi
fi
if [ ! -x "$game/$launcher" ]; then
  echo "  $game/$launcher missing. Install the Mac build$install_args" >> "$log"
  exit 1
fi

# The Windows launch entries' D3D and DXVK switches mean nothing here.
has_game=false
n=$#
while [ $n -gt 0 ]; do
  a=$1
  shift
  n=$((n - 1))
  case $a in
    -disabledxvk|-forceuid3d9) ;;
    -game) has_game=true; set -- "$@" "$a" ;;
    *) set -- "$@" "$a" ;;
  esac
done
# Older Mac launchers rely on the tool to select the base game.
if [ "$has_game" = false ]; then
  set -- -game bms "$@"
fi
echo "  $launcher" >> "$log"
cd "$game" || exit 1
exec "./$launcher" "$@"
''' % {'id': TOOL_ID, 'appid': APPID, 'server_appid': SERVER_APPID}


def write_tool(tool):
    tool.mkdir(parents=True, exist_ok=True)
    (tool / 'compatibilitytool.vdf').write_text(DECLARATION)
    (tool / 'toolmanifest.vdf').write_text(MANIFEST)
    (tool / 'run').write_text(RUN)
    (tool / 'run').chmod(0o755)


def install(tools):
    write_tool(tools / TOOL_ID)
    print('tool written: %s (Steam lists it after its next start, with NotProton loaded)' % (tools / TOOL_ID))


# ---- config.vdf: a targeted edit; the file has escaped strings the simple parser in steamfiles does not handle ----

def block_end(text, i):
    """Index just past the '}' closing the block whose '{' is at i, skipping quoted strings."""
    depth = 0
    while i < len(text):
        c = text[i]
        if c == '"':
            i += 1
            while text[i] != '"':
                i += 2 if text[i] == '\\' else 1
        elif c == '{':
            depth += 1
        elif c == '}':
            depth -= 1
            if depth == 0:
                return i + 1
        i += 1
    raise ValueError('config.vdf: unbalanced braces')


def key_block(text, key, start, end):
    """(open brace, end) of the '"key" {' block directly inside text[start:end], or None."""
    pos = start
    while True:
        m = re.compile(r'"%s"\s*\{' % re.escape(key)).search(text, pos, end)
        if not m:
            return None
        brace = m.end() - 1
        # only a direct child: no unclosed block between start and the key
        if text.count('{', start, m.start()) - text.count('}', start, m.start()) == 0:
            return brace, block_end(text, brace)
        pos = m.end()


def steam_block(text):
    span = (0, len(text))
    for key in ('InstallConfigStore', 'Software', 'Valve', 'Steam'):
        found = key_block(text, key, *span)
        if not found:
            raise SystemExit('config.vdf: no %s block' % key)
        span = (found[0] + 1, found[1] - 1)
    return span


def entry(pad):
    return ('%s"%s"\n%s{\n%s\t"name"\t\t"%s"\n%s\t"config"\t\t""\n%s\t"priority"\t\t"250"\n%s}\n'
            % (pad, APPID, pad, pad, TOOL_ID, pad, pad, pad))


def set_mapping(text, on):
    start, end = steam_block(text)
    mapping = key_block(text, 'CompatToolMapping', start, end)
    if mapping is None:
        if not on:
            return text
        pad = '\t' * 4
        block = '%s"CompatToolMapping"\n%s{\n%s%s}\n' % (pad, pad, entry(pad + '\t'), pad)
        return text[:start + 1] + block + text[start + 1:]  # start is the '{', followed by its newline
    m_start, m_end = mapping[0] + 1, mapping[1] - 1
    app = key_block(text, APPID, m_start, m_end)
    if app is not None:
        line = text.rfind('\n', 0, text.rfind('"%s"' % APPID, m_start, app[0])) + 1
        tail = app[1] + 1 if text[app[1]:app[1] + 1] == '\n' else app[1]
        text = text[:line] + text[tail:]
        m_end -= tail - line
    if on:
        pad = '\t' * 5
        close = text.rfind('\n', 0, m_end) + 1
        text = text[:close] + entry(pad) + text[close:]
    return text


def mapped(text):
    start, end = steam_block(text)
    mapping = key_block(text, 'CompatToolMapping', start, end)
    app = mapping and key_block(text, APPID, mapping[0] + 1, mapping[1] - 1)
    if not app:
        return None
    m = re.search(r'"name"\s*"([^"]*)"', text[app[0]:app[1]])
    return m and m.group(1)


def with_steam_quit(change):
    import steam_real
    paths = steam_real.Paths(None)
    steam_real.preflight()
    was_running = steam_running()
    steam_real.quit_steam(paths)
    change()
    if was_running:
        steam_real.start_steam(paths)


def remap(on):
    def change():
        text = CONFIG.read_text()
        shutil.copy2(CONFIG, CONFIG.with_name('config.vdf.before-%s' % TOOL_ID))
        new = set_mapping(text, on)
        if new != text:
            CONFIG.write_text(new)
        print('Black Mesa compatibility tool: %s' % (mapped(new) or 'none'))
    with_steam_quit(change)


def cmd_map(_args):
    if not (TOOLS / TOOL_ID / 'run').exists():
        install(TOOLS)
    remap(True)
    import subprocess
    subprocess.run([sys.executable, str(HERE / 'steam_real.py'), 'agent', 'off'], check=False)
    print('the appinfo.vdf patch is no longer needed; Steam drops it at Valve\'s next app info change')


def cmd_status(_args):
    tool = TOOLS / TOOL_ID
    print('tool: %s' % ('installed at %s' % tool if (tool / 'run').exists() else 'not installed'))
    print('Black Mesa mapped to: %s' % (mapped(CONFIG.read_text()) or 'nothing'))
    print('NotProton: %s' % ('installed' if (NOTPROTON / 'plugin-host.dylib').exists() or NOTPROTON.is_dir()
                             else 'not found (Steam ignores the tool without it)'))


def cmd_uninstall(args):
    if mapped(CONFIG.read_text()) == TOOL_ID:
        remap(False)
    shutil.rmtree(args.tools / TOOL_ID, ignore_errors=True)
    print('tool removed')


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest='command', required=True)
    for name, run in (('install', lambda a: install(a.tools)), ('map', cmd_map), ('status', cmd_status),
                      ('uninstall', cmd_uninstall)):
        p = sub.add_parser(name)
        p.add_argument('--tools', type=Path, default=TOOLS)
        p.set_defaults(run=run)
    args = parser.parse_args()
    args.run(args)


if __name__ == '__main__':
    main()
