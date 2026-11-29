#!/usr/bin/env python3
"""Test-only QML hooks: set the Multisample Anti-Aliasing row of the Video options page (writes into <stage>/bms/custom/msaatest only).

usage: msaa_ui_hook.py <stage> <value> [then=<console commands>]

main.qml: opens the Video options page 3 s after the menu starts (and again while another page shows) until done.
routeview-video.qml: the page as BlackMesaUI serves it (the retail page plus the Mac rows), with a timer that 4 s after the
page opens logs the row ("MSAATEST row = <value> (<n> options: ...)") and sets <value> through the page's own
OptionsList.setValue + flushPendingChanges, the Apply path: mat_antialias is set and the page runs mat_savechanges and
host_writeconfig. A value that is not listed is logged and skipped. Then then=... runs as a console command.
Because a loose routeview-video.qml replaces the VPK copy, BlackMesaUI still inserts its rows into this file.
Undo: delete <stage>/bms/custom/msaatest.
"""
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "parity"))
import vpk  # noqa: E402

stage = Path(sys.argv[1])
value = sys.argv[2]
then = "".join(a[5:] for a in sys.argv[3:] if a.startswith("then="))
base = stage / "bms" / "custom" / "msaatest" / "ui" / "themes" / "default"
base.mkdir(parents=True, exist_ok=True)
archive = vpk.Archive(stage / "bms" / "bms_misc_dir.vpk")

main = archive.read("ui/themes/default/main.qml").decode("utf-8-sig")
anchor = "    readonly property Route mainMenuIndexRoute: Routes.index\n"
assert main.count(anchor) == 1
main = main.replace(anchor, anchor + "    property bool msaatestDone: false\n"
                    "    Timer { interval: 3000; running: true; repeat: true;"
                    " onTriggered: { if (msaatestDone || (router.currentRoute && router.currentRoute.name === Routes.video.name)) return;"
                    " console.log(\"MSAATEST opening the Video page\"); showRequestedPage(Routes.video.name); } }\n")
(base / "main.qml").write_text(main, encoding="utf-8")

video = archive.read("ui/themes/default/routeview-video.qml").decode("utf-8-sig")
anchor = "    function applyChanges() { videoOptions.flushPendingChanges(); }\n"
assert video.count(anchor) == 1
hook = ("    Timer { interval: 4000; running: true; repeat: false; onTriggered: { "
        "if (appRoot.msaatestDone) return; appRoot.msaatestDone = true; "
        "var m = videoOptions.models.video_msaa_mac; "
        "if (!m) { console.log(\"MSAATEST no Multisample Anti-Aliasing row\"); return; } "
        "var all = []; var listed = false; "
        "for (var i = 0; i < m.options.count; i++) { all.push(m.options.get(i).value + \"=\" + m.options.get(i).label); if (m.options.get(i).value === " + json.dumps(value) + ") listed = true; } "
        "console.log(\"MSAATEST row = \" + m.value + \" (\" + m.options.count + \" options: \" + all.join(\" \") + \"), FXAA row = \" + videoOptions.models.video_antialiasing.value); "
        "if (listed) { videoOptions.setValue(m, " + json.dumps(value) + "); videoOptions.flushPendingChanges(); console.log(\"MSAATEST applied " + value + "\"); } "
        "else console.log(\"MSAATEST " + value + " not listed: skipped\"); "
        + ("BlackMesaEngine.executeClientCommandUnrestricted(" + json.dumps(then) + "); " if then else "") + "} }\n")
(base / "routeview-video.qml").write_text(video.replace(anchor, anchor + hook), encoding="utf-8")
print(f"hooks written: {value}")
