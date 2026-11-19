#!/bin/bash
# run.sh name...: compile st/<name>.cpp models and print StartTask's case layout (retail: 13 567 f e d 8 9 a b 0 c 2 4)
cd "$(dirname "$0")"
PY=/Users/yashsingh/.t3/worktrees/source-engine/t3-41e39ccd-5d351e312cfae4a8/devtools/bytematch/.venv-bms/bin/python
../../../../devtools/bytematch/bms/cb-npc3/model.sh $(for n in "$@"; do echo $n.cpp; done)
for n in "$@"; do
  printf '%-6s %s\n' $n "$($PY ../../../../devtools/bytematch/bms/cb-npc3/oswtab.py $n.o _ZN14CNPC_Nihilanth9StartTaskEPK6Task_t 2>&1 | awk 'NR>1{s=""; for(i=2;i<=NF;i++) s=s substr($i,3); printf "%s ", s}')"
done
