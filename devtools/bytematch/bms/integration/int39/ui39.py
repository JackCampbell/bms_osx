#!/usr/bin/env python3
"""Send UI-hook commands (settingscrash/uihook.inc; int39 copy (from int38) of settingscrash/ui.py) to a running stage and print the hook's output.
usage: ui.py <stage-name> <cmdfile or -> [timeout s]   ('-' reads stdin); macro: 'dump' prints route / selection."""
import sys, time
from pathlib import Path

DUMP = ("js router.currentRoute.name + ' n=' + BlackMesaUtils.optionItems.length + ' idx=' + BlackMesaUtils.optionItemIndex"
        " + ' cur=' + (BlackMesaUtils.currentElement ? (BlackMesaUtils.currentElement.objectName + '/' +"
        " (BlackMesaUtils.currentElement.text || BlackMesaUtils.currentElement.type) + '/' + (BlackMesaUtils.currentElement.model"
        " && BlackMesaUtils.currentElement.model.key)) : 'null') + ' dialogs=' + BlackMesaUtils.dialogCount"
        " + ' blocked=' + BlackMesaUtils.isTraversalBlocked")
stage = Path('/Volumes/Expansion/mac-ports/blackmesa-work/int39/smoke/stages/s-' + sys.argv[1])
src = sys.stdin.read() if sys.argv[2] == '-' else Path(sys.argv[2]).read_text()
lines = [DUMP if l.strip() == 'dump' else l for l in src.splitlines()]
lines.append('js "UIDONE"')
log = stage / 'stdout.log'
start = log.stat().st_size
(stage / 'uicmd.txt').write_text('\n'.join(lines) + '\n')
deadline = time.time() + float(sys.argv[3] if len(sys.argv) > 3 else 60)
pid = int((stage / 'game.pid').read_text())
while time.time() < deadline:
    time.sleep(0.5)
    text = log.read_bytes()[start:].decode(errors='replace')
    if 'js = UIDONE' in text:
        break
    try:
        import os
        os.kill(pid, 0)
    except OSError:
        print('GAME EXITED')
        break
text = log.read_bytes()[start:].decode(errors='replace')
for l in text.splitlines():
    if ('[uihook]' in l and 'UIDONE' not in l or 'qml' in l or 'rror' in l) and 'duplicate state name' not in l and 'Implicitly defined' not in l:
        print(l[:400])
