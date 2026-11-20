"""Run a round-2 symbol script with the round-3 settings (r3env.py).

usage: python r3run.py link <module>... | all       cref.py link into $WORK/cref/r3c/
       python r3run.py lnx <module>... | all        run_lnx.py into the staging dir $WORK/out/
       python r3run.py calib [<module>...]          calib.py on the staging dir"""
import sys
import r3env

cmd, args = sys.argv[1], sys.argv[2:]
mods = r3env.MODULES if args == ['all'] else args
if cmd == 'link':
    import os, subprocess
    import cref
    # cref.link's containers carry no name; name them with this lane's prefix
    real = subprocess.run

    def run(argv, *a, **k):
        if argv[:2] == ['docker', 'run']:
            mod = os.path.basename(argv[-1])[len('link_'):-len('.sh')]
            argv = argv[:2] + ['--name', f'bms-sym3-link-{mod}-{os.getpid()}', '--cpus', '2'] + argv[2:]
        return real(argv, *a, **k)
    subprocess.run = run
    os.makedirs(cref.ROOT, exist_ok=True)
    cref.link([m for m in mods if m in r3env.bmscfg.CREF])
elif cmd == 'lnx':
    import r3stages  # noqa: F401  (cref-exact-order stage)
    import run_lnx
    run_lnx.main(mods)
elif cmd == 'calib':
    import calib
    calib.main(args)
else:
    sys.exit(__doc__)
