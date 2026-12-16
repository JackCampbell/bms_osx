#!/usr/bin/env python3
"""Test-only QML hooks: drive the Video options page's Display row (writes into <stage>/bms/custom/vmtest only).

usage: display_ui_hook.py <stage> <display> [then=<console commands>]

main.qml: opens the Video options page 3 s after the menu starts and again whenever another page shows; holds the step.
routeview-video.qml: the retail page from bms_misc_dir.vpk (the game adds the Display row as it serves it) plus a timer
that every 4 s: logs the Display and Resolution rows; chooses <display> in the Display row as a click does
(requestSettingsChange); applies (flushPendingChanges, the Apply path: mat_setvideomode); chooses the other display and
discards it (clearPendingChanges); then runs then=... "DISPTEST" lines go to the console.
Undo: delete <stage>/bms/custom/vmtest.
"""
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "parity"))
import vpk  # noqa: E402

stage = Path(sys.argv[1])
display = sys.argv[2]
then = "".join(a[5:] for a in sys.argv[3:] if a.startswith("then="))
base = stage / "bms" / "custom" / "vmtest" / "ui" / "themes" / "default"
base.mkdir(parents=True, exist_ok=True)
archive = vpk.Archive(stage / "bms" / "bms_misc_dir.vpk")

main = archive.read("ui/themes/default/main.qml").decode("utf-8-sig")
anchor = "    readonly property Route mainMenuIndexRoute: Routes.index\n"
assert main.count(anchor) == 1
main = main.replace(anchor, anchor + "    property int disptestStep: 0\n"
                    "    Timer { interval: 3000; running: true; repeat: true;"
                    " onTriggered: { if (router.currentRoute && router.currentRoute.name === Routes.video.name) return;"
                    " showRequestedPage(Routes.video.name); } }\n")
(base / "main.qml").write_text(main, encoding="utf-8")

video = archive.read("ui/themes/default/routeview-video.qml").decode("utf-8-sig")
anchor = "    function applyChanges() { videoOptions.flushPendingChanges(); }\n"
assert video.count(anchor) == 1
hook = ("    function disptestRows(tag) { var d = videoOptions.models.video_display_mac, r = videoOptions.models.video_resolution; "
        "var ds = [], rs = []; for (var i = 0; i < d.options.count; i++) ds.push(d.options.get(i).value + '=' + d.options.get(i).label); "
        "for (var j = 0; j < r.options.count; j++) rs.push(r.options.get(j).value); "
        "console.log('DISPTEST ' + tag + ': display row = ' + d.value + ' [' + ds.join(', ') + '], resolution row = ' + r.value + ' (' + r.options.count + ': ' + rs.join(' ') + '), mode row = ' + videoOptions.models.video_displayMode.value + ', pending = ' + videoOptions.hasPendingChanges); }\n"
        "    Timer { interval: 4000; running: true; repeat: true; onTriggered: { "
        "var want = " + json.dumps(display) + "; var step = appRoot.disptestStep++; var d = videoOptions.models.video_display_mac; "
        "if (step === 0) { disptestRows('opened'); videoOptions.requestSettingsChange(d, want); disptestRows('chose ' + want); } "
        "else if (step === 1) { videoOptions.flushPendingChanges(); disptestRows('applied'); } "
        "else if (step === 2) { BlackMesaEngine.executeClientCommandUnrestricted('echo DISPTEST after apply; mat_hidpi_info; sdl_displayindex'); disptestRows('after apply'); "
        "var other = d.options.get(d.options.get(0).value === d.value ? 1 : 0).value; videoOptions.requestSettingsChange(d, other); disptestRows('chose ' + other); } "
        "else if (step === 3) { videoOptions.clearPendingChanges(); disptestRows('discarded'); } "
        "else if (step === 4) { console.log('DISPTEST done'); "
        + ("BlackMesaEngine.executeClientCommandUnrestricted(" + json.dumps(then) + "); " if then else "") + "} } }\n")
(base / "routeview-video.qml").write_text(video.replace(anchor, anchor + hook), encoding="utf-8")
print(f"hooks written: display {display}")
