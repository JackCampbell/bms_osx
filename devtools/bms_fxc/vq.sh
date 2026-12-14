#!/bin/sh
# vq.sh NAME FXC [NAME FXC ...]: quick full verify of pairs, one line each (sources relative to materialsystem/stdshaders)
HERE=$(cd "$(dirname "$0")" && pwd)
while [ $# -ge 2 ]; do
    python3 "$HERE/verify.py" "$1" "$HERE/../../materialsystem/stdshaders/$2" --jobs ${JOBS:-4} --show 1 2>/dev/null | grep -v '^$' | tail -${LINES_SHOWN:-1}
    shift 2
done
