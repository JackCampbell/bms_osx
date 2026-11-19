#!/usr/bin/env python3
"""Write the Steamworks SDK 1.52 headers Black Mesa build 26713286 uses into public/steam/.

Retail engine_srv requests SteamClient020, SteamGameServer014, SteamUtils010, SteamNetworking006,
STEAMHTTP_INTERFACE_VERSION003 and STEAMUGC_INTERFACE_VERSION015: exactly SDK 1.52. The source is
the gbe_fork repo's sdk_includes at its "SDK 1.52" commit, with the emulator's own edits undone
(found by comparing its 1.60 copies with Valve's 1.60 headers in the HL2 tree):
  CRLF/BOM, STEAM_WIN32 for _WIN32, includes of versioned interface headers, the S_API_EXPORT
  linkage block, steam_bool, a C-linkage SteamGameServer_Init declaration, un-deprecated
  ISteamGameServer::SendUser* names, and m_pSteamApps in CSteamGameServerAPIContext (retail
  CSteam3Server zeroes an 8-pointer context and initialises exactly those 8 accessors).
CSteamAPIContext also drops m_pSteamTV: retail's is 23 pointers (0x5c bytes) in GameUI.so and
GameUI2.so (bms-ui-r2).
Unversioned headers only; files 1.52 lacks are kept.

usage: steamworks152.py [--gbe /Volumes/Storage/sco/gbe_fork] [--out public/steam]
"""
import argparse, io, os, re, subprocess, tarfile

COMMIT = '98b149b9'


def fix(name, s):
    s = s.replace('\r', '')
    if s.startswith('\ufeff'):
        s = s[1:]
    s = s.replace('STEAM_WIN32', '_WIN32')
    s = re.sub(r'^#include "isteam[a-z]+0\d\d\.h"\n', '', s, flags=re.M)
    s = re.sub(r'/\*\nfor some dumb reason.*?\*/\ntypedef unsigned steam_bool;\n', '', s, flags=re.S)
    s = s.replace('steam_bool', 'bool')
    if name == 'steam_api_common.h':
        s = s.replace('#ifdef _WIN32\n#pragma once\n#endif\n\n#include "steamtypes.h"', '#include "steamtypes.h"')
        s = s.replace('S_API_EXPORT', 'S_API').replace('#elif defined( GNUC )', '#elif defined( __GNUC__ )')
        s = re.sub(r'#ifdef STEAM_API_EXPORTS\n#ifdef STEAM_API_FUNCTIONS_IMPL\n.*?#else\n#define S_API S_API\n#endif\n\n', '', s, flags=re.S)
    if name == 'steam_gameserver.h':
        s = s.replace('#ifndef STEAM_API_EXPORTS\nS_API bool SteamGameServer_Init( uint32 unIP, uint16 usSteamPort, uint16 usGamePort, uint16 usQueryPort, EServerMode eServerMode, const char *pchVersionString );\n#endif\n', '')
        s = s.replace('\tm_pSteamApps = ::SteamGameServerApps();\n', '')
        s = s.replace(' || !m_pSteamUGC || !m_pSteamApps )', ' || !m_pSteamUGC )')
    if name == 'steam_api_internal.h':
        i = s.index('class CSteamGameServerAPIContext')
        h = s[:i]
        h = re.sub(r'\tISteamTV\*\t+SteamTV\(\) const\t+\{ return m_pSteamTV; \}\n', '', h, count=1)
        h = re.sub(r'\tISteamTV\t+\*m_pSteamTV;\n', '', h, count=1)
        s = h + s[i:]
        i = s.index('class CSteamGameServerAPIContext')
        t = s[i:]
        t = re.sub(r'\tISteamApps \*SteamApps\(\) const\t+\{ return m_pSteamApps; \}\n', '', t, count=1)
        t = re.sub(r'\tISteamApps\t+\*m_pSteamApps;\n', '', t, count=1)
        s = s[:i] + t
    if name == 'isteamgameserver.h':
        for m in ('SendUserConnectAndAuthenticate', 'SendUserDisconnect'):
            s = re.sub(r'\t//(virtual [^\n]*\b%s_DEPRECATED\([^\n]*)\n\tvirtual [^\n]*\b%s\([^\n]*\n' % (m, m), r'\t\1\n', s)
    return s


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--gbe', default='/Volumes/Storage/sco/gbe_fork')
    root = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..', '..'))
    ap.add_argument('--out', default=os.path.join(root, 'public', 'steam'))
    a = ap.parse_args()
    tar = subprocess.run(['git', '-C', a.gbe, 'archive', COMMIT, 'sdk_includes'], check=True, capture_output=True).stdout
    n = 0
    with tarfile.open(fileobj=io.BytesIO(tar)) as tf:
        for m in tf.getmembers():
            name = os.path.basename(m.name)
            if not m.isfile() or not name.endswith('.h') or re.search(r'\d{3}\.h$', name):
                continue
            s = tf.extractfile(m).read().decode('latin-1')
            with open(os.path.join(a.out, name), 'w', encoding='latin-1', newline='\n') as f:
                f.write(fix(name, s))
            n += 1
    print(f'{n} headers written to {a.out}')


if __name__ == '__main__':
    main()
