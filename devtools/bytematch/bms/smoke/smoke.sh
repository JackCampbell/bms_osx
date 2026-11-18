#!/bin/sh
# Headless Black Mesa dedicated-server smoke test.
#   smoke.sh [--override <dir-with-rebuilt-.so>] [--out DIR] [--steps FILE]
#            [--map MAP] [--keep-core] [--timeout S] [-- extra srcds args]
# Exit status 0 on PASS, 1 on FAIL. See README.md.
exec python3 "$(dirname "$0")/smoke.py" "$@"
