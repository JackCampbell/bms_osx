#!/usr/bin/env python3
"""Write the stage-only QML test hook: the retail ui/themes/default/main.qml plus a Timer that polls r12-request.txt
(GAME path) for "<route> [console command]", "_ <console command>" or "! <JavaScript>". Put the output in a stage's
<game>/custom/r12hook/ui/themes/default/main.qml (bms/custom for Black Mesa, <mod>/custom for Blue Shift).
usage: make_hook.py <retail main.qml, e.g. from vpkx.py bms_misc_dir.vpk> <output main.qml>"""
import sys
src, dst = sys.argv[1:]
s = open(src, encoding="utf-8-sig").read().rstrip()
assert s.endswith("}")
hook = '''
    // r12 Blue Shift lane test hook (stage only)
    Timer {
        interval: 250
        repeat: true
        running: true
        property string lastRequest: ""
        onTriggered: {
            if (!appRoot.visible || appRoot._isInitialLoad || appRoot.isLoadingLevel)
                return;
            var request = BlackMesaEngine.readAllText("r12-request.txt", "GAME").trim();
            if (request.length === 0 || request === lastRequest)
                return;
            lastRequest = request;
            var split = request.indexOf(" ");
            var route = split < 0 ? request : request.substring(0, split);
            var command = split < 0 ? "" : request.substring(split + 1);
            console.log("R12 HOOK request: " + request);
            if (route === "!") {
                try { console.log("R12 HOOK eval: " + eval(command)); } catch (e) { console.warn("R12 HOOK ERROR:", e); }
                return;
            }
            if (route !== "_")
                showRequestedPage(route);
            if (command.length)
                BlackMesaEngine.executeClientCommandUnrestricted(command);
        }
    }
'''
open(dst, "w").write(s[:-1] + hook + "}\n")
