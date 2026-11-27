#!/bin/bash
# Queue a one-shot console action in a private background stage.
# Start the game's cfg with these lines before queuing any actions:
#   alias r8_poll "exec r8_action; wait 180; r8_poll"
#   r8_poll
# Start with an empty bms/cfg/r8_action.cfg. Queue index 0 first and increment
# after the previous action has started. The game polls files through exec.
# Use servers that allow wait. For separate processes on 127.0.0.1, set
# net_usesocketsforloopback 1 on each process that sends there.
set -euo pipefail

if [[ $# -lt 3 || ! $2 =~ ^(0|[1-9][0-9]*)$ ]]; then
    printf 'Usage: %s <private-stage> <action-index> <cfg-line> [<cfg-line> ...]\n' "$0" >&2
    exit 2
fi

cfg=$1/bms/cfg
index=$2
shift 2

current=r8_action
if [[ $index != 0 ]]; then
    current=r8_action_$index
fi
next=r8_action_$((index + 1))
[[ -e "$cfg/$next.cfg" ]] || printf '\n' > "$cfg/$next.cfg"

tmp=$(mktemp "$cfg/.r8-action.XXXXXX")
trap 'rm -f "$tmp"' EXIT
{
    printf 'alias r8_poll "exec %s; wait 180; r8_poll"\n' "$next"
    printf '%s\n' "$@"
} > "$tmp"
mv -f "$tmp" "$cfg/$current.cfg"
