#!/usr/bin/env python3
"""Test-only QML hooks for the M7 UI check (writes into a test stage's bms/custom/zz_macport only).

usage: ui_hook.py <stage> <value 0|1|none>

main.qml: opens the Video options page 12 s after the menu starts (showRequestedPage).
routeview-video.qml (the renderer_qml.py output): 2.5 s after the page opens, logs the Renderer row and,
unless value is "none", sets it through the page's own OptionsList.setValue + flushPendingChanges (the
path the Apply button takes), which writes the mat_renderer_mac cvar.
Undo: run renderer_qml.py on the stage again and delete zz_macport/ui/themes/default/main.qml.
"""
import sys
from pathlib import Path

W = Path("/Volumes/Expansion/mac-ports/blackmesa-work/worktrees/bms-metal/devtools/bytematch/bms/macos")
sys.path.insert(0, str(W / "parity"))
import vpk  # noqa: E402

stage, value = Path(sys.argv[1]), sys.argv[2]
base = stage / "bms" / "custom" / "zz_macport" / "ui" / "themes" / "default"
archive = vpk.Archive(stage / "bms" / "bms_misc_dir.vpk")

main = archive.read("ui/themes/default/main.qml").decode("utf-8-sig")
anchor = "    readonly property Route mainMenuIndexRoute: Routes.index\n"
assert main.count(anchor) == 1
main = main.replace(anchor, anchor + "    Timer { interval: 3000; running: true; repeat: true;"
                    " onTriggered: { if (router.currentRoute && router.currentRoute.name === Routes.video.name) { running = false; return; }"
                    " console.log(\"M7TEST opening the Video page\"); showRequestedPage(Routes.video.name); } }\n")
(base / "main.qml").write_text(main, encoding="utf-8")

video_path = base / "routeview-video.qml"
video = video_path.read_text(encoding="utf-8")
anchor = "    function applyChanges() { videoOptions.flushPendingChanges(); }\n"
assert video.count(anchor) == 1
apply = "" if value == "none" else (
    f'videoOptions.setValue(m, "{value}"); videoOptions.flushPendingChanges(); '
    f'console.log("M7TEST applied {value}, mat_renderer_mac now " + BlackMesaEngine.getConsoleVariableAsString("mat_renderer_mac")); ')
hook = ("    Timer { interval: 2500; running: true; repeat: false; onTriggered: { "
        "var m = videoOptions.models[\"video_renderer_mac\"]; "
        "console.log(\"M7TEST renderer row: \" + (m ? (m.label + \" = \" + m.value) : \"missing\")); "
        f"if (m) {{ {apply}}} }} }}\n")
video_path.write_text(video.replace(anchor, anchor + hook), encoding="utf-8")
print("hooks written")
