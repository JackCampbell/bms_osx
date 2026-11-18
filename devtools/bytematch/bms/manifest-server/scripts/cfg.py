"""Paths shared by the server manifest scripts."""
import os

DEPOT = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286'
SRV = f'{DEPOT}/bms/bin/server_srv.so'
STRIPPED = f'{DEPOT}/bms/bin/server.so'

HERE = os.path.dirname(os.path.abspath(__file__))
LANE = os.path.dirname(HERE)                       # devtools/bytematch/bms/manifest-server
REPO = os.path.abspath(os.path.join(LANE, '..', '..', '..', '..'))

SCRATCH = os.environ.get('MS_SCRATCH', '/Volumes/Storage/sco/bms-survey/manifest-server-scratch')
WORK = os.environ.get('MS_WORK', '/Volumes/Expansion/mac-ports/blackmesa-work/manifest-server')
TREES = f'{WORK}/trees'

# source trees indexed with libclang: name -> (root that contains game/, public/, tier1/ ..., git origin note)
SDK_GIT = '/Volumes/Storage/sco/source-sdk-2013'
SDK_REV = '0d8dceea'
SDK_ROOT = f'{TREES}/sdk_mp/mp/src'
LEAK_ROOT = '/Users/yashsingh/p/sco/source-engine-2018-hl2_src'

# symbol-recovery survey (srv -> stripped twin port); imported read-only
SYMBOLS = '/Volumes/Storage/sco/bms-survey/symbols'

LLVM = '/opt/homebrew/opt/llvm'


def scratch(*p):
    os.makedirs(SCRATCH, exist_ok=True)
    return os.path.join(SCRATCH, *p)
