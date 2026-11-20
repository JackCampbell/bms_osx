"""Round-3 settings for the round-2 symbol scripts in ../symbols (imported unchanged).

Importing this module sets the environment the round-2 scripts read (work dir, cache, staging output,
compiled-reference variant) and patches bmscfg.CREF for the round-3 compiled references: client.so
from client_bms.vpc (retail TU set and link order) and GameUI2 from Crowbar's gameui2 project."""
import os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
SYM = os.path.join(HERE, '..', 'symbols')
WORK = '/Volumes/Expansion/mac-ports/blackmesa-work/symbols-r3'
PUBLISHED = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286'
os.environ.setdefault('BMS_SYMBOLS_WORK', WORK)
os.environ.setdefault('BMS_SYMBOLS_CACHE', os.path.join(WORK, 'cache'))
os.environ.setdefault('BMS_SYMBOLS_OUT', os.path.join(WORK, 'out'))
os.environ.setdefault('CREF_VAR', 'r3c')
os.environ.setdefault('IMAGE', 'registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0')
sys.path.insert(0, os.path.abspath(SYM))

import bmscfg  # noqa: E402
import cref  # noqa: E402

bmscfg.CREF['client'] = ('game/client', 'client_linux32_bms.mak')
bmscfg.CREF['GameUI2'] = ('gameui2', 'GameUI2_linux32.mak')

# Crowbar's GameUI2 source is still partial, so library code retail calls is missing from a normal link:
# link its archives whole (round 2 used every library whole and nothing else).
WHOLE_ARCHIVE = {'GameUI2'}

if not getattr(cref, '_r3_patched', False):
    _parse = cref.parse

    def _parse_once(root, projdir, mak):
        """gen_makefiles.sh makefiles carry two configuration blocks, so every object is listed twice."""
        p = _parse(root, projdir, mak)
        p['objs'] = list(dict.fromkeys(p['objs']))
        p['libs'] = list(dict.fromkeys(p['libs']))
        return p

    cref.parse = _parse_once

    _link_script = cref.link_script

    def _link_script_multi(mod, libidx):
        """Objects from several lanes can define one symbol twice (a lane moved code to a new file while
        the client-r2 makefile still lists the old one); the reference keeps the first."""
        sh, have, want = _link_script(mod, libidx)
        if '--allow-multiple-definition' not in sh:
            sh = sh.replace(' -static-libgcc ', ' -Wl,--allow-multiple-definition -static-libgcc ')
        if mod in WHOLE_ARCHIVE:
            sh = sh.replace('-Wl,--start-group', '-Wl,--whole-archive').replace('-Wl,--end-group',
                                                                                 '-Wl,--no-whole-archive')
        return sh, have, want

    cref.link_script = _link_script_multi
    cref._r3_patched = True

# Modules this round rebuilds: stripped retail modules without a complete _srv twin port.
MODULES = ['client', 'engine', 'GameUI', 'GameUI2', 'ServerBrowser', 'vgui2', 'vguimatsurface', 'inputsystem',
           'launcher', 'filesystem_stdio', 'shaderapidx9', 'stdshader_dx9', 'stdshader_dbg', 'libtogl', 'replay',
           'BlackMesaUI']
