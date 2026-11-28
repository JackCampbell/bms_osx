#!/usr/bin/env python3
"""Test-only QML hooks for the Video options' Renderer row (writes into a test stage's bms/custom/m7test only).

usage: renderer_ui_hook.py <stage> <value 0|1|none> [plain|updated|noanchor]

BlackMesaUI inserts the Renderer row into ui/themes/default/routeview-video.qml as it reads the page from the game's
files (BlackMesaUINetworkAccessManager.cpp), so the page itself stays the retail one. These hooks drive that page:

main.qml: opens the Video options page 3 s after the menu starts (showRequestedPage).
routeview-video.qml: the retail page from bms_misc_dir.vpk plus a timer that, 2.5 s after the page opens, logs the
Renderer row and, unless value is "none", sets it through the page's own OptionsList.setValue + flushPendingChanges
(the path the Apply button takes), which writes the mat_renderer_mac cvar. Variants stand in for a changed retail page:
  updated   an extra row ("M7TEST update") inserted before Field of View, as a Steam update might add one: the page
            must show it and still get the Renderer row;
  noanchor  the Advanced Settings separator renamed: the Renderer row must be left out (logged), the page still works.
Undo: delete <stage>/bms/custom/m7test.
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "parity"))
import vpk  # noqa: E402

stage, value = Path(sys.argv[1]), sys.argv[2]
variant = sys.argv[3] if len(sys.argv) > 3 else "plain"
base = stage / "bms" / "custom" / "m7test" / "ui" / "themes" / "default"
base.mkdir(parents=True, exist_ok=True)
archive = vpk.Archive(stage / "bms" / "bms_misc_dir.vpk")

main = archive.read("ui/themes/default/main.qml").decode("utf-8-sig")
anchor = "    readonly property Route mainMenuIndexRoute: Routes.index\n"
assert main.count(anchor) == 1
main = main.replace(anchor, anchor + "    Timer { interval: 3000; running: true; repeat: true;"
                    " onTriggered: { if (router.currentRoute && router.currentRoute.name === Routes.video.name) { running = false; return; }"
                    " console.log(\"M7TEST opening the Video page\"); showRequestedPage(Routes.video.name); } }\n")
(base / "main.qml").write_text(main, encoding="utf-8")

video = archive.read("ui/themes/default/routeview-video.qml").decode("utf-8-sig")
assert 'key: "video_renderer_mac"' not in video, "the retail page has no Renderer row"
# The hook below names the rows' keys only in pieces, so the page still has no row key of its own.
if variant == "updated":
    fov = video.index("label: labels.video_fov,")
    at = video.rindex("append({", 0, fov)
    video = video[:at] + ('append({ label: "M7TEST update", type: "select", valueType: "int", value: "", key: "m7test_update",'
                          ' cvar: "mat_vsync", options: [ { label: "A", value: "0" }, { label: "B", value: "1" } ] });\n\n                ') + video[at:]
elif variant == "noanchor":
    assert video.count("label: L10n.strings.headers.advancedSettings,") == 1
    video = video.replace("label: L10n.strings.headers.advancedSettings,", "label: L10n.strings.headers.advancedSettings + \"\",")
anchor = "    function applyChanges() { videoOptions.flushPendingChanges(); }\n"
assert video.count(anchor) == 1
apply = "" if value == "none" else (
    f'videoOptions.setValue(m, "{value}"); videoOptions.flushPendingChanges(); '
    f'console.log("M7TEST applied {value}, mat_renderer_mac now " + BlackMesaEngine.getConsoleVariableAsString("mat_renderer_mac")); ')
hook = ("    Timer { interval: 2500; running: true; repeat: false; onTriggered: { "
        "var m = videoOptions.models[\"video_renderer\" + \"_mac\"]; var u = videoOptions.models[\"m7test_update\"]; "
        "console.log(\"M7TEST renderer row: \" + (m ? (m.label + \" = \" + m.value) : \"missing\") + \"; update row: \" + (u ? u.label : \"missing\") "
        "+ \"; retina row: \" + (videoOptions.models[\"video_retina\" + \"Resolution\"] ? \"present\" : \"missing\")); "
        f"if (m) {{ {apply}}} }} }}\n")
(base / "routeview-video.qml").write_text(video.replace(anchor, anchor + hook), encoding="utf-8")
print(f"hooks written ({variant})")
