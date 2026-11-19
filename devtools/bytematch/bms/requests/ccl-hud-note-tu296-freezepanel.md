For the owner of `game/client/hl2mp/hud_deathnotice.cpp` (client link 296, bms-client-r2); no patch.

Retail 0x43c8b0-0x43d4c0 (10 functions, 3,088 B), which the client manifest gives to link 296, is
`CHudFreezePanel` (Crowbar's multiplayer "killed by" panel): `Init`, `Reset`, `ShouldDraw` and their
`CHudElement` thunks, `ApplySchemeSettings`, `Paint` and both constructors. They follow
`CHudDeathNoticeLabel::ApplySchemeSettings` (0x43a740, 8,549 B, ends at 0x43c8a5), and TU 297's
initializer registers the factory 0x43d4c0 that calls the C1 at 0x43d180. ccl-hud's
`boundaries.txt` moves them to link 297, where `game/client/bms/init_0297.cpp` now matches all
26 functions (5,702 B). Link 296's own code ends at 0x43c8a5; drop the range from TU 296's
metric if you measure against the manifest.

Also for `game/client/hl2/hud_weaponselection.cpp` (link 307): retail 0x450cb0 (214 B, manifest link 306) is a
Crowbar boot-up helper for `CHudWeaponSelection` (like `HudArmorBootUp` in TU 290): `gHUD.FindElement(
"CHudWeaponSelection" )`, return if NULL or no `vgui::GetAnimationController()`, set the float at element+0x194
to 1.0, then `RunAnimationCommand( panel, "BootingUp", 0, 0, 2.0, INTERPOLATOR_LINEAR )` and
`RunAnimationCommand( panel, "BootUpSlot", 6.0, 0, 2.0, INTERPOLATOR_LINEAR )` (panel = element+0x34).
ccl-hud's `boundaries.txt` moves it to link 307.
