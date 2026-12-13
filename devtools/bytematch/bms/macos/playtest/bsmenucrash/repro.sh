#!/bin/bash
# Lane bms-r16-bsmenucrash: start the stage in Blue Shift's pause menu, attach lldb (prints the stack on a crash), open
# Options and switch tabs while moving the cursor over the rows (repro2.txt) up to N times.  usage: repro.sh <tag> [N]
L=/Volumes/Expansion/mac-ports/blackmesa-work/bms-r16-bsmenucrash; G=$L/s1/ws/2424633574/bshift; T=$1; N=${2:-4}
python3 $(dirname $0)/run.py start $(dirname $0)/pause.cfg
for i in $(seq 1 100); do grep -q R16M_MENU $G/console.log 2>/dev/null && break; sleep 3; done
PID=$(pgrep -f "bsmenucrash/s1/bms_osx")
lldb -p $PID --batch -o "process handle SIGUSR1 SIGUSR2 SIGPIPE -n false -p true -s false" -o continue \
  -k "bt 70" -k "register read x19 x21" -k "process kill" > $L/lldb-$T.txt 2>&1 &
sleep 15
python3 $(dirname $0)/run.py ui $(dirname $0)/to_options.txt 30 >/dev/null
python3 $(dirname $0)/run.py ui $(dirname $0)/dump.txt 30 | grep "js =" | head -1 | cut -c1-100
for n in $(seq 1 $N); do
  python3 $(dirname $0)/run.py ui $(dirname $0)/repro2.txt 240 >/dev/null
  if ! pgrep -f "bsmenucrash/s1/bms_osx" >/dev/null || grep -q "EXC_BAD" $L/lldb-$T.txt; then echo "CRASH in cycle $n"; break; fi
  echo "cycle $n ok"
done
python3 $(dirname $0)/run.py ui $(dirname $0)/dump.txt 30 | grep "js =" | head -1 | cut -c1-100
