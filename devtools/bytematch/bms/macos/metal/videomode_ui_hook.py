#!/usr/bin/env python3
"""Test-only QML hooks: change the resolution through the Video options page (writes into <stage>/bms/custom/vmtest only).

usage: videomode_ui_hook.py <stage> <WxH> [<WxH> ...] [then=<console commands>]

main.qml: opens the Video options page 3 s after the menu starts and again whenever another page shows; holds the step.
routeview-video.qml: the retail page from bms_misc_dir.vpk plus a timer that, every 4 s after the page opens, logs the
resolution row (value and option count) and sets the next listed size through the page's own OptionsList.setValue +
flushPendingChanges, the path the Apply button takes: the page's onApplied then runs `mat_setvideomode W H 1 0` for a
windowed game. A size that is not one of the row's options is logged and skipped. "VMTEST" lines go to the console.
After the last size, then=... (e.g. "jpeg vm_ui 90; wait 60; quit") runs as a console command.
Undo: delete <stage>/bms/custom/vmtest.
"""
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "parity"))
import vpk  # noqa: E402

stage = Path(sys.argv[1])
sizes = [a for a in sys.argv[2:] if not a.startswith("then=")]
then = "".join(a[5:] for a in sys.argv[2:] if a.startswith("then="))
assert sizes and all("x" in s for s in sizes), __doc__
base = stage / "bms" / "custom" / "vmtest" / "ui" / "themes" / "default"
base.mkdir(parents=True, exist_ok=True)
archive = vpk.Archive(stage / "bms" / "bms_misc_dir.vpk")

main = archive.read("ui/themes/default/main.qml").decode("utf-8-sig")
anchor = "    readonly property Route mainMenuIndexRoute: Routes.index\n"
assert main.count(anchor) == 1
# The page is rebuilt when the menu's background map comes in, so the step counter lives in main.qml, and the timer
# there reopens the page whenever another route is showing.
main = main.replace(anchor, anchor + "    property int vmtestStep: 0\n"
                    "    Timer { interval: 3000; running: true; repeat: true;"
                    " onTriggered: { if (router.currentRoute && router.currentRoute.name === Routes.video.name) return;"
                    " console.log(\"VMTEST opening the Video page\"); showRequestedPage(Routes.video.name); } }\n")
(base / "main.qml").write_text(main, encoding="utf-8")

video = archive.read("ui/themes/default/routeview-video.qml").decode("utf-8-sig")
anchor = "    function applyChanges() { videoOptions.flushPendingChanges(); }\n"
assert video.count(anchor) == 1
hook = ("    property var vmtestSizes: " + json.dumps(sizes) + "\n"
        "    Timer { interval: 4000; running: true; repeat: true; onTriggered: { "
        "var m = videoOptions.models.video_resolution; "
        "if (appRoot.vmtestStep > vmtestSizes.length) return; "
        "if (appRoot.vmtestStep === vmtestSizes.length) { appRoot.vmtestStep++; console.log(\"VMTEST done, resolution row = \" + m.value); "
        + ("BlackMesaEngine.executeClientCommandUnrestricted(" + json.dumps(then) + "); " if then else "") + "return; } "
        "var want = vmtestSizes[appRoot.vmtestStep++]; var listed = false; var all = []; "
        "for (var i = 0; i < m.options.count; i++) { all.push(m.options.get(i).value); if (m.options.get(i).value === want) listed = true; } "
        "console.log(\"VMTEST resolution row = \" + m.value + \" (\" + m.options.count + \" options: \" + all.join(\" \") + \"), mode row = \" + videoOptions.models.video_displayMode.value + \"; next \" + want + (listed ? \"\" : \" (not listed: skipped)\")); "
        "if (listed) { videoOptions.setValue(m, want); videoOptions.flushPendingChanges(); console.log(\"VMTEST applied \" + want); } } }\n")
(base / "routeview-video.qml").write_text(video.replace(anchor, anchor + hook), encoding="utf-8")
print(f"hooks written: {' '.join(sizes)}")
