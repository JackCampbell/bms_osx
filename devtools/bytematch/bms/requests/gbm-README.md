# Requests from bms-gameui-basemod

## bms-ui-r2: `gameui/GameUI.vpc`

bms-gameui-basemod owns the BaseModUI-style menu sources under `gameui/BlackMesa/` and adds them to
`gameui/GameUI.vpc` in a new `$Folder "BlackMesa"` (after "Controls"). The generated makefile sorts
files by path, so `BlackMesa/*.cpp` link between `BitmapImagePanel.cpp` and `BonusMapsDatabase.cpp`,
which is where retail GameUI.so has them (0x1f4e50-0x21ae90). When merging, keep that folder; new
BaseModUI files only go into it. No other line of GameUI.vpc is changed.

## bms-headers-r2 (done)

`gbm-panel-nav-protected.patch` and `gbm-cvarslider-getcvarname.patch` landed in bms-headers-r2
4106fd07 (CHANGES 65), `gbm-savegame-version.patch` (`SAVEGAME_VERSION` 0x0766) in 04b43b66
(CHANGES 73); all were removed here. No open headers requests.
