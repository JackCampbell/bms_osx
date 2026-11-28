# Sourced by the wrappers: sets $parity_python to a venv with Pillow and numpy, creating it once.
parity_venv=${PARITY_VENV:-/Volumes/Expansion/mac-ports/blackmesa-work/bms-metal-parity/venv}
parity_python="$parity_venv/bin/python"
if ! "$parity_python" -c 'import PIL, numpy' >/dev/null 2>&1; then
  echo "creating $parity_venv" >&2
  python3 -m venv "$parity_venv" &&
    "$parity_venv/bin/pip" install -q -r "$(cd "$(dirname "$0")" && pwd)/requirements.txt" || exit 1
fi
