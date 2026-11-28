#!/usr/bin/env python3
"""Add "Renderer: OpenGL / Metal" to the Video options page of a staged macOS game.

usage: renderer_qml.py <staged game dir (the one with bms_osx)>

The menu's QML is retail content inside bms/bms_misc_dir.vpk. This reads the stage's own
ui/themes/default/routeview-video.qml, inserts one option under "Advanced Settings" bound to the
mat_renderer_mac cvar (launcher.cpp: 0 = OpenGL, 1 = Metal, saved per install, applies at the next start),
and writes the result as a loose-file override, bms/custom/zz_macport/ui/themes/default/routeview-video.qml
(bms/custom is searched before the VPKs). Nothing of the retail file is kept in the source tree. If the
retail file changes so that the anchor no longer matches, this fails rather than guess.
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "parity"))
import vpk  # noqa: E402  (the parity tool's VPK reader)

NAME = "ui/themes/default/routeview-video.qml"
ANCHOR = '''                // ---- Advanced Settings separator ----
                append({
                    label: L10n.strings.headers.advancedSettings,
                    type:  "separator"
                });
'''
OPTION = '''
                // macOS port: which renderer the next start uses (launcher.cpp, mat_renderer_mac).
                append({
                    label: "Renderer",
                    type: "select",
                    valueType: "int",
                    value: "",
                    key: "video_renderer_mac",
                    cvar: "mat_renderer_mac",
                    options: [
                        { label: "OpenGL", value: "0" },
                        { label: "Metal", value: "1" }
                    ],
                    description_main: "OpenGL or Metal. The change applies after restarting Black Mesa."
                });
'''


def main():
    game = Path(sys.argv[1])
    archive = vpk.Archive(game / "bms" / "bms_misc_dir.vpk")
    text = archive.read(NAME).decode("utf-8-sig")
    if text.count(ANCHOR) != 1:
        sys.exit(f"{NAME}: the Advanced Settings anchor no longer matches the retail file")
    target = game / "bms" / "custom" / "zz_macport" / NAME
    target.parent.mkdir(parents=True, exist_ok=True)
    if target.is_symlink():
        target.unlink()
    target.write_text(text.replace(ANCHOR, ANCHOR + OPTION), encoding="utf-8")
    print(f"renderer option: {target}")


if __name__ == "__main__":
    main()
