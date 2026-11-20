# client.so map correction (for bms-symbols-r3)

`client.lnx.map.r3b` names 0x00409c90 (52 B) `_Z30MaterialSystem_DestroySortinfov` (0.95, `srv-pool`,
"same normalized code as engine_srv.so 0x1282d0"). It is TU 276's character-preview cache release
(`ProxyUI_ReleaseCharacterPreviewData()` in bms-ccl-hud's `bms_proxyui.h`): it sits inside TU 276's range
(0x4098f0-0x40a400, `ProxyUICharacterPreview`), frees the `scripts/playermodel_manifest.txt` KeyValues cache
at 0xc72440 that 0x409bd0 fills, and its two callers are TU 280's `ui_reload` (0x414650) and
`ProxyUIRootPanel::Reload` (0x415d50). The shape (free a static pointer, NULL it) is what made it match
the engine function's normalized code.

With the current label both callers fail the strict target check (masked-exact otherwise), so TU 280
reads 35/37 instead of 37/37.
