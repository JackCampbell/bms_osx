#!/bin/sh
# usage: capture.sh <stage> <outdir> [--scenes a,b] [options] -- <extra launch args>
here=$(cd "$(dirname "$0")" && pwd)
. "$here/venv.sh"
PYTHONDONTWRITEBYTECODE=1 exec "$parity_python" "$here/capture.py" "$@"
