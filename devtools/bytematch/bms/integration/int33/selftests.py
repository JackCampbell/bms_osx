#!/usr/bin/env python3
"""Integration 33: tometal's device-creation self-tests on the staged game, one background Metal game.

usage: selftests.py <int33-dir> <user bms folder (read)>
A new private stage <int33-dir>/s-selftest (empty Metal cache, so probe 2's draw finds no built pipeline) with the
user's settings runs -mtl_test_rv4_emptypass (lane bms-metal-rv4: a read of a multisampled target whose open pass
drew nothing), -mtl_test_lazyresolve and -mtl_test_prewait, and quits once the menu's background map is up. Results:
<int33-dir>/evidence/selftests/. The stage and its cache are removed afterwards.
"""
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.dont_write_bytecode = True
sys.path[:0] = [str(HERE), str(HERE.parent / 'int23')]
import probe  # noqa: E402
import identity  # noqa: E402
import seed  # noqa: E402

TESTS = ['-mtl_test_rv4_emptypass', '-mtl_test_lazyresolve', '-mtl_test_prewait']


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    root, user = (Path(a).resolve() for a in sys.argv[1:3])
    stage, out = root / 's-selftest', root / 'evidence/selftests'
    seed.clone(identity.source(root), stage)
    seed.user_data(stage, user, None)
    cache = seed.metal_cache(stage)
    assert not cache.exists(), cache
    identifier = probe.test_identifier(stage)
    assert identifier in (stage / 'bms_osx').read_bytes() and b'com.crowbarcollective.blackmesa\0' not in (stage / 'bms_osx').read_bytes()
    # BMS runs skill_manifest.cfg on every map load: the quit comes after the menu's background map has loaded. A quit
    # sent before that load is replaced by it, and the game stays at the menu.
    probe.private_copy(stage / 'bms/cfg/skill_manifest.cfg', 'selftest_hook\n')
    (stage / 'bms/cfg/selftest.cfg').write_text(
        'alias selftest_hook "alias selftest_hook selftest_none; wait 900; echo SELFTEST_DONE; quit"\n'
        'alias selftest_none ""\n')
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    command = [str(probe.LAUNCH), str(stage), '-metal'] + TESTS + ['+engine_no_focus_sleep', '0', '+exec', 'selftest']
    load = os.getloadavg()
    with open(out / 'stdout.log', 'wb') as stream:
        game = subprocess.Popen(command, stdout=stream, stderr=subprocess.STDOUT, start_new_session=True,
                                env=dict(os.environ, BMS_STEAMSTUB='1'))
        try:
            code = game.wait(timeout=600)
        except subprocess.TimeoutExpired:
            game.kill()
            code = 'timeout %s' % game.wait()
    text = (out / 'stdout.log').read_text(errors='replace')
    log = stage / 'bms/console.log'
    if log.is_file():
        shutil.copy2(log, out / 'console.log')
        text += log.read_text(errors='replace')
    lines = sorted(set(re.findall(r'^.*(?:rv4 empty pass probe|lazy ?resolve|pre-?wait|[Tt]est.*(?:pass|fail)).*$', text, re.M | re.I)))
    result = dict(exit=code, load=round(load[0], 1), identifier=identifier.decode(), lines=lines,
                  done='SELFTEST_DONE' in text, suppressed=re.findall(r'.*\[nofocus\] suppressed.*', text),
                  renderer=sorted(set(re.findall(r'^Renderer: .*$', text, re.M))))
    (out / 'result.json').write_text(json.dumps(result, indent=1))
    print(json.dumps(result, indent=1))
    shutil.rmtree(stage)
    shutil.rmtree(cache, ignore_errors=True)


if __name__ == '__main__':
    main()
