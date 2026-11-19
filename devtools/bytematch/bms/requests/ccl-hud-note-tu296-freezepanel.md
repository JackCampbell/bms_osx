For the owner of `game/client/hl2mp/hud_deathnotice.cpp` (client link 296, bms-client-r2); no patch.

Retail 0x43c8b0-0x43d4c0 (10 functions, 3,088 B), which the client manifest gives to link 296, is
`CHudFreezePanel` (Crowbar's multiplayer "killed by" panel): `Init`, `Reset`, `ShouldDraw` and their
`CHudElement` thunks, `ApplySchemeSettings`, `Paint` and both constructors. They follow
`CHudDeathNoticeLabel::ApplySchemeSettings` (0x43a740, 8,549 B, ends at 0x43c8a5), and TU 297's
initializer registers the factory 0x43d4c0 that calls the C1 at 0x43d180. ccl-hud's
`boundaries.txt` moves them to link 297, where `game/client/bms/init_0297.cpp` now matches all
26 functions (5,702 B). Link 296's own code ends at 0x43c8a5; drop the range from TU 296's
metric if you measure against the manifest.
