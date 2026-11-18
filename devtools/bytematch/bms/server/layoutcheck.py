#!/usr/bin/env python3
"""Run the layouts lane's check_layouts.py on the server context with server_bms.vpc's defines.

usage: layoutcheck.py [check_layouts.py args]   (default: --context server)
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'layouts'))
import check_layouts  # noqa: E402
import srclayouts  # noqa: E402

tree = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
if os.path.exists(os.path.join(tree, 'game', 'server', 'server_bms.vpc')):
    srclayouts.CONTEXTS['server'].update(vpc='game/server/server_bms.vpc', drop=[])
if '--context' not in sys.argv:
    sys.argv[1:1] = ['--context', 'server']
sys.exit(check_layouts.main())
