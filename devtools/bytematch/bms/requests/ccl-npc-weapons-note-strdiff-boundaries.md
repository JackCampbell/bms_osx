# String-diff finds in bms-ccl-npc-weapons TUs that belong to other TUs (session 15)

`ccl-npc-weapons/strdiff.py --consts` over the lane's 62 TUs flagged retail strings and constants
read by functions that `manifest-client/client.manifest.json` places at the end of one of this
lane's TUs. They are the first functions of the next TU, and the code already exists there:

| manifest TU | address(es) | function | belongs to | status |
|---|---|---|---|---|
| 274 `c_prop_xen_web_burning` | 0x3fefe0, 0x3ff1f0 | `ProxyUIEngineClient::GetControllerType`, `SetCurrentMultiplayerModel` | 275 `init_0275_bms_ui_controllerinfo.cpp` | written there |
| 281 `te_brassejectmanager` | 0x4178a0, 0x4178e0 (thunks), 0x4178f0, 0x417ac0 | `CBlackMesaScoreboardDialog` `Reset`/`NeedsUpdate` thunks, `FireGameEvent`, `OnThink` | 282 `init_0282.cpp` | written there |
| 302 `hud_itempickup` | 0x446520, 0x446610, 0x446660 | `CHudLongJump` slots 20-22 | 303 `init_0303.cpp` | written there |
| 219 `c_npc_alien_slave` | 0x3c20b0, 0x3c2100 | `C_NPC_Human_Assassin::ClientThink` + thunk | 220 (this lane) | exact |
| 222 `c_npc_beneathticle` | 0x3c4430 | `PrecacheGargantuaFX` | 223 (this lane) | exact |
| 257 crossbow camera proxy | 0x3ed160 | `PrecacheMdlDetailFx` | 258 (this lane) | exact |
| 200 `hl2_clientmode` | 0x3a7480, 0x3a75a0 | client ragdoll precache, `C_BlackMesaClientRagdoll::OnRestore` | 201 (this lane) | precache exact, OnRestore near |

This lane's `tumatch.py` sets count the first three rows as misses (other lanes' objects aren't in
`obj_ccl`); nothing to write for them. Owners of 275, 282 and 303 should count those addresses.

Link 210 (`c_bms_player.cpp`, bms-ccl-world-a-r2): after merging bms-ccl-shared d543af35 it no
longer compiles on this branch: `c_bms_player.cpp:1665: 'class CBlackMesaKillStreaks' has no member
named 'LoadTeamVoicePack'`. It is outside this lane's metric; noted for bms-ccl-world-a-r2 /
bms-ccl-shared.
