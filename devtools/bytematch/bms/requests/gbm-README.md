# Requests from bms-gameui-basemod

## bms-ui-r2: `gameui/GameUI.vpc`

bms-gameui-basemod owns the BaseModUI-style menu sources under `gameui/BlackMesa/` and adds them to
`gameui/GameUI.vpc` in a new `$Folder "BlackMesa"` (after "Controls"). The generated makefile sorts
files by path, so `BlackMesa/*.cpp` link between `BitmapImagePanel.cpp` and `BonusMapsDatabase.cpp`,
which is where retail GameUI.so has them (0x1f4e50-0x21ae90). When merging, keep that folder; new
BaseModUI files only go into it. No other line of GameUI.vpc is changed.

## bms-headers-r2: `gbm-panel-nav-protected.patch`

`public/vgui_controls/Panel.h`: make `m_sNavUpName`/`m_NavUp` ... `m_sNavToRelayName`/`m_NavToRelay`
protected (CS:GO's Panel.h has them protected). Black Mesa's `FlyoutMenu::LoadControlSettings`
(Portal 2 code) copies the up/down nav names into empty left/right ones through a friend class,
which needs protected access. Access specifiers only: no layout or code change elsewhere.
Exact with it: `FlyoutMenu::LoadControlSettings` (retail 0x1fe180, 3760 bytes).

## bms-headers-r2: `gbm-cvarslider-getcvarname.patch`

`common/GameUI/cvarslider.h`: inline `const char *GetCVarName() const { return m_szCvarName; }`.
Black Mesa's `COptionsCvarSlider_Item::SetDefault` reads the slider's cvar name directly
(`ConVarRef( slider->m_szCvarName, true )`, retail 0x213640). Inline accessor only.
