# bms-headers changelog

Shared header changes on branches `bms-headers` (entries 1-16) and
`bms-headers-r2` (entries 17 on), `public/` and `common/` except the tier
directories. Each entry names the retail evidence and the request patches
other lanes need (`../requests/headers-*`). Metric: `fnmatch_named.py`
against the Linux `_srv` modules of build 26713286, recipe r3; "fn" is
functions exact, "B" bytes exact.

## Round 2 (bms-headers-r2)

Measurement tree: a detached worktree of `bms-int-1` 25e6a604 under
`/Volumes/Expansion/mac-ports/blackmesa-work/headers-r2/m`, objects reused
from int-1's i1 build (copied, then all given one timestamp; the 326 server
TUs whose `.P` files list no headers are Crowbar placeholders that compile to
empty objects, not stale dependencies). Each change is copied in and the
affected modules rebuilt with `tree_report.sh i1 <module>`; gains and losses
per function with `resdiff.py` (lists in `runs/`). Baseline (int-1 head):
server_srv 17043 / 20505 fn (55.6 % B), engine_srv 6234 / 6587 (84.2 %),
engine.so (map) 9903 / 10977, client.so (map) 6362 / 8125, GameUI 1818 / 2079.

### Request decisions (round 2)

| request | decision | why |
|---|---|---|
| build-sdkmp-ip4 | applied (17) | `tier2/p4helpers.cpp` needs `IP4::SetFileType` |
| build-sdkmp-iviewport | applied (17), then reverted (27) | retail keeps `GetPreferredActionSet` (13 slots; bodies return `GameActionSet_t` values) |
| tier-icvar-vector | already in (4) | identical |
| engine steamworks152.py, engine-steamworks152-steamid | applied (18) | as bms-int-1 committed them |
| engine-csgo-disp-multiblend | applied (19) | |
| vphysics-surfacedata-jump-land | applied (20) | |
| ui-vgui-panel-scheme, ui-vgui-surface, ui-vgui-controls | applied (21) | bms-ui-r2's current controls patch (adds `SectionedListPanel`) |
| ui-igametypes, ui-language, ui-steamworks152-context | applied (22) | |
| render-headers-gpu-gbcsmdata, bms-render's float render-parameter note | applied (23) | bms-render must drop its local enum |
| small-precache-headers | applied (24) | Valve CS:GO text, provenance in the commit (source policy) |
| small-utlstringmap, small-utlsymbol-find | not mine | `public/tier1` |
| cb-ai-const-mp-flags | applied (25) | |
| cb-npc1-const-flags, cb-world-headers (const.h part) | superseded by (25) | same effect with `#if 0` |
| cb-weapons-networkvar | applied (26) | |
| cb-npc1-networkvar-set, server-r2-networkvar-set | subsumed by (26) | the `Set()` half |
| cb-npc2-networkvar-array-set (bms-cb-npc2-r2) | withdrawn by bms-cb-npc2-r2; also measured -30 here | retail still calls memcmp in the array setter (server_srv alone: 17586 -> 17563, +7 -30) |
| cb-npc2-networkvar-noconstruct (bms-cb-npc2-r2) | already in (26) | same as the cb-weapons and client lanes' change |
| bms-client-iclientrenderable | already in (8) | identical to engine-staticprops' part |
| cb-weapons-IAppSystem | superseded by (1) | measuring aid only |
| cb-ai-zz-collisionproperty-uint, cb-world-server, cb-ai-nextbot/takedamageinfo, cb-npc1-class_t/collision-groups/cond-hear-grenade, cb-weapons-igamemovement | not mine | `game/` |
| cb-ai-convar-virtual-getters, cb-weapons-convar/iconvar, cb-world-tier, render-tier1-md5-tobase36 | not mine | `public/tier1` |
| matsys-bitmap | not mine | `bitmap/` (unowned) |
| ui-engineclient015 | applied with one correction (28) | `IsInCommentaryMode` is not an interface slot (retail `IVEngineClient` 163 slots) |
| ui-igameui, ui-inputsystem | applied (28) | need bms-ui-r2's gameui/inputsystem in the same merge |
| bms-client-networkvar-noconstruct (bms-client-r2) | already in (26) | same change; server_srv +482/-21 with `!=` |
| bms-client-iclientrenderable (bms-client-r2) | already in (8) | identical |
| bms-client-viewsetup.md (bms-client-r2) | applied (30) | CS:GO members fit every retail constructor store; 328 bytes |
| small-gametrace-worldsurfaceindex, small-istudiorender-overridetype | applied (31) | measured across engine, engine_srv, server_srv, vphysics_srv, studiorender_srv |
| render-headers-shader-macros, render-headers-gbuffer-flag, render-headers-renderparm-wind (bms-render-r2 9d859c3a) | applied (32) | block shaderapidx9 and the shader DLLs in the integrated tree |
| tier-appsystemgroup, tier-filesystem-init-posix (bms-tier-r3 6f2e8f2d) | see (33) | |
| tier-imesh-end-nullcheck (bms-tier-r3 0889a5b6) | applied (34) | string in retail engine_srv; renderutils.o 14 -> 25 of 25 |
| tier-iprecachesystem-include-case | applied (34) | also fixed in iresourceaccesscontrol.h |
| tier-launcher-currentstage | same as headers-appsystemgroup-launcher.patch | not mine (launcher/) |
| small-vtx-vertex-int (bms-small-r2 83a1210c) | applied (34) | datacache_srv +5/-2 (bms-small-r2) |
| server-r2-networkarray-construct | applied (34) | arrays not zeroed either (server-r2, client-r2, cb-npc2-r2) |
| ccl-world-b-headers, ccl-world-b-ivrenderview (bms-ccl-world-b 352a7ad2) | applied (34) | engine side: headers-ivrenderview-engine.patch |
| engine-iprediction-server-ticks, engine-igametypes, engine-sourceappinfo-bms (bms-engine-r3 74d26394) | applied (34) | |
| engine-viewsetup-csgo | already in (30) | same layout (0x148) |
| server-r2-ivdebugoverlay-screentextline (bms-server-r2 b796ca71) | applied (35) | engine forwarder in headers-ivdebugoverlay-engine.patch |
| small-wf-headers (bms-small-r2 5a5d9513) | interfaces.h, ip4.h applied (a8b0a3ba); convar.h, strtools.h not mine | 27 version strings equal the subsystem headers; retail has VP4001 only |
| CS:GO CTraceListData for EngineTrace004 (bms-engine-r3) | applied (36) | engine-gametrace-tracelistdata: the class stays engine-internal (f30fbcb2), `gametrace.h` keeps `ITraceListData` only |
| engine-ienginetrace-getbrushinfo, engine-dt-send-netvar-flags (bms-engine-r3 cf383645) | applied (36) | flags patch fixes the changelevel crash; first half of the network-var port |
| ui-engineclient015 (update), ui-vgui-surface (`DrawPrintText` bool), ui-animationcontroller (bms-ui-r2) | applied (36) | same text as integration 2 |
| ui-engineclient015 rebased (bms-ui-r2 de8ae04f) | slots 156/157 already in (36); `IsInCommentaryMode` slot rejected again | no retail module calls `IVEngineClient` slot 163: the only `call *0x28c` sites in client, GameUI and GameUI2 are vgui_controls `Panel` code (`Panel` slot 163); it stays a `CEngineClient` virtual, same vtable |
| ui-enginesound (bms-ui-r2) | waiting for the engine side (36) | integration 2 dropped it twice: `CEngineSoundClient/Server` still return void; header plus engine in `headers-enginesound-engine.patch` |
| cb-ai-debugoverlay-persist (bms-cb-ai-r3), cb-weapons-dmxloader header part (bms-cb-weapons-r2) | applied (36) | `dmxloader/dmxelement.cpp` part is bms-tier-r3's |
| ccl-world-a-iefx-bms-order (bms-ccl-world-a 41031430) | applied (36) | retail `CVEfx` has 7 interface slots |
| bms-render-r2 dee70567, 0ded2637 (`public/togl`, committed on its branch) | taken (36) | integration 2 took them; libtogl 419 -> 492 / 551 |
| server lane: `CSoundParameters` 172 bytes | no change needed | already 176 since (14); see below |
| ui-enginesound / ccl-hud-enginesound-emitambient-guid (same blob) | applied (37) | bms-engine-r3 committed the engine half (616c5284) |
| render-headers-vertexfog (bms-render-r2 b45d22f4), ccl-world-b-cullmode (bms-ccl-world-b 735ec689), engine-matsysconfig-nowindowborder (bms-engine-r3 3dce25dd) | applied (37) | enum and flag additions, on the requesters' measurements |
| bms-client-potterywheelpanel-layout (bms-client-r2 4e02d1a7) | applied (37) | CS:GO text; retail constructor stores fit |
| ccl-hud-engineclient-windowedborderless (bms-ccl-hud c8bea60e) | applied (37) | engine half in `requests/headers-windowedborderless-engine.patch` |
| server-r2-networkvar-flags (bms-server-r2 1983c07c, blob 0301f8f0) | applied (38), reconciled | `networkvar_vector.h` change offsets follow retail instead of CS:GO's text; CS:GO text kept in four comment/parameter spots |
| cb-world-headers v2 (bms-cb-world-r2 c1a34c00: `CNetworkVectorBase::DetectChange( &out )`) | superseded by (38) |
| small-vtx-two-vertex-formats (bms-small-r2 016a18b8, blob 1b25656e) | applied (39) | studiorender_srv smoke crash fix; requester's numbers |
| ccl-hud-engineclient-getworkshop (bms-ccl-hud ba29d028) | applied (40) | engine half in `requests/headers-getworkshop-engine.patch` |
| ccl-hud-engineclient-basedirectory (bms-ccl-hud, blob 592de6f8) | applied (40) | same engine patch |
| ccl-world-a-notes: `IEngineMixerClient001`, `OcclusionTracker001` (bms-ccl-world-a-r2 96bbf45b) | applied (41) | declarations moved to public headers unchanged |
| ccl-world-a-clientclass-mapclassname (bms-ccl-world-a-r2) | already applied | `ClientClass::m_pMapClassname` landed with the integration-1 backlog |
| render: nihi vortex shield field name (bms-render-r2 1f2091d0, report note) | applied (42) | rename only |
| cb-world: `SendProxy_Color32ToInt32` link blocker (bms-cb-world-r2 78c358e9, coordinator note) | applied (43) | dt_send.o +1 exact |
| small-studiobyteswap-order.md (bms-small-r2 016a18b8) | open | findings only: retail emits `ByteswapVVD` first. Checked: retail datacache_srv's mangled signatures are the SDK-era ones in our `common/studiobyteswap.cpp` (`ByteswapVVD( void *, const void *, int )`, `ByteswapIKRules( ..., int &fixedFileSize, int )`, `ByteswapANIFile`, `ByteswapMDLFile`), not CS:GO 9cec48ae's later revision (`destBaseSize`, `pCompressFunc`, split RLE/frame animation swappers), so CS:GO's file is no help. Retail also emits `ProcessANIFields` early (0x7e90, after `ProcessFieldByName`) while ours defines it near the end of the file: the order is GCC's call-graph order, not source order. Not pursued further |
| cb-npc3-headers-networkarray-noconstruct (bms-cb-npc3 2881cc90, blob e5652e0e) | applied (44) | server_srv +6 -0 on the five affected TUs, plus the requester's +2; retail client has no loop either |
| engine-netmessages-signonstate-mapname (bms-engine-r3 worktree, uncommitted) | applied (45) | engine_srv +11 -0 on its seven TUs, header alone |
| engine-cdll-int-slots-154-158 (bms-engine-r3 worktree, uncommitted) | applied with CS:GO names (45) | engine half in `requests/headers-cdll-slots-154-158-engine.patch` |
| ccl-npc-weapons-notes.md session 7: nihi shield +0x24 (bms-ccl-npc-weapons 69bcc1c6) | applied (46) | `Vector4D m_vecParams`; layout unchanged |
| ccl-npc-weapons-particlecollection-simtime (bms-ccl-npc-weapons 5f210fe3, blob c4ac7366) | applied (47) | server_srv particles 163 -> 191 / 246, +28 -0 |
| render-headers-nextgenbloom (bms-render-r2, blob 3b8bf468), small-gpu-xog-godray (bms-small-r2, blob d3e1aa41) | applied (48) | shaderapiempty_srv byte-identical (requester); godray constructor store confirmed in retail shaderapidx9 |
| render-headers-texture-bindhandle (bms-render-r2, blob 934a5e32) | applied (49) | declaration only |
| ui-language-bms (bms-ui-r2, blob 1ab2fc0c) | applied (50) | server_srv `language.o` 7 -> 9 / 9 |
| tier-dmxloader-unpack-retail (bms-tier-r3 852ba715, blob 831b5f9d), header half | applied (51) | needs bms-tier-r3 fe2a355b (dmxloader and particles halves) in the same merge |
| bms-ccl-hud: "`vgui::Label` is 0x1b4 in retail, ours 0x1b8" (lane-ccl-hud.md) | no change needed | with this branch's headers (same on bms-ccl-hud, bms-ui-r2, bms-client-r2, bms-int-3), a scout g++-4.8 `-DCLIENT_DLL` probe gives `Label` 436 = 0x1b4 (the layouts reference's retail size in GameUI, ServerBrowser, engine, vguimatsurface), `EditablePanel` 400 (retail 400), `Panel` 348; `VGUI_USEDRAGDROP` / `VGUI_USEKEYBINDINGMAPS` change none of them. The 4-byte field at +0x1b4 is `ScrollTextLabel`'s own first member |
| ccl-world-b-viewsetup (bms-ccl-world-b, blob ff5e0a72) | applied (53) | engine_srv: no function changes in the 62 TUs that include `view_shared.h`; server_srv doesn't include it |
| ccl-world-a-animationcontroller-queue (bms-ccl-world-a-r2, blob 48bd88c6) | applied (54) | bodies are bms-ui-r2's (b91edfc6), exact in client.so and GameUI.so |
| render-headers-xogstate (bms-render-r2, blob 8b509c7a), ccl-world-b-godraystate (bms-ccl-world-b 643c2bb7, blob f029e1fa) | applied with changes (55) | as filed each lost one shaderapiempty_srv getter; Xog four-vectors as `float[4]`, god-ray tail as three `Vector4D` |
| ccl-hud-gametrace-tracelistdata-gamedlls (bms-ccl-hud, blob 8fcc59e0) | rejected (52) | server_srv int-4 16-TU strict sample 5,867 -> 5,864 (-3 net, +8 -11) and shifts GCC clone numbers away from retail's exact `.constprop.39`/`.part.1`/`.part.61` (proving retail built server_srv without SDK `CTraceListData`); client int-4 7-TU sample nets 0 with churn (`ParseValue` regresses exact -> named_diff), and ccl-hud's `bms_proxyuimessage` no longer uses `cbase.h`/PCH |
| cb-world-headers v3 (bms-cb-world-r2 8fa8eebd, blob 2f77ca42: plain `CNetworkVectorBase::DetectChange` passes `&out`) | rejected, superseded by (38) | the evidence is `bms_player` `PostThink`'s `m_angEyeAngles.SetX/Y/Z`; retail sends `m_angEyeAngles` with flag 3, so the member is a `CNetworkQAngleXYZ` (whose `DetectChange` already reports each component). Declared that way in `bms_player.h` it gives the same code without touching plain vectors, whose component offsets the engine doesn't map (flag 0: one offset per vector) |

### CSoundParameters is 176 bytes

Retail `CBasePlayer::PlayStepSound` copies the parameters into
`m_StepSoundCache[side]` with `rep movsl` of 0x2c dwords (176 bytes) and keeps
`m_usSoundNameIndex` at cache + 0xb0; the constructor stores on the stack
copy match our member order (channel, volume, pitch, pitchlow, pitchhigh,
soundlevel, play_to_owner_only, count, soundname, delay_msec, then the three
music floats at 0xa4/0xa8/0xac). `StepSoundCache_t` is 180 bytes by padding
alone; the server lane's "172 plus 4 bytes" reading put the index one field
early. Nothing to add here; bms-server-r2 only has to build with (14).

### Layout check (round 2)

`check_layouts.py` on int-1 25e6a604 with this branch's headers:
2538 ok, 1001 mismatch, 358 probe failures (round 1's last run: 1160 / 583 /
2154). In this lane's paths, 237 of the mismatches are one name-map
artefact: retail `vgui::Panel` slots 94-96 are two empty bodies and a
`return false` (`ApplyUserConfigSettings`, `GetUserConfigSettings`,
`HasUserConfigSettings` in Panel.cpp order, as ours), but the GameUI map
labels the second empty body `ApplyUserConfigSettings`. Other artefacts:
`IShaderDeviceMgr` slot 10 (implemented by `CShaderDeviceMgrBase`, so it is
`GetRecommendedConfigurationInfo`, not the map's `GetCurrentModeInfo`),
`vgui::IPanel` (map names of tiny forwarders shift with `IClientPanel`),
`IClient::IsReplay` / `IClientMessageHandler::ProcessSaveReplay` (behind
`REPLAY_ENABLED`, which the engine makefiles define but the probe does not),
`IServer` (kept, see entry 11). Real ones still open are listed under
"Not done".

## Integration state

With every change below, the lanes' current branches overlaid for their own
directories (engine `bms-engine-r2`, materialsystem `bms-matsys`, datacache,
studiorender, scenefilecache and soundemittersystem `bms-libs`, tier dirs
`bms-tier` plus `headers-appsystem-tier1.patch`) and the outstanding request
patches applied, the four engine-side modules compile (engine 171/171 TUs) and
measure:

| module | fn exact | fn % | bytes % |
|---|---:|---:|---:|
| engine_srv | 5867 / 6523 | 89.9 | 69.7 |
| datacache | 605 / 659 | 91.8 | 62.2 |
| studiorender | 893 / 931 | 95.9 | 89.0 |
| materialsystem | 3562 / 3625 | 98.3 | 80.2 |

(Baseline at 240f87d5: 71.1, 63.8, 85.4 and 72.4 % of functions.)

## Requests from other lanes

| request | decision | why |
|---|---|---|
| engine-max-edict-bits | already in (2) | identical |
| engine-iappsystem | rejected, superseded by (1) | same slots, but keeps `m_bIsPrimaryAppSystem`; retail `CTier1AppSystem::Connect` has no flag test (libs, dedicated and this lane all show it) |
| engine-netchannel-tempents | applied (5) | found here too |
| engine-spatialpartition | applied (6), replaces this lane's version | superset (adds `PARTITION_CLIENT_TRIGGER_ENTITIES`) |
| engine-staticprops | applied (8) | `ICollideable` part identical to this lane's |
| engine-modelinfo | applied (8) | identical to this lane's |
| engine-sendprop-priority | applied (9) | |
| engine-ray-worldaxis | applied (10) | |
| engine-server-interfaces | applied (11) | bms-server must update `CServerGameClients::ClientActive` |
| engine-bspfile, engine-multiblend-disp | applied (12) | |
| engine-tier1-gettier | not mine (bms-tier); same as `headers-appsystem-tier1.patch` | |
| tier-appsystem | rejected, superseded by (1) | keeps the primary-app-system flag (see above); slots identical |
| tier-icvar-cvar-linkage | applied (4) | needed by bms-tier's `interfaces.h` |
| tier-engine, tier-tier23-interfaces | not mine (engine, tier2/tier3) | applied locally for the integration build |
| bms-tier `public/interfaces/interfaces.h` | adopted byte for byte (4) | avoids an add/add conflict; superset of this lane's file |
| dedicated-appsystem-csgo | `IAppSystem`/tier2/tier3 parts identical to (1); `IAppSystemGroup` part applied (4); `public/tier1/tier1.h` part is bms-tier's (same as `headers-appsystem-tier1.patch`); `appframework/sdlmgr.cpp` is unowned | |
| dedicated-ifilesystem-vpk | applied (13), replaces this lane's version | all six return void |
| dedicated-crypto-cryptopp561, dedicated-zip_utils-memdbgon | applied (16) | byte-exact gains in dedicated_srv |
| dedicated-stringpool | not mine (`public/tier1`) | |
| libs-idatacache, libs-scenefilecache | applied (14), replace this lane's identical versions | |
| libs-istudiorender, libs-soundemitter | applied (14) | |
| libs-shaderapi | applied (15) | |
| libs-iappsystem, libs-tier1-appsystem, libs-tier0-telemetry, libs-tier1-utlmemory, libs-tier1-utlrbtree | superseded / not mine | marked superseded by bms-libs |
| libs-tier1-convar | not mine (`public/tier1`) | |
| matsys-headers | applied (15), replaces this lane's partial `IMaterial`/`ITexture`/CSM version | verified against all 24 materialsystem TUs; measured 82.1 % here vs 90.0 % in bms-matsys |
| matsys-icvar | applied (4) | identical to this lane's |

Saved overlays (`/Volumes/Storage/sco/bms-survey/requests/`): the
public/common parts of `engine-overlay-f1b4b064.patch` are exactly the engine
request patches, and `tier-overlay-e0ca326e.patch` is the tier requests; nothing
extra to take.

## MAX_EDICT_BITS: 12

The datatables lane's 23-bit EHANDLE props do not imply 13. Retail
`SendProxy_EHandleToInt` masks the serial with 0x7ff and shifts it by 12
(`iSerialNum << MAX_EDICT_BITS`), so the 23 bits are 12 index bits plus an
11-bit serial (`NUM_NETWORKED_EHANDLE_SERIAL_NUMBER_BITS` 11). Engine
`g_FreeEdicts` (`CBitVec<MAX_EDICTS>`) is 0x200 bytes (4096 bits), retail
`CClientFrame` is 540 bytes (engine lane), and server code masks handle
indices with 0x1fff and shifts by 13 (`NUM_ENT_ENTRY_BITS` = 12 + 1, about
4,900 sites). With 13, the mask would be 0x3fff.

## Outstanding requests to other lanes

- bms-tier: `headers-appsystem-tier1.patch` (no primary-app-system flag,
  `GetTier`; bms-tier's `tier1.h` still has the flag and does not compile
  against this branch's `CTier0AppSystem`), `headers-cvar-tier.patch` (CCvar
  Vector overload stub).
- bms-engine: `headers-vengineserver-engine.patch` (`ManageAddonsForActiveSession`,
  `GetWorkshop`), `headers-enginetrace-engine.patch` (EngineTrace004 stubs and
  the `GetPointContents` caller), `headers-matsys-engine.patch`
  (`BindLocalCubemap` origin argument), and tier's `tier-engine.patch`.
- bms-server: `headers-ifaces-server.patch` (`CAI_MoveProbe` trace list via
  `enginetrace`, `CCollisionProperty` without `OnPreQuery_V1`, with
  `GetRequiredTriggerFlags`/`GetVPhysicsObject`), and the three-argument
  `CServerGameClients::ClientActive( edict_t *, bool bLoadGame, bool bIsFakeClient )`.
- bms-client: `IClientRenderable::GetColorModulationAlpha` /
  `GetMaterialVarsToColorModulatate` on its implementers, `ICollideable` as above.

## Entries

### 1. CS:GO-era app-system framework (48aa4ac8)

- `IAppSystem` gains `GetDependencies()`, `GetTier()` and `Reconnect()` after
  `Shutdown()` (every app-system interface's vtable is 3 slots longer;
  `IDataCache`'s "+0x0c" call offsets). `AppSystemInfo_t` and the new
  `AppSystemTier_t` move into `IAppSystem.h`.
- `CBaseAppSystem` implements them (`NULL`, `APP_SYSTEM_TIER_OTHER`,
  `ReconnectInterface()`); `CTier0AppSystem` is empty (no primary-app-system
  flag); `CTier2AppSystem`/`CTier3AppSystem` (and the dm variants) connect
  unconditionally and override `GetTier()`. `CFileSystemPassThru` forwards
  the new methods.
- Evidence: `_ZTV` of every `CBaseAppSystem<...>`/`CTierNAppSystem<...>` in
  the `_srv` modules; retail `CTier1AppSystem::Connect` has no primary check.
- Metric: engine_srv 71.1 -> 73.8 %, datacache 63.8 -> 74.8 %, studiorender
  85.4 -> 89.2 %, materialsystem 72.4 -> 73.3 %, server_srv 9571 -> 9645 of
  19,409 (49.3 -> 49.7 %; the commit message's 9632 came from a build with
  stale objects and is corrected here).

### 2. Edict and EHANDLE limits (bb918d77)

- `MAX_EDICT_BITS` 12 and `NUM_NETWORKED_EHANDLE_SERIAL_NUMBER_BITS` 11, see
  above. engine_srv 73.8 -> 76.5 % (+167). The server number in the commit
  message (9632 -> 9743) is from a build with stale objects and was not
  re-measured.

### 3. `IVEngineServer` (41470a5d)

- `ManageAddonsForActiveSession( bool, const char *, const char * )` after
  `GetIServer()` (slot 120) and `IWorkshop *GetWorkshop()` after
  `SetPausedForced()` (slot 125). Retail `ManageAddonsForActiveSession` is
  empty, `GetWorkshop` returns the engine's `g_pWorkshop`; the server calls
  slot 125 on `engine`. engine_srv +4. The server number in the commit message
  (+91) is from a build with stale objects.

### 4. App-system follow-ups (510db395)

bms-tier's `interfaces.h`, bms-dedicated's `IAppSystemGroup.h`, `icvar.h`
linkage and Vector overload.

### 5. `INetChannelInfo::TEMPENTS` (94757f79)

### 6. Spatial partition callbacks (e4e2bc44)

### 7. CS:GO `IEngineTrace` (de1c1ee6)

`GetPointContents( pos, contentsMask, ppEntity )`, `GetPointContents_WorldOnly`
at slot 1, `ITraceListData *`, `CBrushQuery &`, CS:GO `GetBrushInfo` and seven
new methods; `ITraceListData`, `CBrushQuery`, `BrushSideInfo_t`,
`DebugTraceCounterBehavior_t`. engine_srv +17 with the stubs.

### 8. Static props, `IClientRenderable`, `ICollideable`, `IVModelInfo` (5092d26f)

### 9. Send-prop priority (86a309f1)

### 10. `Ray_t::m_pWorldAxisTransform` (4811efbb)

### 11. `IServer::GetNumHumanPlayers`, three-argument `ClientActive` (7594c509)

### 12. World lights v1, multiblend displacements (2ab34c47)

### 13. `IFileSystem` VPK slots (5b6f4104)

### 14. bms-libs headers (6f912a2f)

### 15. Material system and shader API (90209237)

### 16. `crypto.cpp` on Crypto++ 5.6.1, `zip_utils.cpp` without memdbgon (8d1ac18b)

### 17. SDK 2013 MP `p4lib/ip4.h` and `game/client/iviewport.h` (9701b5bd, 35629896)

Byte for byte the SDK MP 0d8dceea files (build lane requests). `ip4.h` stays;
`iviewport.h` was reverted in (27).

### 18. Steamworks SDK 1.52 headers (from bms-int-1 f690b4e4)

bms-engine-r2's `steamworks152.py` output and `common/steamid.cpp`. Retail
engine_srv asks for SteamClient020 / SteamGameServer014 / SteamUtils010 /
SteamNetworking006 / HTTP 003 / UGC 015; bms-engine-r2 measured engine_srv
+55. Already in the baseline tree.

### 19. CS:GO multiblend displacement vertices, `InitDispInfo` flags (from bms-int-1)

`CoreDispVert_t` 0xe0 bytes, `DISP_INFO_FLAG_HAS_MULTIBLEND`,
`LUMP_DISP_MULTIBLEND` 61. bms-engine-r2: engine_srv +36. In the baseline.

### 20. `surfacedata_t` jump/land sounds (from bms-int-1)

bms-vphysics: vphysics +16. In the baseline.

### 21. VGUI proportional mode, sizers, `ISurface` shareable textures, `TextEntry`/`BuildGroup`/`SectionedListPanel` slots

bms-ui's three patches as int-1 applied them, plus bms-ui-r2's
`SectionedListPanel::SetProportional( bool, int )`. Retail `Panel` 215
slots (now equal, see the layout check above), `CMatSystemSurface` 186.

### 22. `IGameTypes`, five more languages, `CSteamAPIContext` without `ISteamTV`

bms-ui-r2. Retail engine_srv string table has the 31 languages in this
order; GameUI's `CSteamAPIContext` is 0x5c bytes.

### 23. `GPU_GBCsmData_t` definition, `RenderParamFloat_t`

bms-render (shaderapidx9 544/583 -> 1300/1383 with its CSM work).

### 24. CS:GO resource precache interfaces

bms-small-r2 (precachesystem.o 30/30, resourceaccesscontrol.o 32/32).
Kisak-Strike 4c2fdc3, only touched by its initial import.

### 25. Multiplayer `m_fFlags` block for Black Mesa (d6de6c5c)

server_srv 17043 -> 17125 (+82, 0 lost), B 55.6 -> 56.4 %.

### 26. `CNetworkVarBase`: `!=` in `Set()`, no value construction (40483720)

server_srv 17125 -> 17586 (+482, -21), B 56.4 -> 61.5 %; engine_srv
unchanged. The 21 losses (`runs/networkvar_server_srv.txt`) are mostly
entity factories and spawn/activate functions whose inlined constructors
store fewer members; worth a look for network vars that retail still
initialises.

### 27. `IViewPortPanel::GetPreferredActionSet` kept (3041b8a6)

Retail's 13-slot table and per-panel `GameActionSet_t` returns (see the
commit); the client name map's `GetAdditionalHeight` label for that slot is a
misattribution. Client panels implement it instead (request README).

### 28. `VEngineClient015`, `VClient018`, `IGameUI`, `IInputSystem` (857dfcee, 75c58406, 22110abb, bc56920d)

- `IVEngineClient`: bms-ui-r2's 164-slot recovery without its last slot
  (`IsInCommentaryMode` is `CEngineClient`'s own virtual; retail interface
  163 slots). Retail callees confirm the named appended slots
  (`CL_SolidMoved`, `CL_TriggerMoved`, `Steam3Client`, `CL_DecayLights`,
  `HostState_IsTransitioningToLoad`, `Host_IsSecureServerAllowed`).
- `IBaseClientDLL` VClient018: CS:GO `Connect`/`Disconnect` first,
  CS:GO two-argument `Init`, three retail-only slots at the end (81 =
  `DeleteNetworkedEntity`, called by the engine's
  `ClientDLL_DeleteNetworkedEntity`). Retail engine.so calls slot 0 from
  `ClientDLL_Connect` (0x2d8c50) and slot 1 from `ClientDLL_Disconnect`
  (0x2d8c90) and `ClientDLL_Unload`; both helpers are called from
  `CModAppSystemGroup`.
- `IGameUI : IBaseInterface`, `OnLevelLoadingStarted( levelName,
  bLocalServer, bShowProgressDialog )`; `IInputSystem` as bms-ui-r2 rebuilt
  it.
- Measured together with `headers-client-iface-engine.patch`: engine.so
  (map) 9903 -> 10009 / 10978 (+107, -1: `CEngineVGui::SystemNotification`),
  engine_srv 6234 -> 6242 (+8). The layout check now passes
  `IBaseClientDLL`, `IGameUI` and `IInputSystem`.

### 29. `ITraceListData` in `gametrace.h`; `vector4d.h` out of `cmodel.h`'s chain (19cfe694)

bms-ui-r2 and the engine lane saw two extra static initializers
(`vec4_origin`, `vec4_invalid` from `mathlib/vector4d.h`). Round 1's
`gametrace.h` included `engine/IEngineTrace.h`, which includes
`vector4d.h`. CS:GO declares `ITraceListData` in `gametrace.h` instead; done
the same way. Tested and rejected: also dropping `vector4d.h` from
`bspfile.h` (moving `CDispMultiBlend` to `builddisp.h`) lost 8 engine_srv
initializers that retail has (those TUs reach `vector4d.h` through
`iservernetworkable.h` -> `bspfile.h`, as in CS:GO). Result: engine_srv and
engine.so +1 each (`spatialpartition.o`), 0 lost. bms-ui-r2's inputsystem
still gets the constants through `eiface.h` -> ... -> `bspfile.h`; the same
chain exists in CS:GO, so retail inputsystem.cpp probably doesn't include
`eiface.h` (bms-ui-r2 to check).

### Network vars: what is and isn't settled (bms-cb-npc2-r2 question)

- `CNetworkVarBase::Set` with `!=` and no value construction: in (26).
  Retail's float store is `comiss` + `je` over the change call (fast-math
  `!=`), e.g. `CAI_Navigator::MoveClimb` at 0x4c44df.
- `CNetworkArray::Set` keeps `memcmp` (bms-cb-npc2-r2 confirmed retail calls
  memcmp there; `!=` lost 30 server functions here).
- Retail keeps the per-variable changers out of line (61 distinct
  `NetworkVar_*::NetworkStateChanged` functions in server_srv, e.g.
  `NetworkVar_m_flGravity::NetworkStateChanged(void*)`, 36 bytes, a virtual
  call to `NetworkStateChanged_m_flGravity`); ours inlines all but 18. Retail
  also has CS:GO's two-argument changer
  (`NetworkVar_m_vecVelocity::NetworkStateChanged(void*, void*)`), and the
  datatables lane's vector SendProp offset flags 1/3/5 are CS:GO's
  `NETWORKVAR_IS_A_VECTOR`/`_XYZ_FLAG`/`_XY_SEPARATEZ_FLAG`, so Black Mesa's
  `networkvar.h` is CS:GO-era. Switching `NETWORK_VAR_END` to CS:GO's
  two-argument form alone changed nothing (server_srv identical, still 18
  out-of-line changers). In `MoveClimb` the change path is the fall-through,
  so it is the changer's inlining, not block placement, that differs; the
  cause is open. Next step: port CS:GO's network var classes and the
  `SENDINFO` flag encoding together (`public/networkvar.h`,
  `public/dt_send.h`), which also addresses the SendProp offset flags.

### 30. `CViewSetup` with CS:GO's custom view/projection matrices and CSM fields

bms-client-r2: retail `CViewRender::CViewRender` builds its views at a
0x148 stride. Our SDK MP layout matches retail up to the ortho floats; CS:GO's
`m_bCustomViewMatrix` + `matrix3x4_t`, `m_bCustomProjMatrix` + `VMatrix` and
`const CVolumeCuller *m_pCSMVolumeCuller` (Valve text, Kisak-Strike 4c2fdc3
public/view_shared.h) then put every later member on a retail store: 56,
108, 176 (NULL), 228, 232 (aspect 0.0f), 236, 256 (bloom = 1), 257, 258, the
`VMatrix` at 260, a 1-bit field at 324 cleared with `andb $-2` (CS:GO's
`m_bCSMView:1`) and a byte at 325 (`m_bUnknown325`). sizeof 328 (clang
probe). Constructor statements follow retail's store order.

### 31. `CGameTrace::worldSurfaceIndex`, `OverrideType_t` (e189700d, f84fa71e)

Measured together with (30) on int-1 25e6a604: engine_srv 6243 -> 6245,
engine.so 10010 -> 10032 (+20 view-side from (30), +2 enginetrace.o),
server_srv 17592 -> 17597 (+6 -1), vphysics_srv 1337 -> 1339 (+3 -1),
studiorender_srv 906 unchanged (its gains need bms-small-r2's
studiorender code). Lists: `runs/viewsetup_trace_override_*.txt`.

### 32. bms-render-r2's shader headers (13d2a65e, 76af0857, e10c6772)

CS:GO `shadercombosemantics.h` (byte for byte Kisak-Strike 4c2fdc3) and
Crowbar's `cshader.h` dump macros, `MATERIAL_VAR2_USE_GBUFFER`,
`GPU_GBUFFER_MODE_ON`, `CBaseShader::UsingGBuffer`,
`VECTOR_RENDERPARM_WIND_DIRECTION` (10). Taken on bms-render-r2's
measurements (stdshader_dx9 1394 -> 1740) so integration 2 can build the
render modules; only shader DLLs and shaderapi include the changed parts.

For bms-render-r2: the G-buffer, god-ray and CSM state structs
(`GPU_GBufferState_t`, `GPU_GodRayState_t`, `GPU_GBCsmData_t`) still use
placeholder member names. The CS:GO tree has no Crowbar G-buffer or god-ray
state, so no names are recovered yet; this changelog will say so here when
any are.

### 33. CS:GO `IAppSystemGroup.h`, POSIX `FileSystem_GetFileSystemDLLName` (aa2f2972, f769fdb9)

bms-tier-r3. With its appframework files and the launcher fix: launcher
117 -> 118 / 118, dedicated_srv 1945 -> 1947, engine_srv +1, 0 lost
(`runs/tier_r3_*.txt`).

### 34. Backlog landed on the requesting lanes' measurements

Committed without a measurement here, in this order: `CMeshBuilder::End`
null-mesh `DevMsg` (1ddecc01), precache include case (f17531ae), arrays not
zeroed (d95ffe38), VTX `Vertex_t` 32-bit `origMeshVertID` (63c21113),
`ClientClass::m_pMapClassname` / `Ray_t::Init` order / 12-bit solid flags
(8c1b3b93), `IVRenderView` top-view slots (7431dab3, engine stubs in
`requests/headers-ivrenderview-engine.patch`), `IPrediction` server ticks
(4e549a77), `IGameTypes` (6c4f20f6), `k_App_BMS` (6000142d). Measured afterwards as one batch on the merged tree (9b6a8c98 with the
engine/launcher/appframework request overlays, the IVRenderView engine stubs
and bms-engine-r3's PreEntityPacketReceived caller with 0 ticks), against
the merged-tree run at f769fdb9: engine.so 10043 -> 10072 (+30 -1), engine_srv
6249 -> 6255 (+6), server_srv 17901 -> 17914 (+15 -2), materialsystem_srv
4344 -> 4351 (+7), studiorender_srv 906 -> 915 (+9; bytes 90.5 -> 97.2 %),
datacache_srv 709 -> 712 (+5 -2), vphysics_srv 1353 -> 1354. Losses:
StudioByteSwap::ByteswapVVD and ByteswapIKRules (VTX change, as bms-small-r2
predicted), IterateLightmapSamples (engine disp.o), and
CBaseAnimating::GetInputDispatchEffectPosition / Scorch. Lists:
`runs/backlog_*.txt`.

`CTraceListData` (bms-engine-r3): CS:GO's class (engine/cmodel_private.h in
Kisak-Strike 4c2fdc3: two vtables, `CUtlVectorFixedGrowable` brush list 64,
displacement list 32, entity and static-prop lists of 64
`collideable_handleentity_t`, mins/maxs, `CEngineTrace *`, a bool) is
exactly retail's 1352 bytes with our tier1 (clang probe). Every current
engine user (enginetrace.cpp `SetupLeafAndEntityListRay/Box`,
`TraceRayAgainstLeafAndEntityList`) uses the old members, so the header can't
change alone. bms-engine-r3: send the enginetrace.cpp side (CS:GO bodies)
as a request and the header lands in the same step.

### 35. `IVDebugOverlay` slot 7: line-offset `AddScreenTextOverlay`

From bms-server-r2: retail's `IVDebugOverlay` has an extra slot 7,
`AddScreenTextOverlay( flXPos, flYPos, iLine, flDuration, r, g, b, a, text )`,
after the SDK one (not in CS:GO), so every later slot is one further on.
For bms-engine-r3: `CIVDebugOverlay` must implement it
(`requests/headers-ivdebugoverlay-engine.patch` forwards to the existing
`CDebugOverlay::AddScreenTextOverlay` with a line offset). For
bms-client-r2: every `debugoverlay->` call past slot 6 shifts by 4 bytes on
rebuild; nothing to change in client code unless it implements the
interface.

### 36. Intake after integration 2 started (e3234fc6 .. f1880f61)

Scanned with `intake.sh` (new: lists every distinct request blob touching
these paths with its state against HEAD: applied, applicable or conflict;
blobs already decided are listed in `seen.txt`).

- bms-engine-r3: SDK `CTraceListData` out of `gametrace.h` and `int
  GetBrushInfo` (e3234fc6), landed in step with its EngineTrace004 port
  (f30fbcb2, engine_srv +70 there). CS:GO network-var flags in
  `SendProp::m_Offset` (40586d10): 194 retail server SendProps carry
  `NETWORKVAR_*` values 1/3/5 in bits 20+, and our unmasked `GetOffset()`
  crashed `SendTable_Encode` on changelevel; engine_srv +15, engine.so +12
  on bms-engine-r3. The server side (`SENDINFO*` ORing in the flags) is the
  network-var port below.
- Integration 2 parity: bms-render-r2's `COpenGLEntryPoints` (866643fb),
  bms-ui-r2's slot names / `DrawPrintText` bool / `CancelAnimation`
  (21b235cf), CS:GO `NDEBUG_PERSIST_TILL_NEXT_SERVER` 0.01023f and the
  32-byte `DmxElementUnpackStructure_t` (3bd758b6). The dmx struct is not
  CS:GO's (CS:GO adds bitfield members, 40 bytes); bms-cb-weapons-r2's
  retail tables are 32 bytes. bms-tier-r3 owns the matching
  `CDmxElement::UnpackIntoStructure( pData, pUnpack, pszSuffix )` body.
- `IVEfx` without `CL_AllocDlight`/`CL_AllocElight` in slots 4-5
  (f1880f61); they stay at the end for SDK callers (resolves the `IVEfx`
  item in "Not done").
- Held: `int EmitAmbientSound` (ui-enginesound). The engine implementations
  must change in the same merge; `requests/headers-enginesound-engine.patch`
  carries both sides (CS:GO text: client returns `S_StartSound`, server
  asserts and returns 0).

### 37. Intake after the restart (d41beb58 .. 5b0aa186)

The session restarted on the same branch after the 13:49 tool outage; its
uncommitted `networkvar.h` work was a subset of the port in (38). Merged
bms-tier-r3 (d4aafba5; tier paths only, no change under this lane's paths)
for `mathlib/camera.h`, which `ccl-world-b-viewsetup` includes.

- `gametrace.h` (e3234fc6) stays as landed. bms-engine-r3 ran the test the
  coordinator asked for: the SDK `CTraceListData` back in the header restores
  five of the six changed functions but costs engine_srv 22 and engine.so 27.
  No retail module has the SDK class (no `CTraceListData` strings or symbols
  outside engine/engine_srv, whose class is CS:GO's engine-internal one).
- `int EmitAmbientSound` (5b0aa186): bms-engine-r3 616c5284 has the engine
  half.
- CS:GO `MATERIAL_VAR_VERTEXFOG`, `MATERIAL_CULLMODE_NONE`,
  `MATSYS_VIDCFG_FLAGS_NO_WINDOW_BORDER` / `NoWindowBorder()` (d41beb58):
  enum and flag additions; the requesters measured their users (4WayBlend
  `InitParams` exact, CSM `RenderViews`' `CullMode( 2 )`, engine.so +59
  found).
- `CPotteryWheelPanel` 0x4d8 bytes (2c998a2a), CS:GO text.
- `VEngineClient015` slot 161 `bool IsWindowedBorderlessMode()` (87bfb43e).
  Retail's body (engine.so vtable 0xa6f644 + 8 = 0x2d59e0) calls slot 18 of
  the video-mode global, CS:GO `IVideoMode::NoWindowBorder()` on Linux; engine
  half in `requests/headers-windowedborderless-engine.patch`.

### 38. CS:GO network vars: flags in `SENDINFO` offsets, `networkvar_vector.h`

Answers the open item in "Network vars" above. `public/networkvar.h` gets
CS:GO's `CNetworkVarFlagsBase`, `FORCEINLINE` members, `NetworkVarType_`
typedefs and the two-argument `NETWORK_VAR_END`; `public/networkvar_vector.h`
is CS:GO's (`CNetworkVectorXYZ`, `CNetworkVectorXY_SeparateZ`,
`CNetworkQAngleXYZ`, `...ForDerived`); `dt_send.h`'s `SENDINFO`,
`SENDINFO_VECTORELEM` (positive offset now) and three-argument
`SENDINFO_STRUCTELEM` OR in `NETWORKVAR_OFFSET_FLAGS` (bits 20+, which
`SendProp::GetOffset()` has masked off since 40586d10). Text from Kisak-Strike
9cec48ae; this is bms-server-r2's `server-r2-networkvar-flags.patch` and this
lane's own draft reconciled into one version. The only code difference
between them:

- `DetectChange` follows retail, not CS:GO. CS:GO's XYZ variant also marks
  component 0 when y or z changes, and its XY_SeparateZ variant marks both
  `[0]` and `[2]` on any change. Retail server_srv makes exactly one change
  call per changed component: `CBaseEntity::SetLocalOrigin` (0x551240, XY_SeparateZ
  `m_vecOrigin` at 0x31c) reports 0x31c for x and for y and 0x324 for z;
  `SetLocalAngles` (0x551910, XYZ `m_angRotation` at 0x328) reports 0x328,
  0x32c and 0x330 for x, y and z alone.

The game half is bms-server-r2 f4eeed6e (CBaseEntity and CTEParticleSystem
vector types, CS:GO `SENDINFO_STRUCTELEM` call sites); its `cbase.h` fallback
turns itself off with this header. The engine half,
`requests/headers-networkvar-engine.patch` (bms-engine-r3), maps every
change offset an XYZ / XY_SeparateZ vector reports back to its prop for the
single-player local transfer. All three must reach the same integration:
without this header the SDK's negative `SENDINFO_VECTORELEM` offsets read
about 1 MB past the entity through the masked `GetOffset()`.

| module | before | after |
|---|---|---|
| server_srv (bms-server-r2 434669e9 + its game half) | 21,941 / 24,628 exact, bytes 69.8 % | 22,502 / 24,658 (91.3 %), bytes 78.0 % (+582, -21) |
| engine_srv (bms-engine-r3 875d50ba + engine half) | 6,503 / 6,698 | 6,503 / 6,698, 173/173 TUs compile |

Out-of-line `NetworkVar_*::NetworkStateChanged` in server_srv: 24 -> 50
(retail 61). The 21 server losses are small and scattered
(`CRestore::ReadFloat`/`ReadVector`/`ReadQuaternion`,
`CBaseEntity::UpdateTransmitState`, four `CBaseAnimating` helpers, the
`CPointCamera` factory). engine_srv's `BuildPropOffsetToIndexMap` stays
non-exact: retail's is CS:GO's `PropIndicesCollection_t` version (0x28d bytes,
four-argument `AddPropOffsetToMap`), the engine lane's follow-up.
bms-server-r2 measured its own version on its branch at +531 / -22
(89.2 -> 91.2 %, bytes 70.3 -> 77.6 %).

A/B on bms-server-r2 1983c07c (full server_srv builds, 785/785 TUs each):
its request header as filed (CS:GO `DetectChange`) 22,496 / 24,666; the
landed header 22,509 / 24,666 (91.3 %, bytes 78.0 %), +13 and nothing lost:
`CBaseEntity::SetLocalOrigin`, `SetLocalVelocity`, `SetViewOffset`,
`ApplyLocalVelocityImpulse`, `Teleport`, `SetModelIndex`, `Restore`, both
constructors and destructors, `CC_Ent_Dump` and a `CModelSoundsCache`
function.

### 39. VTX strip groups with either vertex layout (`optimize.h`)

Black Mesa's VTX files mix the 11-byte `Vertex_t` (int `origMeshVertID`)
and the classic 9-byte `OriginalVertex_t` per strip group, selected by bit
0x10 of `StripGroupHeader_t::flags`. Retail studiorender_srv tests that bit at
every strip-group vertex read (`CountFlexedVertices` 0x851b8,
`R_StudioBuildMorph` 0x85756, `BuildDecalBoneMap` 0x86338,
`R_StudioCreateSingleMesh` 0x89910, `R_StudioBuildMeshGroup` 0x88003). Adds
`STRIPGROUP_USES_INT_VERTEX_ID` (bms-small-r2's name; CS:GO has no 0x10),
`pOriginalVertex`, `GetOrigMeshVertID` and `GetVertex`. Only an enum value and
inline accessors, so nothing changes until callers use them. bms-small-r2's
numbers with its studiorender callers: studiorender_srv objects 927 / 935
exact (three of the five functions above exact), and integration 2's smoke
subsets pass with our studiorender_srv. Engine, server and client code that
reads `pStripGroup->pVertex( i )` should move to the accessors.

### 40. `VEngineClient015` slots 160 and 162: `GetWorkshop()`, `GetBaseDirectory()`

Slot 162 (0x2d5100) returns the address of a 0x104-byte `.bss` array whose
GOT entry sits 0x120 after the `com_gamedir` one and 0x120 before the
`com_token` one, the same spacing as engine_srv's symbols, so it is
`const char *GetBaseDirectory() { return com_basedir; }` (bms-ccl-hud's name;
its controller-info TU passes it to `V_MakeAbsolutePath`). Compiles to
retail's instructions.

Slot 160:

bms-ccl-hud's name, checked in retail engine.so: the slot-160 body (vtable
entry 0xa6f648 -> 0x2d9b00) and `CVEngineServer::GetWorkshop` (0x52f2f0) are
the same 24 bytes loading the same GOT slot (0xafdff4 - 0x884), so the client
gets the engine's `CBlackMesaWorkshopBase`. Engine half:
`requests/headers-getworkshop-engine.patch` (bms-engine-r3 0f008080);
`CEngineClient::GetWorkshop` compiles to retail's instructions. Client callers
can use it in place of the `Unknown160` placeholder.

### 41. `public/engine/IEngineMixer.h`, `public/IOcclusionTracker.h`

bms-ccl-world-a-r2's declarations from its TUs 240 and 265, unchanged:
`IEngineMixerClient` / `IEngineMixerChannel` (engine.so RTTI
`CEngineMixerClient`; client.so connects `IEngineMixerClient001` right after
`IEngineSoundClient003`) and `IOcclusionTracker : IAppSystem`
(`OcclusionTracker001`, exposed by client.so TU 265). The file names are
guesses (no retail paths). New files only; nothing includes them yet.

### 42. `GPU_NIHI_SHIELD_DATA_t::bSkipImpactPoints`

bms-render-r2 (1f2091d0, lane-render.md Handoff): retail's
nihi_vortex_Shield combo text reads `shieldState.bSkipImpactPoints`, so the
first field (ours `m_bEnabled`) takes that name. No code on any `bms-*`
branch reads the field; layout unchanged.

### 43. CS:GO `SendProxy_Color32ToInt32` in `dt_send.cpp` / `dt_send.h`

bms-cb-world-r2's `newlights.cpp` sends a `color32` through it, and retail
server_srv has it in `dt_send.o` (0x403470, between
`SendProxy_VectorXYToVectorXY` and `SendProxy_StringToString`, which is where
CS:GO's source position after `SendProxy_Int32ToInt32` puts it). Kisak-Strike
9cec48ae text. server_srv `dt_send.o`: 46 / 48 -> 47 / 49 exact, the new
function exact, nothing else changed. bms-cb-world-r2 can drop its local
declaration; server.so needs this for the link.

### 44. Network arrays don't construct their elements (`networkvar.h`)

bms-cb-npc3's request: `CNetworkArray`'s constructor without the
`NetworkVarConstruct` loop. (34) already made the scalar overloads empty, so
the loop only remained for element types with their own non-empty overload
(`Vector`, `QAngle`, `Quaternion`, `string_t`). Measured in tree `x`
(bms-server-r2 1983c07c with this branch's 71ae94b4 headers) on the five
server_srv TUs with such arrays, against `hr4p`'s objects: 698 -> 704 / 813,
+6 -0 (`CEnvScreenOverlay`, `CPlayerLocalData` and `CTEBeamSpline`
constructors, C1 and C2 each); `physics_prop_ragdoll` and `player`
unchanged. The requester measured +2 (Shield constructor, Front send table).
Client: the only such array is `audioparams_t::localSound`; retail
`C_BasePlayer::C_BasePlayer` (client.so 0x4e55d0, 7,634 bytes) has no
zeroing loop for it, while bms-client-r2's `c_baseplayer.o` (obj_r12, 7,682
bytes) has the 12-byte-stride loop over +0x1190..+0x11a4, which with its
padding is the 48-byte difference.

### 45. `NET_SignonState::m_szMapName`; `VEngineClient015` slots 154 and 158

bms-engine-r3's two requests for its `SetSignonState` / loading-plaque work.

`common/netmessages.h`: retail engine_srv's `NET_SignonState` destructor
(0x3bbf0) frees a `CUtlVector` whose memory pointer is at +0x18 and size at
+0x24, so the message carries a `CUtlVector< char > m_szMapName` after
`m_nSpawnCount` (not networked; the engine lane fills it). Measured in tree
`m` (bms-engine-r3 0f008080) on the seven engine_srv TUs that use the
message, header alone: 932 -> 943 / 965 exact, +11 -0 (the three
`NET_SignonState` destructors, `CUtlVector<char>` D1/D2,
`CBaseClient::ConnectionStart`, `CHLTVClientState::SetSignonState`, and
`WriteServerInfo` / `WriteSignonData` of the HLTV and replay recorders).
Only engine files use `NET_SignonState`.

`public/cdll_int.h`: the requester's bodies are CS:GO's, so the slots take
CS:GO's names (Kisak-Strike 9cec48ae): 154 `bool DoesLevelContainWater()
const` (`host_state.worldbrush->numleafwaterdata != 0`), 158 `const char
*GetSaveDirName()` (`saverestore->GetSaveDir()`). No client code on any
`bms-*` branch calls either slot. Engine half:
`requests/headers-cdll-slots-154-158-engine.patch`; with it
`cdll_engine_int.o` (engine.so) compiles and both bodies are
instruction-identical to retail (0x2d9aa0, 0x2d9ad0).

### 46. `GPU_NIHI_SHIELD_DATA_t::m_vecParams`

bms-ccl-npc-weapons (69bcc1c6, requests/ccl-npc-weapons-notes.md session 7):
the field at +0x24 (`int m_nData0[3]; float m_flData1;`) is a float4 like its
neighbours. The prop shield writes its absolute origin there and the front
shield its fire colour, and both shaders (`nihishield`,
`nihi_vortex_shield`) upload the block from `m_vecData0` as 23 float4
constants. Now one `Vector4D m_vecParams` (name ours). Same size and offset;
the later arrays keep their names because bms-render-r2 reads
`m_vecData3[0]`. The only code that used the old members is the requester's
`reinterpret_cast< Vector4D & >( state.m_nData0 )` in `c_npc_nihi_Shield.cpp`,
which becomes `state.m_vecParams`.

### 47. CS:GO `CParticleCollection::m_flPrevSimTime`, `m_flTargetDrawTime`

bms-ccl-npc-weapons: CS:GO's two floats after `m_flCurTime` put `m_pDef` at
retail's +0x48 (ours was +0x40); its xort / xortEB `ClientThink` are exact
with them. server_srv links the particles library with symbols, so measured
there in tree `x` (bms-server-r2 1983c07c + this branch's headers), all ten
`particles/` TUs plus `particlesystemquery.cpp` against `hr4p`: 163 -> 191 /
246 named functions exact, +28 -0, bytes 43.5 -> 59.4 % (27 in
`particles.o`, mostly `CParticleCollection` members, and
`CParticleSystemQuery::GetRandomPointsOnControllingObjectHitBox`). Nothing
reads the new members yet.

### 48. Material-system state structs: next-gen bloom fields, godray constructor, Xog layout

- `GPU_NEXTGEN_BLOOM_t` (bms-render-r2 `render-headers-nextgenbloom`): retail
  stdshader_dx9 `BlurFilterY::OnDrawElements` (0x56960) and
  `Downsample_nohdr::OnDrawElements` (0x6e250) read a bool at +0, a float at
  +4, a bool at +8 and four floats at +0xc..+0x18. Names from
  `C_EnvTonemapController`'s next-gen bloom members. Still 28 bytes.
- `GPU_GodRayState_t` and `GPU_XogState_t` (bms-small-r2
  `small-gpu-xog-godray`): with them shaderapiempty_srv.so is byte-identical
  to retail after the build-id/debuglink patch (756 / 756 functions,
  requester's measurement). Xog: retail copies 0x80 dwords (`rep movsd`) and
  guards the static with an empty constructor, which `Vector` + 125 ints
  reproduces (real members unknown). Godray: the default constructor sets
  `m_flData1` (+0xa4) to -1.0f. Checked in retail shaderapidx9 as well:
  `CShaderAPIDx8::CShaderAPIDx8` (0x47260) stores 0xbf800000 to +0xeec
  among its member initialisers, and +0xe48 is `m_GodRayState` (its first
  float is written at 0x2dd1e and read at 0x30489; the constructor body
  clears 0x128 bytes from it). bms-ccl-world-b's `CNewGodRayState` wrapper
  does the same store by hand and can go.

Layouts unchanged (sizes 28, 0x200, unchanged godray). Nothing on any
`bms-*` branch aggregate-initialises the godray struct.

### 49. CS:GO `CBaseShader::GetShaderAPITextureBindHandle( ITexture *, ... )`

bms-render-r2 `render-headers-texture-bindhandle`: retail stdshader_dx9.so
has the overload at 0x14db60 (after the int-var version, before
`BindTexture`, as in CS:GO's `BaseShader.cpp`); Crowbar's CSM passes call it
about 20 times. Declaration only (the body is bms-render-r2's), non-virtual;
the requester rebuilt stdshader_dbg / stdshader_dx9 with no other function
change.

### 50. Crowbar's language helpers in `common/language.cpp`

bms-ui-r2 `ui-language-bms`: `GetBMSLanguageForVGUILocalizationName` and
`IsLanguageSupportedBMS` over a table of the 31 shipped languages (GameUI's
Audio page calls the first). Retail engine_srv and server_srv both have them
in `language.o`, right after `GetLanguageVGUILocalization` (engine_srv
0x2b6c0, 0x2b750, 0x82 bytes each), which is where the patch appends them.
server_srv `language.o` in tree `x`: 7 / 7 -> 9 / 9 exact, both new
functions exact (the requester saw the same in GameUI).

### 51. `CDmxElement::UnpackIntoStructure` / `AddAttributesFromStructure`, retail shapes

bms-tier-r3 (852ba715): Black Mesa has only the suffix
`UnpackIntoStructure( pData, pUnpack, pszSuffix = NULL )` (no size-checked
overload) and CS:GO's non-template `AddAttributesFromStructure( const void *,
pUnpack )`. Requester's numbers with all halves: dmxloader +2 in server_srv,
`particles.o` +6, nothing lost. This is the `public/` half; the
`dmxloader/dmxelement.cpp` and `particles/particles.cpp` halves are on
bms-tier-r3 (fe2a355b), and neither side compiles without the other. Other
callers on `bms-*` branches: `AddAttributesFromStructure` callers compile
unchanged; the only size-passing `UnpackIntoStructure` callers are
`replay_ragdoll.cpp` (`$BUILD_REPLAY`, not in the BMS client) and TF's
`tf_hud_statpanel.cpp`.

### 52. SDK `CTraceListData` back in `gametrace.h` for the game DLLs: held

bms-ccl-hud's request restores the class (unused by any game TU) under
`#if !defined( ENGINE_DLL )`, so the engine keeps its CS:GO class and the
engine losses from (37) don't recur. Its evidence is client.so only: rapidjson
`ParseValue`, `ProxyUI_GetServerFilters` and a `CUtlVector::InsertBefore`
become exact (lane 609 -> 612 / 1074), through GCC inlining differences
caused by the class's `CUtlVector<int>` / `CUtlVector<IHandleEntity*>`
members.

server_srv, tree `x` (bms-server-r2 1983c07c + this branch's headers), 30
TUs (the 8 that use those vector types plus the 22 largest), with and
without the patch (`hr6g` / `hr6h`, the 10 that moved rebuilt without it):
2606 -> 2592 / 2782, +10 -24. Gains `SetAbsVelocity`, `CFuncTank::NPC_Fire`,
`CCollisionEvent::FlushQueuedOperations`, ...; losses `CBaseEntity::Teleport`,
five `func_tank.o` functions, three `CBreakableProp` functions,
`CRestore::ReadInt` / `ReadVMatrix`, ... So the server prefers the current
header. The same broad inlining shift probably happens in other client TUs,
which the requester didn't build, so a `CLIENT_DLL`-only version also needs
a whole-client before/after (bms-client-r2's tree) before it lands. Lists:
`/Volumes/Expansion/mac-ports/blackmesa-work/headers-r2/res_tld_{b10,a10}.json`,
sample `runs/tld_sample.txt`.

Whole client, session 6 (tree `c`: bms-int-3 bfdca51a + this branch at
90739448, int-3's makefile; `hdc-b` without, `hdc-t` with the class under
`#if defined( CLIENT_DLL )`; 646 of 653 TUs in both, the same 7 failures),
matched against client.so through the name map:

| | without | with |
|---|---:|---:|
| named exact | 10,575 / 11,864 | 10,572 / 11,869 (+18 -21) |
| found anywhere | 15,792 / 17,607 | 15,782 / 17,607 |
| exact-matched retail bytes | 2,415,996 (42.3 %) | 2,442,458 (42.7 %) |

Gains are mostly large animation functions (`bone_setup.o` x5,
`C_BaseAnimating::BuildTransformations`, `C_BasePlayer` ctor,
`CClientShadowMgr` ctor); losses are template `Grow` / `InsertBefore`
instances, five `C_RecipientFilter` functions and physics helpers. Fewer
functions either way, so it stays held: not net positive by count, though
it is by bytes. List: `runs/tld_client_whole.txt`.

### 53. CS:GO inline `CViewSetup::ComputeViewMatrices`

bms-ccl-world-b: CS:GO's `view_shared.h` text (Kisak-Strike 9cec48ae: the
`mathlib/camera.h` include, the declaration, and the inline body returning
the aspect ratio at the end of the file). Retail client inlines it into
`CFullCSMState::Update` (0x4ff980), which is exact with it (requester).
`camera.h` (bms-tier-r3 0f7991cd, already merged) adds only includes and
externs. engine_srv in tree `m` (bms-engine-r3 0f008080 + this branch's
overlays): the 62 non-PCH TUs that include `view_shared.h` rebuilt with it
(`hr6v`) against the same TUs without it: no function changes
(`dt_localtransfer.o`, the only TU that differed from the older `hr4ep`
baseline, rebuilt without the patch gives the same 30 / 31). server_srv has
no TU that includes the header.

### 54. `AnimationController::QueueAnimationCommand` (float and `Color`)

bms-ccl-world-a-r2: retail's non-cancelling variants of
`RunAnimationCommand` (client.so 0x835b20 / 0x835cc0, no "remove previous
animations on this variable" loop; 125 HUD call sites). Declarations only;
the bodies are in bms-ui-r2's `vgui_controls/AnimationController.cpp`, which
it confirmed exact in client.so and GameUI.so (b91edfc6). Both lanes can drop
their overlay.

### 55. Typed `GPU_XogState_t` and `GPU_GodRayState_t`, keeping retail's copy shapes

Two requests that rename the placeholders in (48)'s structs:
bms-render-r2 `render-headers-xogstate` (Xog fields from retail GBXog's combo
texts `xogState._nColorMode` / `_nVolHeightEnabled` and its constant uploads
from +0x10 and +0x130; other names from bms-client-r2's `NewXogParams_t`) and
bms-ccl-world-b `ccl-world-b-godraystate` (643c2bb7; god-ray floats and
matrices named from `CNewPostProcess`, offsets unchanged). As filed, each
loses one function in shaderapiempty_srv, because the member types change
how the struct is copied (bms-small-r2's shaderapiempty.cpp f250411f in tree
`m`, baseline 740 / 741):

| header | `GetXogState` (retail 92 B, `rep movsd`) | `GetGodRayState` (retail 989 B, member-wise) |
|---|---|---|
| (48) | exact | exact |
| render-r2's Xog: `Vector4D` members | differs (`Vector4D` has a user copy constructor, so the copy becomes member-wise) | exact |
| ccl-world-b's god ray: tail as `float m_flEllipse[8]` + 4 floats | exact | differs (no member with a user copy constructor left, so the copy becomes a block copy) |
| landed: Xog `float[4]` instead of `Vector4D`; god-ray tail kept as three `Vector4D` | exact | exact |

So the Xog four-vectors are `float _vX[4]` (the `VMatrix` members keep the
static's guard, as `Vector` did in (48)); render-r2's `gbxog.cpp` already
passes `xogState._vCenter` / `_vColorTop` as float pointers. The god ray keeps
ccl-world-b's names up to `m_flOuterWidth`; its last 48 bytes are
`Vector4D m_vecEllipse0, m_vecEllipse1, m_vecDiskParams` (ccl-world-b's
eight ellipse/rotation floats and the alpha-disk / tone-map four). Sizes
0x128 / 0x200, `m_flData1` still +0xa4 (static_assert probe). The shader
renames in ccl-world-b's patch (`m_flDepth`, `m_nSampleCount`, `m_bWorldSpace`,
`m_matWorldSpace`, `m_flDensity`, `m_vecColorInner`) all exist as filed.

shaderapidx9 as well (bms-render-r2 reported that `Vector4D` / `VMatrix`
members cost it three functions, measured on its own header). bms-render-r2
78ea3ea8's `shaderapidx8.cpp` in a detached checkout
(`/Volumes/Expansion/mac-ports/blackmesa-work/headers-r2/r`), compiled with
this branch's `imaterialsystem.h` varying only the two structs, matched
through the shaderapidx9 name map:

| Xog / god ray | `shaderapidx8.o` exact | bytes |
|---|---:|---:|
| landed: `float[4]` + `VMatrix` / named with `VMatrix`, `Vector`, `Vector4D` tail | **593 / 624** | 77.6 % |
| render-r2's all-plain Xog (blob 2eebb743) / landed god ray | 590 / 624 | 68.9 % |
| all-plain Xog / (48)'s god ray | 590 / 624 | 68.9 % |
| (48): `Vector` + `int[125]` / (48) | 589 / 623 | 68.8 % |

The landed version gains `ResetRenderState` (8,049 B),
`CreateDepthTexture` and `SetVertexShaderStateSkinningMatrices` over the
all-plain Xog. So it stays. render-r2's 593 / 624 baseline equals the landed
number.

### 56. `IServerGameClients` slot 18: `ClientFullyConnect( edict_t * )`

bms-server-r2 (d6309610 open item). Retail server_srv's `CServerGameClients`
vtable has 19 slots; slot 18 is `CServerGameClients::ClientFullyConnect(edict_t*)`
(0x8c7770, a forwarder to the global `ClientFullyConnect(edict_t*)` that
bms-server-r2 already has in `bms/bms_client.cpp`). CS:GO declares the same
method after `ClientActive`; Black Mesa appended it, so it goes after
`ClientSpawned` with CS:GO's declaration text. No interface version change
(retail keeps `ServerGameClients004`). Retail engine_srv doesn't call slot 18
through `serverGameClients` (no `*0x48` call in `CGameClient`/server code), so
there's no engine half.

`CServerGameClients` is the only implementer and becomes abstract without the
override, so the server half lands in the same merge:
`requests/headers-clientfullyconnect-server.patch` (`gameinterface.h`
declaration, `gameinterface.cpp` forwarder before `ClientPutInServer`, where
retail places it). Tree `x` (bms-server-r2 1983c07c), `gameinterface.o` with
and without both halves: 262 / 274 -> 263 / 275 exact, +1 -0
(`ClientFullyConnect`).

### 57. `CParticleCollection` attribute tables in CS:GO's layout

bms-ccl-world-a-r2 (79318941, `ccl-world-a-particlecollection-attribute-tables`):
CS:GO's `m_nAttributeMemorySize` and `m_pPreviousAttributeMemory`, and its three
`CParticleAttributeAddressTable`s (current, initial, previous frame; each the
pointer array then the stride array) written as plain arrays, which fills the
0x110-byte gap after (47). Same order as Kisak-Strike 9cec48ae
`public/particles/particles.h`. Tree `x`, the ten `particles/` TUs plus
`particlesystemquery.cpp` against (47)'s `hr6p`: server_srv 191 -> 218 / 246
named exact, +27 -0, bytes 59.4 -> 69.0 % (all in `particles.o`:
`CParticleCollection` bounds, translucency/batching queries, `Render`,
`SkipToTime`, def-list linking, and `CParticleSystemMgr::CreateParticleCollection`
/ kill lists). Landed as filed with the comment shortened.
Client sample afterwards (coordinator request), tree `c` (bms-int-3 + this
branch 90739448), `particles_new`, `particle_property`, `c_particle_system`,
`particlemgr`, `particles_simple`, `c_te_effect_dispatch`, `fx_impact`,
`c_baseanimating` with and without the change: 680 -> 712 / 805 named exact,
+32 -0, found 879 -> 934 / 1044 (`CNewParticleEffect` control points,
`Update`, `StopEmission`; `CParticleMgr` update/retire/sim-list functions;
`CParticleProperty::StopEmission*`).

### 58. matsys_controls: `CPotteryWheelPanel::ResetView`, `CMDLPanel` bodygroups, colour picker handlers

bms-ui-r2 (45614f59, `ui-matsys-controls-bms`): a virtual
`CPotteryWheelPanel::ResetView()` before the private `OnPaint3D` (retail
GameUI slot 240; with it every `CMDLPanel` virtual sits in its retail slot and
`CMDLPanel::SetMDL( const char * )`, both `DoAnimationEvents` and
`CPotteryWheelPanel::OnKeyCodePressed` / `OnKeyCodeReleased` become exact,
`ResetView` itself exact; requester's GameUI measurement), Crowbar's
`CMDLPanel::SetBodygroup` / `ResetBodygroups` / `FindBodygroupByName`, and
`CColorPickerButton`'s three message handlers moved from private to
protected. Also `CMDLPanel::RemoveMergeMDL( MDLHandle_t )`, which bms-ui-r2
had committed straight into its copy of `mdlpanel.h` (b27016b4; the body is
in its `mdlpanel.cpp`). All bodies are in bms-ui-r2's `vgui2/matsys_controls/`,
so the two land together. Client classes derived from `CMDLPanel` (bms-ccl-hud
TU 276 `ProxyUICharacterPreview`) get the new slot from the header.

### 59. Crowbar's `common/steamid.cpp`

bms-ccl-hud (`ccl-hud-common-steamid-retail`, 08a927c7): `SetFromString` skips
leading spaces, tests the account-type prefix through `toupper` (retail keeps
the dead `'g'` / `'i'` compares; `'c'` stays raw), scans `"%d:%d"`, bounds the
unprefixed 64-bit path with `UINT_MAX`; `BValidExternalSteamID` has no
`k_EAccountTypeAnonUser` exception. The space skip shares a line with the `[`
test so later `Assert` line numbers stay. engine_srv doesn't get `UINT_MAX`
through its includes (the client does through `cbase.h`), so `<limits.h>` goes
on the blank line after the header comment, again keeping line numbers.
engine_srv in tree `m`, `steamid.o` against `hr4ep`: 4 / 8 -> 8 / 8 exact,
6,629 / 6,629 bytes (`SetFromString`, both string constructors,
`BValidExternalSteamID`); the requester has every `CSteamID` function in
client.so exact with it. Only `engine` (and bms-ccl-hud's client TU 2, which
includes the file) compiles it.

### 60. `IVRenderView`: render context on the six view/world-list entries

bms-ccl-hud's request (`ccl-hud-ivrenderview-push2dview-context`, 4e347df0)
changed `Push2DView` and `PopView`. Retail's `CVRenderView` table (engine.so
0xac4968 region, 55 `IVRenderView` slots, same order as ours) shows more:
slot 13 `DrawWorldLists` reads four arguments (0x54ac20), slot 21
`DrawTranslucentSurfaces` forwards four plus a bool to
`Shader_DrawTranslucentSurfaces` (0x54b420), slots 40/41 forward five to
`CRender` slots 24/25 (0x54ae40 passes an extra NULL depth texture), slot 42
`PopView` forwards two (0x54aef0), slot 52 forwards six (0x54b040); retail's
own `CRender::Push3DView` (0x3c8ae0) also takes the context. So all six take a
leading `IMatRenderContext *pRenderContext`: CS:GO's text (Kisak-Strike
9cec48ae `public/ivrenderview.h`) for `DrawWorldLists`, both `Push3DView`s,
`Push2DView`, `PopView`; `DrawTranslucentSurfaces` keeps our sort-index
parameters (CS:GO's takes a sort list instead; retail's body shows ours plus
the context).

Three halves, all needed in the same merge:
`requests/headers-ivrenderview-context-engine.patch` (minimal, compile-safe
`CVRenderView`), `requests/headers-ivrenderview-context-engine-full.patch`
(`IRender` and `Shader_DrawTranslucentSurfaces` take the context too; needs the
`gl_rmain.cpp` / `gl_rsurf.cpp` definitions changed), and
`requests/headers-ivrenderview-context-client.patch` (39 call sites in five
client files; a `CMatRenderContextPtr` declared where none was in scope).

| measurement | before | after |
|---|---:|---:|
| engine.so `view.o` (tree `m`, bms-engine-r3), minimal engine half, found exact | 61 / 69 | 60 / 69 |
| same, full engine half | 61 / 69 | 66 / 69 (both `Push3DView`, `Push2DView`, `PopView`, `DrawWorldLists` exact) |
| client.so, tree `c` (bms-int-3 + this branch 90739448), `viewrender`, `view`, `viewdebug`, `basemodelpanel`, `client_virtualreality` named exact | | +5 -0 (`CleanupMain3DView`, `CBaseWorldView` / `CReflectiveGlassView` / `CRefractiveGlassView::PopView`, `CClientVirtualReality::DrawMainMenu`) |

The engine name map labels the wrappers with our old mangled names, so named
counts there drop; the found counts are the comparable ones.

### 61. `RichText` text-stream accessors

bms-ccl-npc-weapons (`ccl-npc-weapons-richtext-textstream-accessors`,
03272dd0): inline `GetTextStreamCount`, `GetMaxCharCount`,
`GetTextStreamPosPixel`, `GetTextStreamPosFade` for Crowbar's chat history
(retail has no out-of-line copies, so they're inlined at their callers).
Requester: TU 517 `hud_chat.cpp` 37 -> 43 / 49. Its note said retail's
`m_bResetFades` is at +0x16a and ours at +0x168; ours is already +0x16a
(scout g++ probe: `_vertScrollBar` +0x164, `m_bRecalcLineBreaks` +0x1ac,
sizeof 564; retail's constructor stores the four bools at 0x16a..0x16d), so no
layout change. Client tree `c`: `hud_basechat.o` (includes `RichText.h`)
unchanged. Comment shortened.

### 62. `IClientEntityList::GetClientNetworkableArray`, `EntityCacheInfo_t` in the interface header

The "one extra unnamed slot" from the old Not-done list. Retail client.so's
`IClientEntityList` table (in `CClientEntityList`, offset 0x20014) has 10
slots in CS:GO's order; slot 9 (0x46a9b0) takes no arguments and returns
`&m_EntityCacheInfo[0]`, CS:GO's `GetClientNetworkableArray()`. Retail
0x46b120 writes a `short` at +6 of each 8-byte cache entry (CS:GO's
`CClientEntityList::SetDormant`), so the struct is CS:GO's three-field
`EntityCacheInfo_t`, which CS:GO declares in `public/icliententitylist.h`
(Kisak-Strike 9cec48ae text). Client half
`requests/headers-cliententitylist-array-client.patch` (bms-client-r2: drop
the nested struct, declare the override after `GetClientNetworkable` as in
CS:GO and retail's table order, body in the .cpp; `SetDormant` is left to the
client lane). Client tree `c`: `cliententitylist.o` +7 -0 (the
`...FromHandle` family and `HandleToEntIndex`). The engine can use the array
(CS:GO's engine does); nothing in this tree needs it yet.

### 63. `CascadedShadowMappingState_t` with CS:GO's member names

bms-ccl-world-a-r2 (c4ee2d1e, `ccl-world-a-csmstate-csgo-fields`): Kisak-Strike
9cec48ae's `m_vLightColor` (`Vector4D`), `m_vLightDir` + padding, and the
three `m_TexParams*` blocks in place of `m_flData2..6`, `m_nData1[3]` and
`m_matData0`; Crowbar's extra arrays named `m_vecCascadeNearFarRadius` and
`m_matCascadeWorldToView`. Same offsets (light colour +0xc, direction +0x1c,
tex params +0x2c..+0x5c). Since typed members changed copy shapes in (55),
measured at both copy sites with this branch's header and with the request:
shaderapiempty_srv (tree `m`) 740 / 741 both, `GetCascadedShadowMappingState`'s
static dummy exact both; shaderapidx9 `shaderapidx8.o` (tree `r`, bms-render-r2
78ea3ea8) 593 / 624 both, found 847 / 894 both. Its
`SetCascadedShadowMappingState` (retail 0x31d20, two struct assignments) isn't
exact either way, but its instruction sequence is closer with the request
(similarity to retail 0.935 -> 0.979; what's left is a few `mulss` stores
retail has in the body). Landed as filed.

### 64. Dynamic vertex buffer sizes (`imesh.h`)

bms-render-r2 (b354d1ac, `render-imesh-dynvb`): `DYNAMIC_VERTEX_BUFFER_MEMORY`
2048 KB and `_SMALL` 512 KB, retail's constants. Only shaderapidx9
(`meshdx8.cpp`, `shaderapidx8.cpp`) uses them; requester's shaderapidx9
measurement with it and its own `VERTEX_BUFFER_SIZE` change: named exact
1651 -> 1657, `shaderdevicebase` full, no regressions. Landed as filed.

### 65. bms-gameui-basemod: `Panel` navigation members protected, `CCvarSlider::GetCVarName`

New lane bms-gameui-basemod (Portal 2 BaseModUI-style menus in GameUI):
`gbm-panel-nav-protected` makes `m_sNavUpName` .. `m_NavToRelay` protected
(access only; GCC keeps the member order, so no layout change), and
`gbm-cvarslider-getcvarname` adds an inline `GetCVarName()` to
`common/GameUI/cvarslider.h`. Neither changes code in TUs that don't use them.
Landed as filed.

### 66. `CPotteryWheelPanel` CS:GO methods, `AnimationController::m_sVisible`

bms-ui-r2 (0cea42d6): the updated `ui-matsys-controls-bms` adds, on top of
(58), CS:GO's `CPotteryWheelPanel::OnMouseDoublePressed` (overrides Panel
slot 107, no new slot), `SetGridColor( int, int, int )` and
`SetParentMouseNotify( bool )` (the bitfield was already there from 37);
`ui-animationcontroller-visible` adds Crowbar's `UtlSymId_t m_sVisible` after
`m_sModelPos` (retail ctor stores it at +0x1b2, which was padding; no layout
change). Its current `vgui2/` sources use all of them, so only the "after"
side compiles there: detached bms-ui-r2 0cea42d6 (tree `u`, int-3's
makefiles) with this branch's headers, matched against GameUI.so:
`potterywheelpanel.o` 102 / 102 found exact (the four new methods included),
`mdlpanel.o` 71 / 72, `AnimationController.o` 103 / 105. Landed as filed.

### 67. `CompareExchangeShareableTextureLock` returns `uint32`

bms-render-r2 (6b494930, `render-shareable-lock-headers.patch`, blob 1f6d783b):
`IShaderAPI` and `ITexture` return the previous lock value instead of `bool`.
Retail shaderapidx9 `CShaderAPIDx8::CompareExchangeShareableTextureLock`
(0x2e840) is a `lock cmpxchg` returning the old value, and `SetTextureState`
(0x45300) compares the result with 0x4c7 and 0, which a `bool` can't hold.
Retail materialsystem `CTexture::CompareExchangeShareableTextureLock`
(0x73d00) passes EAX through, `CDummyTexture`'s returns 0; both fit either
type. Requester: shaderapidx9 named exact 1657 -> 1665 with its
`SetTextureState`/`ReadPixels` work. Must merge with bms-render-r2 6b494930
(`CShaderAPIDx8`, `CTexture`, mat_stub) and bms-tier-r3's
`render-shareable-lock-shaderapiempty.patch`; the overrides conflict without
them. vguimatsurface's `CTextureDictionary` keeps `bool` and converts.
Landed as filed.

`render-imesh-dynvb.patch` (blob aed12c40) is the same text as (64);
nothing more to land.

### 68. `GPU_GBufferState_t` typed and named, two retail god-ray names

Coordinator task: bms-render-gb and bms-render-r2 read the G-buffer and
god-ray states through placeholders.

God ray: retail stdshader_dx9 (Linux and Windows) keeps the stringified
combo expressions `state._nBlurSampleCombo` and `state.bWorldSpace ? 1 : 0`
(grblur's sample-count combo and grfinal's WORLDSPACE), so `m_nSampleCount`
is `_nBlurSampleCombo` and `m_bWorldSpace` is `bWorldSpace` (Xog's style,
`xogState._nColorMode`). With the old names those `.rodata` strings differ.
`m_flData1` (-1 by default, 1 while rays draw, grblur's first parameter) and
`m_nData0[6]` have no evidence and stay.

G-buffer state: no member names survive in any retail string, so the names
come from what bms-ccl-world-b's `CNewRenderer` (from retail) writes and the
shaders upload: +0x40 world-to-projection, +0x80..+0x33f the current light
(the client copies its 0x2c0-byte `newLightShaderData_t` there: centre,
extents, origin/range, colour/spec, ambient/cos inner, direction/cos outer,
cookie frame and matrix, six shadow matrices, rects and radii, angular
falloff, normal bias), 1/width, 1/height, camera origin, 1/shadow-atlas
size, projection-to-world, `m_bEnabled` (`EnableGBuffer`) and
`nr_shadow_filter_quality`. Unknowns: +0x00 and +0x3a0 matrices, +0x348/+0x34c
floats, the two light floats at +0x8c/+0x9c, the `Vector4D` at +0xe0.

The types come from retail's two copies. Copy construction
(`CShaderAPIEmpty::GetGBufferState`, retail 1909 B) moves the triples and the
64-byte blocks as dwords and the scalar floats / `Vector4D`s as floats; the
assignment `CShaderAPIDx8::SetGBufferState` (shaderapidx9 0x2d360, 0x412 B)
calls `VMatrix::operator=` for +0x00, +0x40, +0x100, each of +0x140[6], +0x360
and +0x3a0, and moves the triples as floats. That's `Vector` (trivial copy
constructor in this tree, user `operator=`) and `VMatrix`; `int[3]`/`int[16]`
(the old header) inline both as dwords, so our `SetGBufferState` was 0x606 B.
`float[3]` was tried too (dword moves in the assignment, wrong). The six
radii at +0x320 are dwords in both copies (`float[6]`). Layout probe: every
offset above and sizeof 0x3e8 / 0x128 unchanged.

| object (tree) | old header | this header |
|---|---|---|
| shaderapiempty_srv `shaderapiempty.o` (`m`) | | `.text`/`.rodata` identical |
| materialsystem `cmatqueuedrendercontext.o` (`r`) | | identical |
| shaderapidx9 `shaderapidx8.o`, bms-render-r2 6b494930 (`r`, amd64 image) | 590 / 618 named, 70.0 % B, found 850 / 887 | 590 / 618, 77.0 % B, found 851 |
| same, bms-render-r2 78ea3ea8 | 593 / 624, found 847 | 590 / 624, found 845 |

On 6b494930: `SetGBufferState` (not in the name map) is instruction-identical
to retail and retail's size; `ResetRenderState` gains;
`CommitUserClipPlanes` loses only through the assembler shortening one
forward `jmp` (`eb 0c`, retail `e9`), the known image artifact. The older
tree's three losses (`ResetRenderState`, `CreateDepthTexture`,
`SetVertexShaderStateSkinningMatrices`, the same three as render-r2's
all-plain arrays in (55)) are instruction-identical; they moved with the
size of `SetGBufferState` placed before them.

Requests (renames only, same codegen; `headers/gbstate_rename.pl` does them,
including (63)'s CSM names the render lanes haven't merged yet):
`headers-gbstate-names-render-gb.patch` (8 gb* shaders),
`headers-gbstate-names-render-r2.patch` (12 shaders),
`headers-gbstate-names-client.patch` (bms-ccl-world-b `newrenderer.cpp`,
`newpostprocess.cpp`). The renamed grfinal, grblur, gblight, gbxog,
Downsample, csmshadowbuffer, vertexlitgeneric_dx9_helper and gbprop pass a
syntax-only compile against this header (the last two only stop on an
unrelated missing `SetHWMorphVertexShaderState` define); the client patch
isn't compile-tested.

Audit (session 7, coordinator note: the script keys on receiver names, and
bms-ccl-world-b had to rename `c_env_cascade_light.cpp` by hand, a file the
generator never selected). Every `bms-*` branch grepped for the old names
under any receiver (`(\.|->)m_nLight*|m_flLight*|m_vecData2|m_nData1-6|
m_flData2-6|m_bData0|m_nSampleCount|m_bWorldSpace|m_bCascadedShadowMapping`):
in bms-render-gb (9038dd47, patch merged) none are left; in bms-render-r2
(67afbdd9) every hit is in the patch's 12 files under `state`,
`cascadeState` or `lightState`, and the patched files keep none. Other hits
are unrelated structs (Nihilanth `shieldState`, engine/tier0/input code),
the CSM `m_flData0/1` and god-ray `m_flData1` that keep their names, and
older copies of world-b's `newrenderer.cpp`/`newpostprocess.cpp` in branches
that merge world-b. The render-r2 patch was regenerated against 67afbdd9
(same 22 lines, no offsets); the generator now also reports old names under
any receiver.

`GPU_GBCsmData_t`: nothing in our tree reads or writes a member, so nothing
to name it from.

### 69. `LightState_t::m_bStaticLight`

bms-render-gb's `render-note-lightstate-staticlight.md` (blob 8accd719, no
patch). Retail stdshader_dx9's VertexLitGeneric prints the combo text
`lightState.HasDynamicLight() && !lightState.m_bStaticLight`, and CS:GO
(Kisak-Strike 9cec48ae `public/shaderapi/ishaderdynamic.h`) has an
`m_bStaticLight` after `m_bAmbientLight`; Black Mesa keeps its
`m_bStaticLightVertex` / `m_bStaticLightTexel` (also retail combo texts) in
between. Our fifth field was `m_bCascadedShadowMapping`. Rename only (layout
and code unchanged; the stringified combo now equals retail's `.rodata`
text). Users get it from `gbstate_rename.pl`, which leaves
`CMatRenderContext`'s own `m_bCascadedShadowMapping` bitfield alone:
`headers-gbstate-names-render-gb.patch` (gbprop, gbprop_debug),
`headers-gbstate-names-render-r2.patch` (vertexlitgeneric_dx9_helper),
`headers-lightstate-staticlight-tier.patch` (bms-tier-r3 `shaderapiempty.cpp`
`GetDX9LightState`).

Other notes checked in this intake, nothing new for this lane:
`ccl-hud-viewrender-crowbar-virtuals.md` (its `IVRenderView` part is (60)),
`ccl-hud-note-client-characterfile.md` / `ui-characterfile-gameui.md`
(`public/CharacterFile.cpp` is bms-cb-world-r2's Crowbar file). bms-ui-r2's
two patches are (58) and (66). No new patch blob touches `public/` or
`common/` (`intake.sh`); `intake_notes.sh` lists request notes that mention
this lane and aren't named here yet.

### 70. Networked `bool` set to true: no header change

Coordinator note (bms-cb-weapons3 56bbc3fe). bms-cb-weapons3 8e1ad79b's
`npc_nihi_animbeam.cpp` compiled here (checkout
`/Volumes/Expansion/mac-ports/blackmesa-work/headers-r2/w`, removed after)
against the current `networkvar.h`: `CNihiAnimeBeam::Spawn`'s
`m_pLight->m_bHasShadow` set is `cmpb $0x0, 0x404(%edi); je <cold>` at
+0x6a1 with the cold block at +0xd80, exactly retail's hot path (server_srv
0x77b891, same offsets), and the cold block stores `movb $0x1` after the change call, as
retail does. The difference is only that retail calls the out-of-line
`CServerNetworkProperty::NetworkStateChanged( unsigned short )` (0x29f590,
332 B, the SDK `edict.h` `StateChanged` inlined into it, same text as ours)
from the cold block, where ours inlines it. That's an inline decision in
the caller's TU (still 3 of 22 functions short), not the compare: CS:GO's
`Set()` is ours apart from `NetworkParanoidUnequal`, which is plain `!=`
for non-float types. Nothing to change in `networkvar.h`.

### 71. `SetClearColorToFogColor`: client-side fix, no header change

bms-client-r2 2cb3a477: after the IVRenderView render-context merge
(ffb64786), viewrender.o calls `CMatRenderContextPtr( IMaterialSystem * )`
out of line in `SetClearColorToFogColor` (ours 327 B, retail 0x6ff170 356 B,
inlined). Tree `c` detached to bms-client-r2 0036ef1e, viewrender.cpp with
r12's compile line (i386 image): `-fdump-ipa-inline-details` rejects that
edge (badness -8016) with "inline-unit-growth limit reached", so the unit's
budget is spent before it.

Header forms don't fit retail. `CMatRenderContextPtr` and `CRefPtr` are
CS:GO's text already (Kisak-Strike 9cec48a `imaterialsystem.h` identical).
Per function, retail inlines the constructor in 16 viewrender functions and
calls it out of line (0x2b20b0) in 13 others (`DrawClippedDepthBox`,
`DrawOpaqueRenderable`, `PerformScreenOverlay` x3, `DrawViewModels`,
`DrawOneMonitor`, ...), several of which are exact in ours. `FORCEINLINE`
would inline all of them, so it can't reproduce retail
(`headers/ctorsites.py` lists both sides).

The budget goes to constructions retail doesn't have: retail's
`CRendering3dView::DrawWorld` (0x704650) passes its incoming stack argument
straight to `DrawWorldLists( pRenderContext, ... )`, and
`DrawTranslucentWorldInLeaves` / `DrawTranslucentWorldAndDetailPropsInLeaves`
construct no context either. That's CS:GO's
`DrawWorld( IMatRenderContext *pRenderContext, float )` and the two
`...InLeaves( IMatRenderContext *pRenderContext, ... )`, with CS:GO's
function-scope context in `DrawTranslucentRenderables` (retail: three
constructor calls there, ours two). `requests/headers-viewrender-context-params-client.patch`
(bms-client-r2; viewrender.h/.cpp only, no other TU calls them; checked
against 5dbaf649):

| viewrender.o (bms-client-r2 0036ef1e) | exact / named | found |
|---|---|---|
| as is | 211 / 277 | 211 / 363 |
| with the patch, map names updated to the new signatures | 214 / 277 | 214 / 362 |

Gains `SetClearColorToFogColor`, `CViewRender::SetupVis`,
`DrawTranslucentWorldInLeaves`; no losses;
`DrawTranslucentWorldAndDetailPropsInLeaves` becomes a near miss. The client
name map carries the three old mangled names (`...DrawWorldEf` etc.), which
are our own; the symbols rerun should take the `IMatRenderContext` forms.

### 72. `CParticleAttributeAddressTable` (CS:GO struct form)

bms-tier-r3 `tier-particles-attribute-table-struct.patch` (blob e06463ef,
REQUESTS.md part 8, 9121cf1b), landed early at the coordinator's request.
Retail server_srv has `CParticleAttributeAddressTable::CopyParticleAttributes
( int, int ) const` (0xbf2260, called by `MoveParticle` on the three
tables), so (55)'s six flat arrays become CS:GO's struct with its
`FORCEINLINE` accessors; the collection accessors take CS:GO's text, plus
`GetAttributeMemory` / `GetPrevAttributeMemory` and the
`CopyParticleAttributesToPreviousAttributes` declaration. Same layout (each
struct is the old pointer and stride arrays in order). Applied as is apart
from one trailing space.

Only `particles/` uses these members or accessors (no game code on
bms-client-r2, bms-server-r2 or the ccl branches), so it must merge with
bms-tier-r3 1d6ca55b's `particles.cpp`; this branch's old `particles.cpp`
no longer compiles against it. Requester's numbers: server_srv particles.o
240 / 243 named exact, client.so particle TUs 1077 / 1082 high-confidence
names (client particle library unmatched bytes 87 KB -> 3.7 KB).

### 73. `SAVEGAME_VERSION` 0x766

bms-gameui-basemod `gbm-savegame-version.patch` (blob aacb2396). Retail
compares or stores 0x766 at every use: GameUI.so's two
`SaveReadNameAndComment` readers (0x1f1940, 0x207c78), and engine.so
`CSaveRestore::SaveGameSlot` (0x40c77e, the tag write),
`CSaveRestore::SaveReadHeader` (0x40ebbd compare, 0x40ebce the warning's
"expecting %i" argument) and a third reader at 0x311660. engine_srv has no
save code and no 0x766. Engine host_saverestore.o (tree `m`, engine-r3
0f008080): 165 / 177 named exact either way (`SaveReadHeader` 997 -> 1005 B,
retail 1104, and `SaveGameSlot` still differ elsewhere); the immediates now
match retail. No game code includes `savegame_version.h` (bms-server-r2,
bms-cb-world-r2); server_srv's two `$0x766` are a string plus 1894 passed as
assert line numbers (0x287663, 0x424662), not the save version.

### 74. ToGL `D3DFORMAT`: CS:GO's appended formats plus one at 0x27

bms-render-r2 `render-d3dformat-enum.md` (f0cc580e, blob 6636b0e5). Retail
libtogl's `{ value, name }` decode table (starting just before 0xc903c)
read here: the original ordinals 0..0x1d are unchanged (`D3DFMT_INDEX32`
0x1d), then `G16R16F` 0x21, `A2B10G10R10` 0x24, `A2R10G10B10` 0x25,
`R16F` 0x26, `D32` 0x28; the FOURCC values are unchanged and `UNKNOWN`
follows `ATI_1N` (0x31495442). That's CS:GO's "new d3d format enums" block
(Kisak-Strike 9cec48a `public/bitmap/imageformat_declarations.h`,
`D3DFMT_D24FS8` 0x1e .. `D3DFMT_R16F` 0x26) with one more entry before
`D3DFMT_D32`; it's named `D3DFMT_UNNAMED_27` until a retail string turns up.

No existing enumerator changes value and no Linux code uses the new names
yet (shaderapidx9's `D3DFMT_D24FS8` uses are `_X360`-only), so nothing
recompiles differently; bms-render-r2 measures libtogl `CreateTexture`
(retail 0x2c430, 815 vs 927 B) when it writes the depth/stencil format lists.

### 75. `common/studiobyteswap.cpp` against datacache_srv: no source change

Coordinator task (bms-tier-r3 ranks datacache's unmatched bytes at 46 KB,
mostly this file). Compiled from this branch (pristine leak file plus the
`Vertex_t` datadesc of (39)) with the datacache_srv compile line, i386 image
(variant `sbI`; the amd64 image gives the same functions):
studiobyteswap.o 170 / 174 named exact, 32,801 / 71,546 retail bytes. The
emitted function set is retail's exactly; the four misses hold 38.7 KB:

| function | retail B | ours B | cause |
|---|---|---|---|
| `ByteswapMDLFile` | 31,055 | 31,055 | one forward `jmp` (+0x1c2a, target 0x21 ahead) is 2 bytes in ours and 5 in retail; the next block's alignment padding absorbs it (`nop` vs a 4-byte nop). Same in both scout images: assembler, not source (bms-render-r2 saw the same in `CommitUserClipPlanes`) |
| `ProcessMDLFields` | 3,913 | 3,821 | same call structure; retail calls one more `SrcNative<int>` out of line in the anim-desc block and one fewer in each late flex/IK loop (per-site inline choice) |
| `ByteswapIKRules` | 2,398 | 2,478 | one `SrcNative<int>` inlined in ours, called in retail |
| `ByteswapVVD` | 1,336 | 1,391 | the tangent block's second `SET_INDEX_POINTERS` `SrcNative` inlined in ours (two sites hit the limit, retail three) |

The last three are the unit inline budget: ours starts at 11,647 size units
(cap about 15,141; ends at 14,965) and `-fdump-ipa-inline-details` rejects
the `SrcNative` edges with "inline-unit-growth limit reached". With
`--param inline-unit-growth=29` `ByteswapVVD` and `ByteswapIKRules` become
exact with no losses (172 / 174, 36,535 B); at 28 `ByteswapANIFile` and
`ByteswapAnimData` are lost. So retail's starting unit is about 1 % (some
90 units) smaller. Not found yet: the emitted set matches, the file is the
leak's, and the extra size must be in functions that disappear after
inlining. GCC 4.8 keeps vtables of header classes with inline virtuals in
the unit until after inlining (IPhysics* destructors from
`vphysics_interface.h`, `CValidatableThread`, `CDefaultUniformRandomStream`,
`IBaseInterface`), so their bodies count; removing
`CDefaultUniformRandomStream` entirely (or the `bytematch` form without
`VSTDLIB_CLASS`) changes nothing, and retail vphysics_srv has the same
inline IPhysics* destructors (D0/D1 for all nine interfaces). tier0's
`CValidatableThread` is ruled out too (bms-tier-r3 f36a55fa,
`requests/tier-note-cvalidatablethread.md`): unreferenced, so it never enters
the call graph, and retail tier0 has no trace of it. The missing ~1 % has to
be in code the file references. `ByteswapMDLFile`'s jump is not a source
difference: see (78).
`headers/fnalign.py` is the aligned instruction diff used here.

### 76. `vgui::ListViewPanel` single-selection mode, `CCvarSlider::SetupSlider` without the ConVar clamp

bms-ui-r2 db809a81: `ui-listviewpanel-bms` (blob fdf6a8dd) adds Crowbar's
`SetSingleSelectionMode( bool )` / `IsSingleSelectionMode()` right after
`SetSingleSelectedItem` (retail GameUI slots 234/235), an `ApplySettings`
override and `bool m_bSingleSelectionMode` (0x1d8, retail size 0x1dc); the
bodies are in bms-ui-r2's `ListViewPanel.cpp`, so the two land together.
`ui-cvarslider-bms` (blob eeb287c4): retail `CCvarSlider::SetupSlider`
(GameUI 0x1add90, 295 B) has no `ConVarRef` min/max clamp. Measured in tree
`u` (detached bms-ui-r2 db809a81, its `GameUI_linux32.mak`) against GameUI.so
with the r3 map: `cvarslider.o` 36 -> 40 / 42 exact, +4 -0 (`SetupSlider`,
`ApplySettings`, both constructors); `ListViewPanel.o` with the header
67 / 73 named exact (only the "after" side compiles with bms-ui-r2's
sources). The rebased `ui-matsys-controls-bms` (blob 37af2522) is already in
from (66).

### 77. Particles: bare asserts in `GetM128AttributePtrForWrite`, `IsUsingInterpolatedRendering`

bms-tier-r3: `tier-particles-m128-write-no-hushasserts` (c8d0fe38, blob
cbc14243) drops the leak/TF2 `if ( !HushAsserts() )` guard around the
accessor's asserts (CS:GO text, Kisak-Strike 9cec48ae). `HushAsserts` is a
real tier0 call in release, so 30 inlined sites called it; retail has 2, both
written in `builtin_particle_render_ops.cpp`. Requester's client build of the
10 particles TUs against client.so (r3 map): 1661 -> 1686 / 1691 named exact,
+25 -0. `tier-particles-interpolated-rendering` (60d01ea5, blob e4a5cf2b) adds
CS:GO's `FORCEINLINE IsUsingInterpolatedRendering()` without the `m_bFrozen`
test (retail `CGeneralSpin::Operate` computes it); codegen-neutral until
tier-r3 commits its operator half. Only `particles/` uses either accessor.

### 78. Forward jumps encoded rel32 where rel8 reaches: a gas relaxation bug, not source

Coordinator cross-lane question (studiobyteswap, gonarch, grunt melee
`ChargeDamage`, osprey `GetAngleLimits`, barnacle `Event_Killed`, shaderapidx9
`ResetRenderState` / `CommitUserClipPlanes`). Tools: gas 2.22 rebuilt from the
GNU tarball with `gas-2.22-relax-trace.patch` (a native macOS build reproduces
the scout amd64 image's `.text` byte for byte on every file tried),
`jumprelax.py`, `brsize.py`, `tu_asm.sh` (other lanes' TUs to `.s` from a
read-only mount).

Mechanism (`write.c` `relax_frag`, identical in 2.22, 2.24, 2.26 and 2.30):
when relaxing a forward branch whose target lies past an alignment frag (a
different "region"), gas uses the target's address from the previous pass
without adding this pass's growth (`stretch`) of the earlier code; it only
corrects when the stale target falls before the start of the branch's frag.
If it falls inside the frag's fixed part before the branch, the branch looks
backward, and below -128 it's promoted to rel32 for good (branches never
shrink). So with `d` the final distance and `F` the branch's offset in its
frag (bytes since the previous relaxable branch, alignment or obstack chunk
break), the branch goes long iff some pass has earlier-code growth in
`( d + 128, d + F ]`. `stretch` sums the growth of everything earlier in the
same section, i.e. all earlier functions of the TU's `.text` (each COMDAT
function has its own section). Retail's assembler had the same behaviour; our
builds reproduce it, just with other earlier code.

| case | branch | F | d | our worst aim (pass) | ours / retail | reading |
|---|---|---:|---:|---|---|---|
| studiobyteswap `ByteswapMDLFile` +0x27af | `jmp .L1962` | 239 | 33 | -145 (2) | rel32 / rel32 | promoted by the bug in both |
| studiobyteswap `ByteswapMDLFile` +0x1c2a | `jmp .L1916` | 387 | 31 | -124 (2) | rel8 / rel32 | 5 bytes short of promotion; retail's earlier `ProcessMDLFields`, `ByteswapVVD`, `ByteswapIKRules` differ in size and retail emits `ByteswapVVD` first (moving it alone doesn't flip it) |
| gonarch `CanMoveToPoint` (weapons2 d29b7103) | `jne .L2413` | 345 | 70 | -83 (3) | rel8 / rel32 | 46 bytes short |
| gonarch `EnemyIsRightInFrontOfMe` | `ja .L2191` | 238 | 13 | -68 (3) | rel8 / rel32 | 61 bytes short |
| grunt melee `ChargeDamage` (npc1-r2 405aa83f) | `je .L1605` | 313 | 62 | +1 (1) | rel8 / rel32 | pass-1 growth 388 is just above the window (189, 374]: exactly "was exact until earlier functions were written" |
| osprey `GetAngleLimits` (npc2-r2 c1991e53) | `.L1703` | 314 | | -104 | rel8 / rel8 | now exact; 25-byte margin |
| barnacle `Event_Killed` (npc1-r2) | `je` at +127, backward `jmp` between it and its target | 6 | | | rel8 pair / rel32 pair | a coupled pair: each one long makes the other long; both-short and both-long are stable and the pass history picks one |
| shaderapidx9 `CommitUserClipPlanes` (render-r2 0ff68f37) | `jmp .L4223` | 240 | 12 | -179 (3) | amd64 `as` rel32 = retail, i386 `as` rel8 | host-dependent, see below |

Host dependence: on render-r2's 0ff68f37 `shaderapidx8.cpp` the two scout
images' `as` (same binutils 2.22-6ubuntu1.4+srt1, 64-bit vs 32-bit host)
produce different `.text` from one `.s`; the native 64-bit trace build matches
the amd64 image. gas keeps frag headers and code bytes in one obstack and
starts a new frag when a chunk fills, and `struct frag`'s size depends on the
host's pointer width, so the hosts break frags at different code offsets,
which changes `F`. On the current render-r2 file, studiobyteswap and gonarch
both images agree.

No source or flag change in the function fixes these: the encoding is decided
by the growth history of the code before it. `-Wa,-a...` listings make a frag
per line and remove the effect entirely (a quick diagnostic, not a fix).
What works: finish and match the earlier functions of the same file, in
retail's order; the jump follows (render-r2's `ResetRenderState` fixed itself
that way). Lanes can check whether a one-jump miss is this with
`jumprelax.py --func <sym> file.s` (exposed branches and their margin) and
`brsize.py retail.so file.o <sym>`.

### 79. `RENDER_GROUP_DEFERRED_LIGHTS`

bms-client-r2 424ad91d (`bms-client-rendergroup-deferred-lights`, blob
7d10bef6): retail `RENDER_GROUP_COUNT` is 15; Crowbar's deferred-lights group
follows `RENDER_GROUP_OTHER`. Only client code uses the count
(`CClientRenderablesList`'s arrays in `clientleafsystem.h`, the
`viewrender.cpp` loop). Requester's overlay measurement: viewrender.o +1,
clientleafsystem.o +1, no losses; its `DrawDeferredLights` needs it.

### 80. `GPU_GBCsmData_t` constructor

bms-render-r2 933bd9c2 (`render-gpucsmdata-ctor`, blob 5ca06de0): the
`CShaderAPIDx8` constructor (retail 0x47260, 3452 B; requester's 3406 without
it) constructs its CSM GPU data member: two bools, four floats, an identity
matrix, then eight floats. Elsewhere in our tree the struct only appears
behind pointers (`SetGpuCsmData`, `GetGpuCsmData`), so no other code changes.

### 81. bms-engine-r3 25c4283e: `AdjustSurfPointData`, level flags, changes-often priority

- `engine-builddisp-adjustsurfpointdata`: CS:GO's `CCoreDispSurface::AdjustSurfPointData`
  (Kisak-Strike 9cec48ae `public/builddisp.cpp`) also rotates the multiblend, alpha-blend and
  blend-colour arrays. Retail engine_srv 0x40fc0 is 1,118 B (ours 488). Measured here (single TU,
  engine-r3's `engine_linux32_srv.mak`): `builddisp.o` 82 / 82 exact, 46,577 / 46,577 B against
  engine_srv (requester's baseline 81 / 82); both scout images' `as` give the same object. Only the
  engine (engine.so, engine_srv) builds this file among the shipped Linux modules.
- `engine-bspfile-lvlflags`: level flags 0x4 / 0x8 / 0x10 (CS:GO names) and Black Mesa's 0x20 /
  0x40 / 0x1000 / 0x2000 (names from retail's globals), tested by retail `Map_CheckFeatureFlags`.
- `engine-dt-send-changes-often-priority`: `SENDPROP_CHANGES_OFTEN_PRIORITY` 64 (CS:GO
  `dt_send.h`), compared by retail `SendTable_SortByPriority`.

The two defines change no code by themselves; engine-r3 defines them under `#ifndef` until this
lands and can drop those fallbacks after merging.

### 82. `GPU_NIHI_SHIELD_DATA_t::m_vecParams` split, `IBaseClientDLL::MarkEntitiesAsTouching`

- bms-tier-r3 63e1d548 (`tier-nihi-shield-params-vector`, blob 5c236ed6): +0x24 of
  `GPU_NIHI_SHIELD_DATA_t` is a `Vector` plus a `float` (retail `GetNihiShieldState` copies three
  dwords and one `movss` there). Requester: `shaderapiempty.o` 740 -> 741 / 741. No code in any lane
  tree reads the member by name; the struct is only passed whole.
- bms-engine-r3 331f4c9c (`engine-cdll-markentitiesastouching`, blob a9cbabd9), header hunk only:
  `VClient018` slot 79 is CS:GO's `MarkEntitiesAsTouching( IClientEntity *, IClientEntity * )`
  (retail engine.so `CL_TriggerMoved` calls `g_ClientDLL` +0x13c with the touched and trigger
  entities). Lands together with engine-r3's `engine/world.cpp` hunk (same patch) and bms-client-r2's
  `engine-client-markentitiesastouching.patch` (`CHLClient` body, 197 B like retail's); until both
  owners merge, their trees keep compiling against the old `Unknown079` name.

### 83. `FlashlightState_t::operator=` as `memcpy`

bms-render-r2 a908e9a6 (`render-flashlightstate-memcpy-assign`, blob 4e77e77f): retail assigns
`FlashlightState_t` as one block (`rep movsd` into a stack local in stdshader's
`Draw_Eyes_Refract_Internal`; GCC's unknown-alignment memcpy expansion into `m_FlashlightState` in
`CShaderAPIDx8::SetFlashlightStateEx`). Ours copied member by member because `Vector`'s user-declared
`operator=` makes the implicit assignment non-trivial; a user-defined `operator=` calling `memcpy`
gives both of retail's forms. The copy constructor stays implicit.

Measured on the owners' trees with the header mounted over them (`hostas.sh` `OVERLAY`, i386 `as`):

| TU | before | after |
|---|---|---|
| engine.so `shadowmgr.o` (engine-r3 25c4283e) | 150 / 161 | 149 / 161: `UpdateFlashlightState` 395 -> 154 B = retail and `SetNumWorldMaterialBuckets` exact; lost the `CShadowMgr` constructor (C1/C2 aliases: one 8-byte loop pad) and `CUtlLinkedList<FlashlightInfo_t>::RemoveAll` (now calls a helper instead of inlining it) |
| client `clientshadowmgr.o`, `flashlighteffect.o`, `entity_client_tools.o` (client-r2) | 303 / 333, 99 / 130, 177 / 188 | unchanged |

Requester: shaderapidx9 1761 -> 1762 named exact from the header alone, stdshader
`eye_refract_helper.o` 5 / 5. The two shadowmgr losses are knock-on effects of a 241-byte smaller
function on the TU's layout and inline budget (shadowmgr still has 11 unmatched functions); retail's
154-byte `UpdateFlashlightState` shows the original file had the `memcpy` assignment.
`c_env_projectedtexture.cpp` doesn't compile in client-r2's current tree, so it isn't measured.

### 84. bms-engine-r3: displacement lightmap 253 / 256, `ERenderDepthMode` 4-6, budget panel height

- `engine-bspfile-disp-lightmap-dim` (blob b6c81221): `MAX_DISP_LIGHTMAP_DIM_WITHOUT_BORDER` 253,
  `_INCLUDING_BORDER` 256 (and so `MAX_LIGHTMAP_DIM_*`). Retail `CCoreDispSurface::CalcLuxelCoords`
  clamps against 253.0f; engine.so `R_AddDynamicLights` steps `blocklights` bump planes by
  256 x 256 x 16 bytes. Requester: engine_srv +1, engine.so +2, no losses in builddisp, modelloader,
  disp, gl_lightmap. Other users are the map tools only (vbsp, vrad, hammer).
- `engine-ivrenderview-depthmodes` (blob d57af2e1): `DEPTH_MODE_GBUFFER` 4, `DEPTH_MODE_GBUFFER_FAST`
  5, `DEPTH_MODE_GBUFFER_FAST2` 6 (names ours), from retail `Shader_SetChainTextureState` /
  `Shader_DrawDynamicChain`. Nothing uses `DEPTH_MODE_MAX`; engine-r3 commits its
  `depthmode-overlay.patch` once this lands, and client-r2's `viewrender.cpp` can drop its
  `(ERenderDepthMode)4` cast.
- `engine-budgetpanel-height` (blob 959734cd): `budget_panel_height` default "768" (retail ConVar dump
  and initializer literal). Requester: engine.so +1 (`_GLOBAL__sub_I_vgui_budgetpanelshared.cpp`).

### 85. Assembler host per module: i386 everywhere (follow-up to 78)

Same `.s` (compiled once in the amd64 image from the owners' trees) assembled with both images'
`as` (`hostas.sh`), then classified per function against retail (`hostcmp.py`). Sample: 7.6 MB of
code (server_srv 85 TUs, engine.so 38, engine_srv 56, client 29, shaderapidx9 19, libtogl 11). In
every clean case (all earlier functions of the section match retail, or for stripped modules the same
offset from the TU's first function) only the i386 `as` reproduces retail: 8 to 0 (server
`collisionutils` x2 and `CBaseCombatCharacter::IsAbleToSee`; engine.so and client `collisionutils`;
client `CMapOverview::DrawIcon`). The amd64-only matches (CHANGES 78's `CommitUserClipPlanes`,
engine-r3's `cmodel` `CM_BoxTrace`, server `CAI_BaseNPC`/`CAI_Navigator`) all follow earlier code that
differs from retail. On engine `shadowmgr` the constructor's matching image flips from i386 to amd64
when only `UpdateFlashlightState` (earlier in `.text`) changes size (83). Compiler host doesn't
matter (identical code from both images' `cc1plus`), and static libgcc/crt code is identical in both
images. Per-module table and evidence: lane-headers-r2.md session 9.

### 86. `VGUI_LOCALIZE_INTERFACE_VERSION` "Localize_001"

bms-ui-r2 23728ea9 (`ui-ilocalize-version`): Black Mesa uses CS:GO's single localize interface.
All 43 retail Linux modules carry `"Localize_001"` and none carries `"VGUI_Localize005"`.
`public/interfaces/interfaces.h` already defines `LOCALIZE_INTERFACE_VERSION` with that string, so
vgui2's expose and vgui_controls' lookup now name the same interface (one merged literal).

### 87. Inline parameters: no tree-wide setting (partial; measurement only, no change)

Frozen snapshots of the owners' trees, owner's compile line plus one `--param`, i386 `as`
(`inlvar.sh`, `inlcmp.py`). 15 complete server_srv / datacache TUs, 5,353 functions exact at the
defaults: `inline-unit-growth` 25 / 40 / 200 net -74 / -39 / -122, `max-inline-insns-auto=60` -173,
`large-unit-insns=20000` -52, `large-function-growth=200` no change. Gains only in the TUs lanes
flagged (cb-world `newlights`/`newxog`), losses in every complete Valve TU. engine_srv, client and
engine.so are still to be measured, and the CHANGES 83 shadowmgr numbers are to be rechecked from a
snapshot (engine-r3 changed `gl_matsysiface.h` between those two compiles). Details:
lane-headers-r2.md session 10.

### 88. collisionutils `LineCircleIntersection` / `IntersectRayWithAACylinder`, dt_send `SendProxy_SendNonLocalDataTable` (int4 link blockers)

Retail server_srv has both collision functions at the end of collisionutils.o (0x402ae0, 294 B;
0x402c10, 1069 B) and the proxy right after `SendProxy_SendLocalDataTable` in dt_send.o (0x403220,
95 B, registered: `__proxy_SendProxy_SendNonLocalDataTable` sits in dt_send's .bss). engine.so and
client.so carry the same collision pair. Text: CS:GO's (Kisak-Strike 9cec48ae
`public/collisionutils.cpp`; its tangent case and `-1e-6` bound are in retail, the SDK 2013
hl2_player.cpp copy isn't) and SDK 2013's cs_player.cpp body for the proxy. bms_player.cpp's `extern`
declaration still matches; cs/dod_player.cpp's copies aren't built for BMS.
Measured (`ovmeasure.sh`, owners' trees, i386 `as`): server dt_send.o 47 -> 49 / 50; both new
collision functions byte-identical to server_srv's; client collisionutils.o 48 -> 49 / 53 by name
(the client map doesn't name the cylinder function). `FloatMakePositive` (bms-server-r2 note) is
already `fabsf` in tier0/basetypes.h; nothing to add.

### 89. bms-engine-r3 94f1e3bb: `DRAWWORLDLISTS_*` flags read from retail client.so

`engine-ivrenderview-depthmodes.patch`, flags hunk (the `ERenderDepthMode` 4-6 hunk landed in 84):
`DRAWWORLDLISTS_DRAW_SSAO` 0x800 -> 0x200, plus `GBUFFER_FAST` 0x400, `GBUFFER_FAST2` 0x800,
`SKIP_DISPLACEMENTS` 0x1000, `GBUFFER_FAST3` 0x2000, `GBUFFER` 0x4000 (names provisional, engine-r3's).
engine-r3's committed gl_rsurf.cpp needs the names; its local copy of the header is byte-identical to
this one, so engine objects are what engine-r3 already builds. Client (client-r2's tree): viewrender.o's
two `0x807` immediates become retail's `0x207`; 304 / 383 exact before and after (those functions
differ elsewhere). Other users: engine disp_interface.cpp (same header as engine-r3's).

### 90. `IVRenderView::BuildWorldLists` takes an int depth mode (bms-client-r2 03ce3244)

Retail client `CDepthViewNew::Draw` passes 2 through `BuildWorldRenderLists` as a dword; retail engine
`R_BuildWorldLists` tests the argument against 1 and 2 and `CRender`/`CVRenderView::BuildWorldLists`
forward it whole. Header: `int nDepthMode = 0` for `bool bShadowDepth = false`. Engine half (type only,
`IRender`, `CRender`, `CVRenderView`, `R_BuildWorldLists`): `requests/headers-buildworldlists-int-engine.patch`.
Measured on engine-r3's tree with the patch: `CVRenderView::BuildWorldLists` byte-identical to retail
(82 B; was 83 with `movzbl`), view.o otherwise unchanged, `R_BuildWorldLists` still differs (mode-2 logic
not written); engine-r3's working copy of gl_rmain.cpp doesn't compile at the moment (theirs, unrelated).
Client viewrender.o 304 / 383 unchanged until client-r2 makes `BuildWorldRenderLists` take the int.
Symbols: the engine r3b map names the three engine functions with the bool mangling (`...tbPf`).

### 91. `VCLIENT_PREDICTION_INTERFACE_VERSION` "VClientPrediction002"

bms-ccl-world-a-r2 65e7a35f and bms-engine-r3 fb0fc062 filed the same one-line patch. Retail engine.so and
client.so carry only `VClientPrediction002` (engine_srv none). Users: engine cdll_engine_int.cpp (lookup)
and client `init_0203_VClientPrediction002.cpp` (expose). Literal only: cdll_engine_int.o 186 / 195 and
init_0203 100 / 113 before and after, `.rodata` now "002" in both.

### 92. CSM shader mode 4 and `TEXTURE_CREATE_SHAREABLE` 0x8000 (bms-render-r2 e36a5b25, 38b7d98f)

`CSMSHADERMODE_VERY_HIGH = 4` (name provisional): Crowbar's fifth quality level maps to shader mode 4 in
retail `CHardwareConfig::GetCSMShaderMode`, which render-r2 writes with a cast today.
`CSMSHADERMODE_TOTAL_MODES` becomes 5; nothing in any lane uses it. `TEXTURE_CREATE_SHAREABLE = 0x8000` joins
`CreateTextureFlags_t` in `shaderapi/ishaderapi.h`; render-r2's local `#define` in texturedx8.h comes after its
`ishaderapi.h` include, so both compile until it's dropped. render-r2's tree (live, c2a244ec+): shaderapidx8.o,
hardwareconfig.o and texturedx8.o code identical (870 / 888, 123 / 124, 34 / 35).

### 93. bone_setup: CS:GO `InitPose`, `AccumulatePose`'s non-finite cycle guard (server bone_setup.o whole-TU exact)

bms-server-r2's stub list named `IBoneSetup::InitPose` (it existed, but with the SDK body). Retail inlines
CS:GO's `InitPose` (Kisak-Strike 9cec48ae `bonesetup/bone_setup.cpp`): with linear bones it `memcpy`s all
quaternions, then all positions, without the bone-mask test; otherwise the mask loop. The server
string-constant diff over `public/` and `common/` TUs (bms-server-r2's `strdiff_srv.py` with the TU filter
widened, below) found one more: retail `CBoneSetup::AccumulatePose` (server_srv 0x3f8080) starts with
`if ( !IsFinite( cycle ) ) { DevWarning( 2, "%s: Non-finite cycle detected in pose: %f!\n", __FUNCTION__, cycle ); cycle = 0.0f; }`
(not in the CS:GO leak; `__FUNCTION__` is "AccumulatePose"). Measured: server bone_setup.o 150 -> 160 / 160
(whole TU); client bone_setup.o 149 -> 154 / 160 by raw names, +7 -0 after clone numbering (both
`InitPose`s, `AccumulatePose`, `DoAimAtBone`, `Studio_SeqMovement`, `CalcAnimation`, `CBoneSetupMemoryPool::Alloc`;
the two "losses" are `.isra.25/.26` renumbered to `.26/.27`).

String diff, server, `public/` + `common/` TUs (objects: server-r2 obj_s19b1, then obj_sr2-p2): two retail-only
strings. The other, `language.o`, is from an object older than CHANGES 50 (those two functions are exact).
Output: `/Volumes/Storage/sco/bms-survey/headers-r2-scratch/strdiff/server_public_common.txt`.

Also measured for 88 after the CS:GO text: server collisionutils.o 51 -> 53 / 53 (whole TU) and engine
collisionutils.o 49 -> 51 / 53, both new functions exact in each.

### 94. `public/vgui_controls/QueuePanel.h`, `StaticImage.h` (Crowbar classes, from bms-ui-r2's declarations)

bms-ui-r2 92413bd6 / de352f5b wrote `vgui::QueuePanel` (0x18c bytes; fade delay / fade time / shift time
floats at 0x164 / 0x168 / 0x16c) and the global-namespace `StaticImage : CRefCounted<>, vgui::IImage`
(0x30 bytes) with the class declarations inside their new `.cpp` files. The declarations move verbatim into
the two headers, and this branch carries copies of ui-r2's `vgui2/vgui_controls/QueuePanel.cpp` and
`StaticImage.cpp` that include them instead (coordinator exception: ui-r2 is paused; the `.vpc` lines stay
ui-r2's). Integration: the two `.cpp` files are add/add against bms-ui-r2; take this branch's. Measured in
ui-r2's tree (its makefile predates the files, so with rules added to a copy): both objects identical in
code, relocations and every non-debug section. bms-ccl-hud can include them in place of its shims
(`vgui_queuepanel.h`, `hud_staticimage.h`).

### 95. imageutils `ReadPNGData` bounds against `Size()` (bms-client-r2 76a2f307) + strict numbers for 88-94

`bms-client-imageutils-readpngdata-size.patch`: retail GameUI `ReadPNGData` (0x1b3c80) compares against
`[eax+4]` (`CUtlBuffer::Size()`), ours `[eax+0x10]` (`TellPut()`). engine.so doesn't link imageutils (no
`ImgUtl_*` in its map or makefile). Strict matcher (bms-symbols-r3 4e62acf6 `fnmatch_named.py`, targets and
literals checked): GameUI imageutils.o 33 -> 34 / 35 named (bms-ui-r2's tree); the client map names none of
the 36 (client-r2 measured 36 / 36 by address).

The counts in 88-94 came from `tuclean.py`, whose comparison masks every immediate and displacement. The
strict matcher on the same objects (`headers-r2-scratch/strict/run.sh`): server dt_send.o 47 / 49 -> 49 / 50,
collisionutils.o server 51 -> 53 / 53, engine 49 -> 51 / 51 named, client 48 -> 49 / 49 named;
bone_setup.o server 150 / 157 -> 160 / 160, client 149 / 155 -> 154 / 154 named (every named function exact);
engine view.o 62 / 63 -> 62 / 62 named (the int `CVRenderView::BuildWorldLists` is unnamed in the map);
client viewrender.o 300 / 352 either way; client init_0203 99 -> 100 / 109 (the literal); engine
cdll_engine_int.o 185 / 194 either way.

### 96. `inline-min-speedup`: retail used the default 10 (measurement only, no change)

bms-render-r2 7422091b found `Handle_DCL` exact with `--param inline-min-speedup=13`. Both scout images
ship retail's gcc-4.8 build and honour the parameter; `=10` gives the same code as no flag (40 TUs).
Frozen snapshots, `inlvar.sh` / `inlcmp.py`, 141 TUs: libtogl 592 -> 588 / 586 / 582 at 11 / 13 / 15,
shaderapidx9 1,819 -> 1,809 / 1,781 / 1,779, studiorender_srv 943 -> 940 / 937 / 936, cb-world-r2's 78 server
TUs 8,480 -> 8,476 / 8,468 / 8,464, 23 client TUs 6,118 -> 6,092 / 6,053 / 6,016; total 17,952 -> 17,905
(+9 -56) / 17,825 (+18 -145) / 17,777 (+20 -195). Whole-TU-exact files lose from 11 or 12 up (server
bms_game_instance_data, misc_dead_hev; studiorender r_studiodecal). No global or per-file flag.
Verdict: `/Volumes/Storage/sco/bms-survey/requests/headers-inline-min-speedup.md`.

### 97. `GPU_GodRayState_t` / `GPU_XogState_t` member types from retail's copy code (bms-render-r2 22f32207)

`render-xog-godray-copy-types.patch`: `GPU_GodRayState_t::m_nData0[6]` becomes two `Vector`s (retail's
`operator=` copies them with `movss`, the copy constructor with integer moves: trivial copy ctor plus
user-provided `operator=`), and `GPU_XogState_t`'s four-float groups become `GPU_XogVector4_t` (`Vector` +
`float`, with `operator const float *` so gbxog.cpp compiles unchanged), the sky colour `Vector` + `int`
(`SetXogState` copies offset 0x15c as an integer; `GetXogState` is `rep movsd`). Layout and size unchanged.
Measured on an int-4 snapshot (9ebdc881) with the strict matcher: shaderapidx8.o 860 -> 862 / 883
(`SetXogState`, `SetGodRayState`; no losses); unchanged: materialsystem_srv `cmatqueuedrendercontext` 898 / 903,
`cmatrendercontext` 369 / 379, `cmatnullrendercontext` 240 / 240, `mat_stub` 959 / 959; shaderapiempty_srv
741 / 741; stdshader_dx9 gbxog, fpsindicator, grblur, grdisk, grfinal, grmask all whole-TU exact before and
after; client newpostprocess.o 129 / 140. render-r2 can drop its overlay.

### 98. `CPixelWriter::SetPixelMemory`: G16R16F sets only `PIXELWRITER_USING_FLOAT_FORMAT` (bms-render-r2 22f32207)

`render-pixelwriter-g16r16f-flags.patch`: retail shaderapidx9 `LockTexture` (inlined `SetPixelMemory`) stores
flags 1 in the `IMAGE_FORMAT_G16R16F` case; ours stored 3 (`| PIXELWRITER_USING_16BIT_FLOAT_FORMAT`). Measured on
the int-4 snapshot, strict: the constant goes 3 -> 1 in texturedx8.o, materialsystem_srv morph.o and
texturemanager.o and studiorender_srv r_studioflex.o; no function changes status anywhere (texturedx8 34 / 35,
morph 114 / 115, texturemanager 239 / 244, r_studioflex 20 / 21; those functions still miss elsewhere, e.g.
`LockTexture`'s case order). shaderapidx8, ctexture, cmaterialsystem, cmatlightmaps and vguimatsurface's
TextureDictionary / FontTextureCache compile to identical code.

### 99. Brush lightmaps 64 texels with border (bms-engine-r3 cd4cbeae / 6dd2e625)

`engine-bspfile-brush-lightmap-dim.patch`: `MAX_BRUSH_LIGHTMAP_DIM_INCLUDING_BORDER` 35 -> 64,
`_WITHOUT_BORDER` 32 -> 61. Retail checks for 64: engine-r3's inlined `ComputeLightmapSize` cap (0x1000 =
64 x 64) and `Mod_LoadFaces`; also retail Windows `vrad_dll.dll` `BuildFacesamples` (0x10047520, after the
two `sqrtss` for `worldAreaPerLuxel`) calls `sampleData.SetCount( 0x2000 )` = `SINGLE_BRUSH_MAP * 2` with 64
(35 would be 0x992, absent from vrad). 61 can't be checked in any shipped binary: retail `vbsp.exe` still cuts
faces at `g_maxLightmapDimension` = 32.0f (0x529508), and hammer's `CMapFace::MaxLightmapSize`, the only
user, isn't linked into `hammer_dll.dll`; 61 keeps the 3-texel border used for 32/35 and 253/256. Strict,
engine-r3 d8a6b175 export with its overlay: engine_srv modelloader.o 190 -> 191 / 208 (`Mod_LoadFaces`),
engine.so gl_lightmap.o 58 -> 59 / 60 (`R_BuildLightMapGuts`), engine.so modelloader.o 188 / 206 unchanged.
engine-r3 can drop the patch from overlay.sh.

### 100. imageutils: GameUI's `ImgUtl_ConvertToVTFAndDumpVMT` doesn't prefix the game directory

Retail GameUI's copy (0x1b7190, 1,792 B; ours 1,848) appends the `materials` subdirectory straight to the empty
`finalPath`; client.so's copy (0x23da60) and replay's (1,840 B, `g_pEngine->GetGameDir()`) still copy the game
directory first (client: `engine` vtable +0x90). The `#else` branch becomes `#elif !defined( GAMEUI_EXPORTS )`
(same line count). Strict, int-4 snapshot 9ebdc881: GameUI imageutils.o 34 -> 35 / 35 (whole TU); client
imageutils.o `.text` byte-identical.

### 101. `QueuePanel`'s three timing floats protected (bms-ccl-hud `ccl-hud-headers-queuepanel-protected-timing.patch`)

`m_flFadeDelay`, `m_flFadeTime`, `m_flShiftTime` get `protected:` so ccl-hud's and world-a's subclasses
(TUs 251/295) can drop the `vgui_queuepanel.h` shim (`ccl-hud-world-a-queuepanel-header.patch`, optional,
byte-neutral per ccl-hud). Layout-neutral: GCC keeps declaration order across access specifiers, and the class
is already non-POD. Measured on an export of this branch at ca213bbc^ (int-4 vgui_controls makefile):
bms-ui-r2's QueuePanel.o is identical with and without it (`.text`, `.rodata`, `.data.rel.ro`, `.eh_frame`,
disassembly and relocations). world-a's exact TU 251 (`CHudIntroCredits`) writes these fields from its subclass.
Also marks `engine-iprediction-version.patch` (91) and `engine-ivrenderview-buildworldlists-mode.patch` (90)
blobs as seen.

### 102. CS:GO multiblend surface props in `CDispCollTree::AABBTree_CopyDispData` (string-diff follow-up)

Retail engine_srv 0x54eb0 (2,025 B; ours 1,841) tests `pDisp->GetFlags() & DISP_INFO_FLAG_HAS_MULTIBLEND`
(`test byte [pDisp+0x303], 0x40`) and then sums the multiblend y/z/w weights of the three vertices (vertex +0x94,
+0x98, +0x9c at stride 0xe0) against 2.0f, as CS:GO does (Kisak-Strike 9cec48ae `public/dispcoll_common.cpp`).
`SURFPROP3`/`SURFPROP4` don't fit the 5-bit `CDispCollTri::m_uiFlags`, so those ORs fold away and retail jumps
straight to the `SURFACE` OR on those paths, as ours now does. Adds CS:GO's `CCoreDispInfo::GetFlags() const`
and `GetMultiBlend( int, Vector4D & ) const` (builddisp.h), `DISPSURF_FLAG_SURFPROP3/4` and their `trace_t`
tests (trace.h), and `DISP_MULTIBLEND_PROP_THRESHOLD` 2.0f (bspfile.h, on a blank line; the tree keeps the leak's
`DISPTRI_TAG_REMOVE` at bit 5 where CS:GO has `DISPTRI_FLAG_SURFPROP3`). Strict, engine-r3 d8a6b175 export:
engine_srv dispcoll_common.o 63 -> 64 / 64 (whole TU), builddisp.o 82 / 82 unchanged; engine.so dispcoll_common.o 63 -> 64 / 64 (whole TU), builddisp.o 82 / 82
unchanged.

### 103. `SVC_VoiceInit` is the classic codec-pointer + quality message (string diff)

Retail (engine_srv, engine.so, replay) has the pre-2017 class: `const char *m_szVoiceCodec` (+0x10),
`int m_nQuality` (+0x14), `char m_szVoiceCodecBuffer[MAX_OSPATH]` (+0x18); `WriteToBuffer` writes
`m_szVoiceCodec ? m_szVoiceCodec : "svc_voiceinit NULL"` and the quality byte, `ReadFromBuffer` points the codec
at the buffer, `ToString` prints `"%s: codec \"%s\", qualitty %i"`. Ours was the 2018 leak's sample-rate rewrite.
The rewrite's `sv_use_steam_voice` placeholder goes too: retail defines that ConVar in `host_cmd.cpp` (default
"1", replicated; engine-r3 has it), so the netmessages copy was a duplicate global. Engine half
`requests/headers-voiceinit-engine.patch` (bms-engine-r3): retail `SV_WriteVoiceCodec` builds
`SVC_VoiceInit( IsMultiplayer() ? "vaudio_speex" : "", 5 )` and retail has no `sv_voicecodec` ConVar;
`ProcessVoiceInit` gets a compiling placeholder, `Voice_Init( codec, 0 )` (0 = automatic rate; retail engine.so's
`Voice_Init` takes only the codec, which is engine-r3's to settle). Strict,
engine-r3 d8a6b175 export with the engine patch: engine_srv netmessages.o 468 -> 472 / 472 (whole TU: the three
voice functions and the static initializer), sv_main.o 150 -> 153 / 156 (`SV_WriteVoiceCodec`,
`SV_CreateBaseline`, static initializer), baseclientstate.o 117 -> 118 / 120 (`ConnectionStart`), cl_null and
hltvclientstate unchanged. engine.so: netmessages.o 468 -> 472 / 472 (whole TU), sv_main.o 152 -> 156 / 161
(the same three plus `CGameServer::SpawnServer`), baseclientstate.o 113 -> 114 / 121 (`ConnectionStart`),
servermsghandler.o 46 / 53 and hltvclientstate.o 91 / 93 unchanged (with the first placeholder,
`Voice_GetDefaultSampleRate( codec )`, `ProcessVoiceInit` grew to 144 B and its thunk's `jmp` went long: -1).
replay_srv and replay.so (int-4 snapshot): netmessages.o 468 -> 472 / 472 each (whole TU). +16 netmessages
functions over the four modules.

### 104. `IInputSystem` slot 39 is a Crowbar Steam Input check, slot 40 `IsSteamControllerActive` (coordinator, bms-server-r2)

Retail client calls `IsSteamControllerActive` through +0xa0 (slot 40) where Valve-derived text names it:
`CInput::IsSteamControllerActive` (client 0x661440, the leak's `m_bSteamControllerGameActionsInitialized &&
g_pInputSystem->IsSteamControllerActive()`) and GameStats' `"SteamControllerActive"` key in
`CBaseGameStats_Driver::AddBaseDataForSend` (0x2fbcc0). Ours had it at slot 39 (+0x9c). Retail `CInputSystem`'s
vtable has the same 65 entries as ours (no slot is missing), so slot 39 is a different function. Its callers are all
Crowbar code: `bms_ui_controllerinfo` prints it as `"steam input active: %d\n"` (0x3ff458),
`ProxyUIEngineClient::GetControllerType` (0x3ff061) and `ProxyUI_UpdateControllerBindings` (0x402c7d) test it,
and inputsystem's `steam_input_show_bindings` (0x9775) and 0x74d7 call it. Slot 39 becomes `IsSteamInputActive()`
(name from that message; retail body `m_bSteamInputInitialized && m_bControllersConnected`), slot 40
`IsSteamControllerActive()` (retail body: in-class `return m_bControllersConnected;`), and the
`IsSteamControllerConnected` name goes. Owners' halves rename only (`requests/headers-inputsystem-steaminputactive-
{ui,ccl-hud,ccl-world-b}.patch`): ui-r2's two implementations and three internal callers swap names; ccl-hud's three
init_0275 sites and ccl-world-b's `SteamControllerMove` test in init_0533 call `IsSteamInputActive()` where
retail uses slot 39, and init_0533's `CInput::IsSteamControllerActive` calls slot 40 by its new name (the draft
patch missed that line; it wouldn't have compiled).

Measured on the int-4 snapshot (9ebdc881), FASTAS objects: byte-neutral everywhere. inputsystem.o, steamcontroller.o
and key_translation.o disassemble identically with the renamed methods mapped back to the old names; only the
symbol/section name tables differ. The r3c strict counts move by label only (inputsystem 83 -> 82, steamcontroller
31 -> 30: r3c names the retail functions by the old names). Client GameStats.o, init_0275 and init_0533 are
identical with and without (strict 171 / 182, 244 / 266, 106 / 116), because Black Mesa's code already called the
right slots under the old names (`CInput::IsSteamControllerActive`, exact, reached slot 40 through
`IsSteamControllerConnected`). The value is the names: Valve-derived code that says `IsSteamControllerActive` now
reaches retail's slot. Lead for the GameStats.cpp owner: retail `AddBaseDataForSend` (0x2fbcc0, ours
`sizediff_near`) calls slot 40 for `"SteamControllerActive"`; ours has no such call.

Landed under the coordinator's paused-owner exception: ui-r2's half on `bms-ui-r2` and ccl-world-b's on
`bms-ccl-world-b`. ccl-hud was resumed for sweeps at 18:36 (its sweep was editing init_0275 in place), so its half
stays a request; without it, its three init_0275 calls silently move to slot 40 (see int4-deps.md).

### 105. `DEFAULT_TICK_INTERVAL` is `1/64` s (bms-engine-r3 `engine-const-tick-interval.patch`)

`public/const.h`: `DEFAULT_TICK_INTERVAL` `(0.015)` -> `(0.015625)` (1/64 s). Retail `engine_srv` `Host_Init`
stores `0x3c800000` into `host_state.interval_per_tick`, and retail `server_srv` `CServerGameDLL::GetTickInterval`
returns `0.015625f`. Strict (FASTAS, i386 `as`, r3c maps; engine-r3 10435075 export `e3snap` for engines, int-4
9ebdc881 snapshot for game):
- `engine_srv` `host.o`: 81 -> 82 / 82 (whole TU; `Host_Init` exact).
- `engine.so` `host.o`: 138 -> 139 / 148 (`Host_Init` exact).
- `server_srv` `physics.o`: 240 -> 241 / 249 (`physics_budget` exact); `gameinterface.o`: 274 / 281 unchanged
  (`CServerGameDLL::GetTickInterval` float literal moves `0x3c75c28f` -> `0x3c800000`).
- `client.so` `physics.o`: 182 / 213 unchanged (`PhysicsLevelInit` timestep moves `0x3c75c28f` -> `0x3c800000`).

### 106. `MAX_MAP_DISPINFO` is 4096 (bms-engine-r3 `engine-bspfile-max-dispinfo.patch`)

`public/bspfile.h`: `MAX_MAP_DISPINFO` 2048 -> 4096 (retail `DispInfo_LoadDisplacements` frame is `0x58000`
bytes larger = 2048 more `ddispinfo_t` entries). Strict (FASTAS, i386 `as`, r3c maps; engine-r3 10435075
export `e3snap` for engines, int-4 9ebdc881 snapshot for game):
- `engine_srv` `disp_interface.o`: 55 -> 56 / 56 (whole TU; `DispInfo_BuildPrimLists` exact);
  `disp_mapload.o`: 58 / 59 unchanged (`DispInfo_LoadDisplacements` frame 391,852 -> 752,300 = +`0x58000`);
  `cmodel_disp.o`: 30 / 31 unchanged.
- `engine.so` `disp_interface.o`: 54 -> 55 / 59 (`DispInfo_BuildPrimLists` exact); `disp_mapload.o`: 60 / 62,
  `cmodel_disp.o`: 30 / 31, `shadowmgr.o`: 156 / 161 unchanged.
- `server_srv` `physics_shared.o`: 36 -> 37 / 39 (`PhysCreateVirtualTerrain` exact).
- `client.so` `physics_shared.o`: 131 -> 132 / 143 (`PhysCreateVirtualTerrain` exact).

### 107. `public/tier0/memoverride.cpp`: SDK 2013 MP Windows-only helpers (bms-win-r1 lead, coordinator)

Retail Windows `vstdlib.dll` and `shaderapidx9.dll` `memoverride.obj` missed only three functions on
`bms-win-r1` (`bd3ee2c93`): `MakeModuleFileName`, `_calloc_base`, and `_recalloc_base`. Disassembly of retail
Windows `vstdlib.dll` (`0x1000aa30`-`0x1000ad48`) confirms all match SDK 2013 MP `0d8dceea`:
- `MakeModuleFileName` (`0x1000aa30`, 132 B): `if ( g_pMemAlloc->IsDebugHeap() )` without the `g_pMemAlloc &&`
  null check.
- `AllocUnattributed` / `ReallocUnattributed`: each keeps its own `static const char *pszOwner = MakeModuleFileName();`
  (retail `0x10097e00`/`0x10097e04` and `0x10097e08`/`0x10097e0c`) without `CStaticConstructionCheck` or
  `GetModuleFileName()`.
- `_calloc_base( size_t nSize )` (`0x1000ab40`) takes one size argument and `_calloc_crt` (`0x1000abb0`) multiplies
  `count * size`.
- `_recalloc_base` (`0x1000acb0`), `_recalloc`, and `_aligned_offset_recalloc_dbg` unconditionally `memset`
  without `if ( !pMem )`.
All changes are inside `#if defined( _WIN32 )` blocks; Linux/POSIX code (including `operator delete(void*, size_t)`
`_ZdlPvj`, present in retail Linux) is untouched. Measured on Linux (`int-4` 9ebdc881 snapshot, FASTAS, i386 `as`,
strict): `libvstdlib_srv` 15/15, `engine_srv` 15/15, `dedicated_srv` 15/15, `GameUI` 14/14 named (15 funcs);
disassembly, relocations, and `.text`/`.rodata`/`.data`/`.eh_frame` are byte-identical in all four modules.
Provenance: `/Volumes/Storage/sco/source-sdk-2013` `0d8dceea:mp/src/public/tier0/memoverride.cpp`.

### 108. `CBaseBudgetPanel::PerformLayout`: loop-local `int x` and `float y`

Retail `engine.so` `0x2007b0` (1,517 B) keeps the time-label loop's `x` (`int x = ...`) and FPS-label loop's
`y` (`float y = ...`) as loop-local variables rather than writing back to the outer address-taken `int x, y`
from `GetPos( x, y )`. Keeping `y` a `float` also preserves float subtraction in
`( int )( budgetHistoryHeight - y - 1 - labelHeight * 0.5f )` as in retail (`subss` instead of `cvttss2si` +
integer `sub` + `cvtsi2ss`). Strict (`int-4` 9ebdc881 snapshot, FASTAS, i386 `as`, r3c): `engine.so`
`vgui_basebudgetpanel.o` 39 -> 40 / 40 named (10,467 -> 11,984 / 11,984 B, 100.0% whole TU;
`CBaseBudgetPanel::PerformLayout` exact).

### 109. `CNetworkVarBase` value constructor (intake `cb-weapons3-headers-networkvar-value-ctor.patch`)

`explicit FORCEINLINE CNetworkVarBase( const Type &val ) : m_Value( val ) { NetworkStateChanged(); }` in
`public/networkvar.h`. Retail's `CNPC_XortEB` and `CNPC_Xort` constructors initialise `m_nXortState` in the
member-initializer list: a store plus `NetworkStateChanged()` with no compare against the old value, before the
later members are constructed. `explicit` keeps `?:` with `operator const Type&()` unambiguous (e.g.
`CountdownTimer::GetCountdownDuration`). The constructor is only reached by a `m_x( val )` initializer, which
didn't compile before, so existing code is unchanged. Measured with FASTAS + i386 `as` and the strict matcher
(symbols-r3 `c99eb1367`, `.r3d` client map):
- `bms-cb-weapons3` 02a81f126 `npc_xortEB.o` with `CNPC_XortEB::CNPC_XortEB() : m_nXortState( XORT_STATE_EVIL )`
  (cb-weapons3 lands that line): 520 -> **522 / 547** (C1/C2 constructors exact, exact bytes 57,516 -> 61,040,
  +3,524 B), no other status change.
- Header alone, `int-4` 9ebdc881: server_srv `bms_player`, `baseentity`, `player`, `baseanimating`,
  `basecombatweapon_shared`, `team`, `baseplayer_shared`, `npc_xortEB` (2,857 exact) and client.so
  `c_baseentity`, `c_baseplayer`, `c_baseanimating`, `c_bms_player`, `c_basecombatweapon`,
  `basecombatweapon_shared`, `c_team` (2,554 exact) unchanged; disassembly, relocations, symbol tables
  and every non-debug section byte-identical (only DWARF offsets and local label numbers move).

### 110. `ABSOLUTE_MINIMUM_DXLEVEL` 90 on every platform (intake `win-r1-imaterialsystem-min-dxlevel-90.patch`)

`public/materialsystem/imaterialsystem.h` defines `ABSOLUTE_MINIMUM_DXLEVEL 90` unconditionally (the 2018 leak
had 80 off POSIX), with `#line 80` keeping the following line numbers. bms-win-r1 (229959a3a): retail Windows
`shaderapidx9.dll` clamps to 90 in `SetMode`, `OnAdapterSet` and `GetClosestActualDXLevel`. Linux already had 90,
so Linux objects can't change; measured anyway (FASTAS + i386 `as`, bms-render-r2 d8123adcf export):
`shaderapidx9` `shaderapidx8`, `shaderdevicebase`, `shaderdevicedx8`, `hardwareconfig` and `materialsystem_srv`
`cmaterialsystem` (every `ABSOLUTE_MINIMUM_DXLEVEL` user) have identical disassembly, relocations, symbol tables
and non-debug sections.

### 111. `CPixelWriter::SetPixelMemory` case order (intake `win-r1-pixelwriter-r16f-order.patch`)

`IMAGE_FORMAT_R16F` moves right after `R32F` and `RGBA32323232F` after `G16R16F` (bms-win-r1 229959a3a: retail
Windows `LockTexture` is exact with it). The case order sets GCC's jump-table block layout in every inlined
`SetPixelMemory`. Strict (FASTAS + i386 `as`, symbols-r3 `c99eb1367` `.r3d` maps; shaderapidx9 and
materialsystem from a bms-render-r2 d8123adcf export, the rest from the int-4 9ebdc881 snapshot):
- `shaderapidx9` `texturedx8.o` 34 -> **35 / 35** (`LockTexture`; whole TU).
- `materialsystem_srv` `ctexture.o` 240 -> **241 / 246** (`CTexture::SaveToFile`), `morph.o` 114 -> **115 / 115**
  (`CMorph::RegenerateTextureBits`; whole TU), `texturemanager.o` 239 -> **242 / 244** (`RegenerateTextureBits`
  of `CSolidTexture`, `CCheckerboardTexture`, `CSignedNormalizationCubemap`).
- `studiorender_srv` `r_studioflex.o` 20 -> **21 / 21** (`CGlintTextureRegenerator::RegenerateTextureBits`; whole TU).
- `GameUI` `colorpickerpanel.o` 110 -> **112 / 112** (`CColorZPreview`/`CColorXYPreview::RegenerateTextureBits`).
- Unchanged: `engine.so` `colorcorrectionpanel.o` 472 / 473, `vguimatsurface` `TextureDictionary.o` 49 / 52,
  `GameUI` `proceduraltexturepanel.o` 33 / 33; byte-identical: `shaderapidx8`, `cmaterialsystem`,
  `cmatlightmaps`, `shaderapiempty_srv`, `FontTextureCache`, `bitmap`.

Total +9 strict exact, 0 losses.

### 112. CS:GO index constructor arguments in `DECLARE_*_SHADER` (intake `win-r1-stdshaders-index-ctor-args.md`)

`public/shaderlib/cshader.h`: `DECLARE_STATIC_{PIXEL,VERTEX}_SHADER` construct `shader ## _Static_Index` with
`( pShaderShadow, params )` and `DECLARE_DYNAMIC_{PIXEL,VERTEX}_SHADER` construct `shader ## _Dynamic_Index` with
`( pShaderAPI )`, as CS:GO's `cshader.h` and `fxc_prep.pl` do (Kisak-Strike 9cec48ae). bms-win-r1 (229959a3a): in
retail Windows `stdshader_dx9.dll` every out-of-line `*_Static_Index` constructor ends in `ret 8` and every
`*_Dynamic_Index` one takes one argument; with argument-less constructors 41 of 58 static and 9 of 14 dynamic
constructors miss, and every `Draw*` caller misses by the pushes (about 150-200 KB). bms-render-r2 owns the
generated headers: `requests/headers-render-stdshaders-index-ctor-args.patch` (all 515 `fxctmp9` constructors,
`gen_inc.py`, `incorder.py`, two direct index objects in `eyes_dx8_dx9_helper.cpp`, CS:GO's
`SetSpriteCommonShadowState( unsigned int, IMaterialVar **params )` in `sprite_dx9.cpp`). **Both halves must land
in the same merge.** Linux, every stdshader_dx9 (138) and stdshader_dbg (7) TU on a bms-render-r2 d8123adcf
export with the patch (FASTAS + i386 `as`, strict, `.r3d`): 143 objects have identical disassembly, relocations,
symbols and non-debug sections; `sprite_dx9.o` 33/34 -> 33/33 named with `OnDrawElements` exact (8,309 B) and
35/35 functions found in retail (the 821 B `SetSpriteCommonDynamicState` is now out of line as retail's at
0xefa60); `spritecard.o` 20/21 unchanged (two stack slots swap in its non-exact function). Symbols: stdshader_dx9
0xef6b0 is `Sprite_DX9::CShader::SetSpriteCommonShadowState(unsigned int, IMaterialVar**)`, 0xefa60 (821 B)
`SetSpriteCommonDynamicState(unsigned int)`. `headers/incctor.py` rewrites a directory of headers.

### 113. `PARTITION_ENGINE_PUSHABLE` (intake `server-r2-ispatialpartition-pushable.patch`)

CS:GO's `PARTITION_ENGINE_PUSHABLE = (1 << 10)` in `public/ispatialpartition.h`. bms-server-r2 (38e625101): retail
`CPhysicsPushedEntities::GenerateBlockingEntityList` / `GenerateBlockingEntityListAddBox` pass 0x400; its
`physics_main.cpp` passes `(1 << 10)` until it can use the name. An enum addition, so no code changes: engine_srv
`spatialpartition.o` (er3 0e6e729a0 export) and server_srv `physics_main.o` (int-4 9ebdc881) have identical
disassembly, relocations, symbols and non-debug sections (FASTAS + i386 `as`).

### 114. `StaticPropLumpV10_t` (intake `engine-gamebspfile-staticprop-v10.patch`)

`public/gamebspfile.h`: the 72-byte `StaticPropLumpV10_t` (V6 plus `m_Flags` and the lightmap resolution, before
`m_DiffuseModulation`/`m_FlagsEx`), `StaticPropLump_t::operator=( V10 )` chained through V6, and
`operator=( V4 )` defaulting `m_DiffuseModulation` to 255 before `STATIC_PROP_NO_PER_TEXEL_LIGHTING`. bms-engine-r3
(0e6e729a0) reads lump versions 7/10 as V10 and 11 as `StaticPropLump_t` in its `wip-staticpropmgr-v10.patch`.
Strict (FASTAS + i386 `as`, er3 0e6e729a0 export, `.r3d`): with the engine change `staticpropmgr.o` 250 -> **251 / 255**
in engine_srv and 250 -> **251 / 256** in engine.so (`CStaticPropMgr::UnserializeModels`, 3,220 B); header alone
250 / 255 and 250 / 256 (no loss); client.so `detailobjectsystem.o` (int-4 9ebdc881) byte-identical.

### 115. `ISurface::CompareExchangeTextureShareableLock` returns `uint32` (intake `ui-isurface-compareexchange-uint32.patch`)

bms-ui-r2 (ec69b516c): retail `CTextureDictionary::CompareExchangeShareableTextureLock` (vguimatsurface.so 0x740a0)
returns `ITexture`'s `%eax` without `setne`, `BlackMesaUIRenderer::render` (BlackMesaUI.so 0x120e6) tests
`testl %eax, %eax`, and client.so's forwarders (0x3ff370, 0x415b70) pass the value through, matching `ITexture` /
`IShaderAPI`'s `uint32`. **Lands together with** `requests/headers-isurface-uint32-ui.patch` (bms-ui-r2:
`CMatSystemSurface`, `CTextureDictionary`), `requests/headers-isurface-uint32-client.patch` (bms-ccl-hud:
`ProxyUIRootPanel`, `ProxyUIEngineClient`), and integration dropping int-4 `5880c29e` (`IProxyUIEngineClient`
back to `unsigned int`, as on bms-ui-r2). Measured with all of it (int-4 9ebdc881, FASTAS + i386 `as`, `.r3d`):
vguimatsurface `MatSystemSurface.o` byte-identical, `TextureDictionary.o` 49 / 52 unchanged (the `setne` goes;
the function now differs from retail only in where its 0 result is set); BlackMesaUI `BlackMesaUIRenderer.o`
(bms-ui-r2's `bmui_build.sh`) 12 / 14 unchanged, its only change is retail's `testl %eax, %eax`; client
`init_0275_bms_ui_controllerinfo.o`, `init_0280_ui_menu_blur.o` byte-identical.

### 116. Extended sound channels (intake `engine-soundinfo-ext-channel.patch`)

`public/soundflags.h`: `SND_EXTENDED_CHANNEL = (1<<11)`, `SND_FLAG_BITS_ENCODE` 11 -> 12. `public/soundinfo.h`:
`SoundInfo_t::WriteDelta` sets the flag for channels in `( CHAN_VOICE_BASE, CHAN_USER_BASE ]` and then writes the
channel in 8 bits instead of 3; `ReadDelta` reads 8 or 3 bits on the flag. bms-engine-r3 (0e6e729a0). Strict
(FASTAS + i386 `as`, er3 0e6e729a0 export, `.r3d`): engine_srv `sv_client.o` 129 -> **131 / 131** (whole TU;
`FillSoundsMessage`, `SoundInfo_t::WriteDelta`), `vengineserver_impl.o` 161 -> **162 / 163**; engine.so
`sv_client.o` 129 -> **131 / 131**, `vengineserver_impl.o` 161 -> **162 / 163**, `servermsghandler.o` 47 -> **48 / 53**
(`ProcessSoundsWithProtoVersion`). Byte-identical: `sv_main`, `EngineSoundServer` (both engines),
engine_srv `servermsghandler`, engine.so `cl_main`, `snd_dma`; client.so (int-4 9ebdc881) `c_baseanimating`,
`c_baseentity`, `c_baseflex`, `c_func_tracktrain`. +7, 0 losses.

### 117. `MATERIAL_VERTEX_FORMAT_MODEL` includes `VERTEX_FORMAT_PAD_POS_NORM` (intake `small-istudiorender-pad-pos-norm.patch`)

`public/istudiorender.h`: bms-small-r2 (5519e61fb) found retail `CStudioRenderContext::CalculateVertexFormat`'s DX8
non-skinned return 0xa0807 and DX9 loop constant 0xa0803 (ours 0xa0007 / 0xa0003); the skinned format keeps no
0x800. `studiorendercontext.cpp` is the only user; materialsystem never includes the header. Strict (FASTAS + i386
`as`, `.r3d`): studiorender_srv `studiorendercontext.o` 157 -> **158 / 161** (`CalculateVertexFormat`, 562 B);
byte-identical: studiorender_srv `studiorender`, `r_studiodraw`, engine.so `l_studio`, `modelloader` (er3
0e6e729a0), client.so `c_baseanimating`, `view` (int-4 9ebdc881).

### 118. Empty `CNetworkString` constructor (intake `server-r2-networkstring-no-zero.patch`)

`public/networkvar.h`: the `CNetworkString` member class's constructor no longer stores `'\0'` into the buffer
(bms-server-r2 a2fc060db; retail's owning constructors don't). Server-only: no client TU declares a
`CNetworkString`. Strict (int-4 9ebdc881 snapshot, base = this branch's previous `networkvar.h`, FASTAS + i386 `as`):
server_srv `team.o` 136 -> **139 / 142** (`CTeam` C1/C2, factory `Create`), `colorcorrectionvolume.o` 124 -> **127 / 131**,
`func_smokevolume.o` 111 -> **114 / 114**, `MaterialModifyControl.o` 122 -> **125 / 125** (constructors and factory
each), `func_movelinear.o` 131 -> **132 / 137**, `slideshow_display.o` 137 -> **138 / 138** (factories); `player.o`
606 / 631, `colorcorrection.o` 123 / 125, `env_projectedtexture.o` 98 / 100 unchanged (code changes in functions
not exact either way); `bms_player.o` byte-identical. +14, 0 losses (bms-server-r2 measured +16 on its newer tree).

### 119. `MINIMUM_TICK_INTERVAL` / `MAXIMUM_TICK_INTERVAL` (intake `engine-const-minmax-tick-interval.patch`)

`public/const.h`: `MINIMUM_TICK_INTERVAL (0.00390625f)` (4/1024 s, `0x3b800000`) and `MAXIMUM_TICK_INTERVAL (0.048828125f)`
(50/1024 s, `0x3d480000`), from bms-engine-r3 `8061bf90d`. Only `engine/baseclientstate.cpp` and `engine/sv_main.cpp`
use these macros across the tree. Strict (FASTAS + i386 `as`, er3 `0e6e729a0` export, `.r3d`):
- `engine_srv.so`: `baseclientstate.o` 118 -> **119 / 120** (`CBaseClientState::ProcessServerInfo`, 1,483 B),
  `sv_main.o` 153 -> **154 / 156** (`SV_InitGameDLL`, 747 B).
- `engine.so`: `sv_main.o` 156 -> **157 / 161** (`SV_InitGameDLL`, 1,067 B); `baseclientstate.o` 114 / 121 unchanged
  (`ProcessServerInfo` has an unrelated client-only size diff on `0e6e729a0`).

Total +3 strict exact (+3,297 B), 0 losses.

### 120. `MAX_MAP_TEXDATA` 2048 -> 4096 (intake `engine-bspfile-max-texdata.patch`)

`public/bspfile.h`: `MAX_MAP_TEXDATA` 2048 -> 4096 (bms-engine-r3 `c54c1c4f2`). Across all rebuilt engine/game modules,
only `engine/cmodel_bsp.cpp` uses `MAX_MAP_TEXDATA` (the other users are offline `utils/vbsp*` tools). Strict (FASTAS +
i386 `as`, er3 `0e6e729a0` export, `.r3d`):
- `engine_srv.so`: `cmodel_bsp.o` 26 -> **27 / 27** named (100% whole TU exact; `CollisionBSPData_LoadTextures`, 909 B).
- `engine.so`: `cmodel_bsp.o` 26 -> **27 / 27** named (100% whole TU exact; `CollisionBSPData_LoadTextures`, 909 B).

Total +2 strict exact (+1,818 B), 0 losses.

### 52 (rechecked, session 16): `ccl-hud-gametrace-tracelistdata-gamedlls.patch` rejected

Rechecked under the strict matcher (FASTAS + i386 `as`, `.r3d`, int-4 `9ebdc881` snapshot):
- `server_srv.so` (16 TUs): **5,867 -> 5,864 (-3 net, +8 -11)** (`ai_basenpc_schedule` 67 -> 65/67, `ai_navigator` 211 ->
  208/213, `baseanimating` 325 -> 323/337, `props` 762 -> 763/780 losing 3 own functions while outlining 3 helpers;
  `bms_player` +2, `triggers` +1). Crucially, adding `CTraceListData` shifts GCC 4.8's clone counters away from retail's
  exact symbols (`.constprop.39` -> `.52` in `ai_basenpc_schedule`, `.part.1` -> `.2`, `.part.61` -> `.63` in
  `ai_navigator`), proving retail `server_srv.so` was compiled without SDK `CTraceListData` in `public/gametrace.h`.
- `client.so` (7 TUs with PCH): net 0 with churn (`bms_proxyuimessage` `ParseValue` regresses `exact -> named_diff`,
  `c_baseplayer` swaps `PlayPlayerJingle`/`Interpolate` for `InFirstPersonView`/`_Interpolate`); and on `bms-ccl-hud`,
  `bms_proxyuimessage.cpp` no longer uses `cbase.h`/PCH, so `gametrace.h` does not reach it.

Decision: **rejected / do not land**. Keep `public/gametrace.h` without SDK `CTraceListData`.

### 121. Windows `filesystem_init.cpp` and `haptic_utils.cpp` fixes (intake `win-r2-headers-win-fixes.patch`)

From `bms-win-r2` (`2830927a1`):
- `public/filesystem_init.cpp`: drop the dead Win32 `_access` / `filesystem_steam.dll` fallback in
  `FileSystem_GetFileSystemDLLName` (`#if 0 // !defined( _X360 ) && !defined( POSIX )`). Retail Windows
  `launcher.dll` (`0x10001900`) returns `FS_OK` immediately after formatting `filesystem_stdio.dll`, matching the
  existing POSIX skip.
- `public/haptics/haptic_utils.cpp`: `ConnectHaptics` disables Falcon DLL loading and instantiates
  `CHapticsStubbed` directly (`pFalconModule = 0; haptics = new CHapticsStubbed;`), matching retail Windows
  `client.dll` (47 B exact). `haptic_utils.cpp` is compiled only under `[$WIN32]`.

Linux verification (FASTAS + i386 `as`, `same.sh`): `filesystem_init.o` in `launcher` (int-4 `9ebdc881`),
`dedicated_srv` (int-4 `9ebdc881`), and `engine_srv` (er3 `0e6e729a0`) is 100% byte-identical (`dis_same sym_same
sec_same`, 51 non-debug sections in all three); `haptic_utils.cpp` is not built on Linux. 0 regressions.

### 122. `RenderTargetSizeMode_t` modes 10-14 and `TEXTUREFLAGS_SHAREABLE` (`bms-render-r2 56baaba8e` note)

- `public/materialsystem/imaterialsystem.h`: adds Crowbar's five fractional framebuffer render-target size modes to
  `enum RenderTargetSizeMode_t` using the exact names already used by `engine/matsys_interface.cpp`:
  `RT_SIZE_HALF_FRAME_BUFFER = 10` (`/2`), `RT_SIZE_EIGHTH_FRAME_BUFFER = 11` (`/8`),
  `RT_SIZE_SIXTEENTH_FRAME_BUFFER = 12` (`/16`), `RT_SIZE_THIRTYSECOND_FRAME_BUFFER = 13` (`/32`),
  `RT_SIZE_QUARTER_FRAME_BUFFER = 14` (`/4`), with `#line 566` keeping downstream `Assert` line numbers intact.
- `public/vtf/vtf.h`: adds `TEXTUREFLAGS_SHAREABLE = 0x10000000` as an alias alongside
  `TEXTUREFLAGS_UNUSED_10000000 = 0x10000000` (with `#line 76`), so existing callers (`materialsystem/ctexture.cpp`,
  `vguimatsurface/TextureDictionary.cpp`) continue to compile without breakage while new callers can use
  `TEXTUREFLAGS_SHAREABLE`.

Linux verification (FASTAS + i386 `as`, `same.sh`): `materialsystem_srv` `cmaterialsystem.o` (790), `ctexture.o`
(overlaid from `bms-render-r2 56baaba8e`, 333), `texturemanager.o` (556), `engine.so` `matsys_interface.o` (87,
compiles cleanly alongside its local `#define RT_SIZE_*`), and `vguimatsurface.so` `TextureDictionary.o` (81) are
all 100% byte-identical (`dis_same sym_same sec_same`). 0 regressions.

### 123. `IMatRenderContext::BindLocalCubemap` default origin (`bms-client-r2` `bms-client-notes.md` note)

`public/materialsystem/imaterialsystem.h`: adds default second parameter `= Vector( -32768.0f, -32768.0f, -32768.0f )`
to `IMatRenderContext::BindLocalCubemap( ITexture *pTexture, const Vector &vecOrigin = Vector( -32768.0f, -32768.0f,
-32768.0f ) ) = 0` (matching retail `basemodelpanel.cpp::Paint`, `modelloader.cpp`, `init_0276`). Non-breaking: all
existing 2-arg callers are unchanged. Linux verification (FASTAS + i386 `as`, `same.sh`): `engine.so` `l_studio.o`
(283) and `modelloader.o` (228), `client.so` `basemodelpanel.o` (497) are all 100% byte-identical (`dis_same sym_same
sec_same`). 0 regressions.

### 124. `GPU_GBufferState_t` embeds named `GPU_GBufferLight_t` substruct (intake `win-r2-gbufferstate-substruct.md`)

`public/materialsystem/imaterialsystem.h`: extracts bytes `+0x80..+0x33f` (`m_vecLightCenter..m_flLightNormalBias`,
`sizeof == 0x2c0`, matching `newLightShaderData_t`) into a named `struct GPU_GBufferLight_t` embedded as
`GPU_GBufferLight_t m_Light;` inside `GPU_GBufferState_t`, with `#line 1256` preserving downstream `Assert` line
numbers. On Windows (`bms-win-r2 2830927a1`), MSVC emits the exact out-of-line 640 B copy constructor at `0x100019e0`
and 229 B `GPU_GBufferState_t` copy constructor at `0x10001c60`, taking `shaderapiempty.dll` from 619/620 to
**621/621 (100.0% B, `102,400 == 102,400 +0 B` whole file)**.

**MUST LAND TOGETHER** with the 3 paired caller patches (only 7 files tree-wide touch `GPU_GBufferState_t`'s light
members):
- `requests/headers-gbufferlight-render-r2.patch` (`bms-render-r2 56baaba8e`: `Downsample.cpp`, `copyshader.cpp`,
  `depthcopy.cpp`, `xbownewscope_gather.cpp`)
- `requests/headers-gbufferlight-render-gb.patch` (`bms-render-gb de31b6d9e`: `gblight.cpp`)
- `requests/headers-gbufferlight-ccl-world-b.patch` (`bms-ccl-world-b d93d48c6f`: `newrenderer.cpp`,
  `newpostprocess.cpp`)

Linux verification (FASTAS + i386 `as`, strict `.r3e`, `same.sh`):
- `shaderapiempty_srv` `shaderapiempty.o` (int-4 `9ebdc881`): **`dis_same sym_same sec_same` (835 non-debug sections)**.
- `shaderapidx9` `shaderapidx8.o` (rr2 `d8123adcf`): **0/1,000 raw machine-code byte diffs**, strict `.r3e`
  `875 / 883` -> `875 / 883` (0 regressions; only `.text` ordering of unrelated selection/stencil functions shifted).
- `materialsystem_srv` (rr2 `d8123adcf`): `cmatnullrendercontext.o` (540, 240/240) and `mat_stub.o` (1,681, 959/959)
  `dis_same sym_same sec_same`; `cmatrendercontext.o` **0/421 raw byte diffs** (369/379 -> 369/379);
  `cmatqueuedrendercontext.o` **898/903 -> 901/903 (+3 net strict exact**: +4 gained `ClearBuffers`, `ClearColor3ub`,
  `SetAmbientLight`, `ClearBuffersObeyStencilEx`, -1 `SetCurrentMaterialInternal`).
- `stdshader_dx9` (rr2 `d8123adcf`, with paired caller edits): `copyshader.o` (90), `depthcopy.o` (86),
  `Downsample.o` (88), `gblight.o` (89), `gbprop.o` (56), `gbskin.o` (56), `xbownewscope_gather.o` (84) — all 7
  **`dis_same sym_same sec_same`**.
- `client` (int-4 `9ebdc881`, with paired caller edits): `newrenderer.o` (353) and `newpostprocess.o` (349) — both
  **`dis_same sym_same sec_same`**.

### 125. `common/language.cpp`: rename static `s_BMSLanguages` -> `EBMS_SupportedLangauges_All` (intake `engine-language-bms-array-name.patch`)

From `bms-engine-r3` (`b08fe9ac6`): retail `engine_srv.so` (`0x2544c0`) and `server_srv.so` (`0xc0b1a0`) name the
file-static language table `_ZL27EBMS_SupportedLangauges_All` (Crowbar's typo spelling). Renaming `s_BMSLanguages` ->
`EBMS_SupportedLangauges_All` is internal-linkage only (non-breaking, line numbers preserved) and clears the last 2
`wrong_target` misses in `engine_srv.so` (and the same 2 in `server_srv.so`).

Linux verification (FASTAS + i386 `as`, strict `.r3e` for stripped modules):
- `engine_srv.so` `language.o` (er3): 7 -> **9 / 9** named exact (**+2**, 100% whole TU:
  `GetBMSLanguageForVGUILocalizationName`, `IsLanguageSupportedBMS`; `engine_srv` `wrong_target` 2 -> 0).
- `server_srv.so` `language.o` (int-4): 7 -> **9 / 9** named exact (**+2**, 100% whole TU:
  `GetBMSLanguageForVGUILocalizationName`, `IsLanguageSupportedBMS`).
- `engine.so` (er3, `.r3e`), `client.so` (int-4, `.r3e`), `GameUI.so` (int-4, `.r3e`) `language.o`: all **9 / 9 ->
  9 / 9** (`dis_same`).

Total **+4 strict exact, 0 regressions**.

### 126. `public/engine/IClientLeafSystem.h`: `DisableShadowDepthRendering` at slot 4 (intake `engine-iclientleafsystem-disable-shadow-depth.patch`)

From `bms-engine-r3` (`b08fe9ac6`): adds `virtual void DisableShadowDepthRendering( ClientRenderHandle_t handle, bool
bDisable ) = 0;` at slot 4 (`+0x10`) of `IClientLeafSystemEngine`. Retail `engine.so`
`CStaticPropMgr::UpdatePropVisibility` (`0x4e4a90`) calls `clientleafsystem` vtable slot 4 with
`(prop.RenderHandle(), (prop.m_FlagsEx & STATIC_PROP_FLAGS_EX_DISABLE_CSM) != 0)`, and `bms-client-r2` already
implements `CClientLeafSystem::DisableShadowDepthRendering( ClientRenderHandle_t, bool )` at slot 4 (`client.so
0x46df20`). Closes the open `IClientLeafSystemEngine` slot-4 item from `Not done` (`layouts/delta.csv:77`
`slots 4->5`).

Non-breaking for client branches: `IClientLeafSystem` inherits `IClientLeafSystemEngine` and already declares the
identical pure-virtual at `game/client/clientleafsystem.h:146`, so the derived declaration cleanly overrides slot 4
with zero vtable or code change in `CClientLeafSystem`. Optional cleanup patch emitted for `bms-client-r2`:
`requests/headers-iclientleafsystem-client.patch` (removes the redundant pure-virtual at line 146).

Linux verification (FASTAS + i386 `as`, strict `.r3e`, `same.sh`):
- `engine.so` header alone (`bms-engine-r3 b08fe9ac6` files on `er3`): `staticpropmgr.o` and `cdll_engine_int.o`
  both `dis_same sym_same`.
- `engine.so` with `bms-engine-r3`'s `wip-staticpropmgr-visibility.patch`: `staticpropmgr.o` **254 -> 256 / 256
  named exact (+2, 100.0% whole TU**: `CStaticPropMgr::LevelInitClient`, `CStaticPropMgr::RestoreStaticProps`).
- `engine_srv.so` with `wip-staticpropmgr-visibility.patch`: `staticpropmgr.o` **255 / 255 -> 255 / 255**
  (`dis_same sym_same sec_same`, 251 non-debug sections).
- `client.so` (int-4 `9ebdc881`):
  - Transitional (duplicate `game/client/clientleafsystem.h` line kept): `clientleafsystem.o` **`dis_same`**
    (`203 / 244` strict `.r3e`, only `_ZTV23IClientLeafSystemEngine` grows `0x18 -> 0x1c` to retail's 5 slots;
    `CClientLeafSystem` vtable & code unchanged); `c_baseentity.o` (661 non-debug sections, `596 / 649`) and
    `cdll_client_int.o` (`259 / 281`) both **`dis_same sym_same sec_same`**.
  - Migrated (with `headers-iclientleafsystem-client.patch` removing the duplicate line): `clientleafsystem.o`
    (**`dis_same sym_same sec_same`** vs transitional, `203 / 244`) and `c_baseentity.o` (**`dis_same sym_same
    sec_same`** vs base).

0 regressions.

### 127. `bms-client-r2 290963b51` non-blocking header constants (`PARTITION_CLIENT_IK_ATTACHMENT`, `EF_NOSHADOWDEPTH`, `STUDIO_GBUFFER{,_FAST}`)

From `bms-client-r2` (`290963b51`, `bms-client-notes.md` session 22):
- `public/ispatialpartition.h`: adds `PARTITION_CLIENT_IK_ATTACHMENT = (1 << 9)` (`0x200`; `PARTITION_ALL_CLIENT_EDICTS`
  unchanged).
- `public/const.h`: adds `EF_NOSHADOWDEPTH = 0x4000` after `EF_MAX_BITS = 10` (`EF_MAX_BITS` remains 10, verified
  against retail `datatables/json/server_srv.json`: `DT_BaseEntity::m_fEffects`, `DT_BaseViewModel::m_fEffects`, and
  `DT_TEPhysicsProp::m_nEffects` all send 10 bits).
- `public/model_types.h`: adds `STUDIO_GBUFFER_FAST 0x02000000` and `STUDIO_GBUFFER 0x04000000` alongside
  `STUDIO_GENERATE_STATS` (`0x01000000`), `STUDIO_SSAODEPTHTEXTURE` (`0x08000000`), and `STUDIO_SHADOWDEPTHTEXTURE`
  (`0x40000000`) (the note mentioned `ivmodelrender.h`, but `STUDIO_*` draw flags live in `public/model_types.h`, which
  `c_baseentity.cpp` and `l_studio.cpp` already include).

Zero macro/enum collisions across all `bms-*` branches; none of the three headers contain `Assert`s. Non-breaking.
Linux verification (FASTAS + i386 `as`, `same.sh`, strict `.r3e`):
- `server_srv.so` (int-4): `baseentity.o` (853 non-debug sections) and `te_physicsprop.o` (50 non-debug sections) both
  **`dis_same sym_same sec_same`**.
- `client.so` (int-4): `c_baseentity.o` (661 non-debug sections, `596 / 649`) and `cdll_client_int.o` (`259 / 281`)
  both **`dis_same sym_same sec_same`**.
- `engine.so` (er3): `l_studio.o` (`147 / 155`) **`dis_same sym_same`**.

0 regressions.

### 128. `public/cdll_int.h`: `Key_LookupBindingList` / `Key_LookupBindingListExact` return `void` (intake `engine-cdll-int-key-lookup-binding-list-void.patch`)

From `bms-engine-r3` (`b08fe9ac6`): changes `IVEngineClient013::Key_LookupBindingList` and
`Key_LookupBindingListExact` return types from `int` to `void`, matching retail `engine.so`
`CEngineClient::Key_LookupBindingList` (`0x2d5e20`, 49 B) and `Key_LookupBindingListExact` (`0x2d5e90`, 49 B),
which are direct void forwarders to `::Key_LookupBindingList` / `::Key_LookupBindingListExact` in `engine/keys.cpp`
(`keys.o` 28/28).

All callers tree-wide audited across all `bms-*` branches:
- Only subclass of `IVEngineClient` / `IVEngineClient013`: `CEngineClient` in `engine/cdll_engine_int.cpp`.
- Only caller outside `engine/`: `game/client/bms/init_0275_bms_ui_controllerinfo.cpp`
  (`ProxyUIEngineClient::KeyLookupBindingList` / `KeyLookupBindingListExact`), which already returns `void` and
  discards the return value. Zero callers use the `int` return value.

**MUST LAND TOGETHER** with `requests/headers-key-lookup-binding-list-engine.patch` (matches `bms-engine-r3
b08fe9ac6`'s `wip-cdll-key-lookup-binding-list.patch`, requires `bms-engine-r3 b08fe9ac6`'s `engine/keys.{h,cpp}`);
without it `CEngineClient` fails to compile with a conflicting return type.

Linux verification (FASTAS + i386 `as`, strict `.r3e`, `same.sh`):
- `engine.so` `cdll_engine_int.o` (`bms-engine-r3 b08fe9ac6` + `wip-cdll-key-lookup-binding-list.patch`): **190 ->
  192 / 194 named exact (+2**: `CEngineClient::Key_LookupBindingList` 49 B, `Key_LookupBindingListExact` 49 B).
- `client.so` (int-4 `9ebdc881`): `init_0275_bms_ui_controllerinfo.o` (356 non-debug sections, `246 / 266`) and
  `cdll_client_int.o` (`259 / 281`) both **`dis_same sym_same sec_same`**.

0 regressions.

Note: `bms-ccl-hud f021d7d99:devtools/bytematch/bms/requests/ccl-hud-common-steamid-retail.patch` (blob
`af5a0c51d884975f1cbd5794f91672fd18c2c6d0`) was re-audited: already landed verbatim in CHANGES 59 (`d41d7ee00`) and
already identical across `bms-headers-r2`, `bms-xengine`, `bms-int-5`, `bms-ccl-hud`, `bms-engine-r3`, and
`bms-client-r2` (`git apply --check -R` exact). Verified on current HEAD: `engine_srv` `steamid.o` **8 / 8** strict
exact, `engine.so` `steamid.o` **8 / 8** strict exact (`.r3e`), `client.so` `init_0002.o` all named `CSteamID`
methods exact (`server_srv` does not compile `common/steamid.cpp`).

### 129. `public/bone_setup.cpp`: `anim_3wayblend` `ConVarRef` outside `CLIENT_DLL`/`GAME_DLL` (intake `win-r2-headers-bone-setup-3wayblend.patch`)

From `bms-win-r2` (`f79ea5856`, blob `654b8591a3e2f945007576b8e503eabbd7bf0d6b`): defines `anim_3wayblend` as
`static ConVar` only when `CLIENT_DLL` or `GAME_DLL` is defined, and as `static ConVarRef` otherwise (with
`#line 1841` preserving downstream line numbers). Refined with `bIgnoreMissing = true` (`static ConVarRef
anim_3wayblend( "anim_3wayblend", true );`), matching BOTH retail Linux `GameUI.so` (`_GLOBAL__sub_I_bone_setup.cpp`
`0x1a65b1`: `movl $0x1, 0x8(%esp)` -> `_ZN9ConVarRefC1EPKcb` `0x2afb40`) and retail Windows `GameUI.dll`
(`0x100444d0`: `push 1; push "anim_3wayblend"; call ConVarRef::ConVarRef(const char*, bool)` `0x100e0630`).

Non-breaking. Linux verification (FASTAS + i386 `as`, `same.sh`, strict `.r3f`, `snap/int4`):
- `GameUI.so` `bone_setup.o`: **150 -> 154 / 154 named exact (+4 strict exact, +7,794 B, 100.0% whole TU)**:
  - `_GLOBAL__sub_I_bone_setup.cpp` (+393 B; without `true`, 385 B vs retail 393 B stayed `named_diff`)
  - `CalcPoseSingle` (+5,085 B)
  - `Studio_IKSequenceError` (+1,918 B)
  - `Studio_FindRandomAttachment` (+398 B)
- `server_srv.so` `bone_setup.o`: **160 / 160 -> 160 / 160** (**`dis_same sym_same sec_same`**, 102 non-debug sections).
- `client.so` `bone_setup.o`: **160 / 160 -> 160 / 160** (**`dis_same sym_same sec_same`**, 102 non-debug sections).

0 regressions.

### 130. `public/materialsystem/materialsystem_config.h`: `SetFlag( MATSYS_VIDCFG_FLAGS_NO_WINDOW_BORDER, false )` (intake `win-r2-headers-matsys-config-noborder.patch`)

From `bms-win-r2` (`f79ea5856`, blob `20c9a1d955f72ca6db8f222e6a095147feeccd88`): initializes
`MATSYS_VIDCFG_FLAGS_NO_WINDOW_BORDER` to `false` in `MaterialSystem_Config_t::MaterialSystem_Config_t()` (right
after `MATSYS_VIDCFG_FLAGS_VR_MODE`). Fixes `MaterialSystem_Config_t::MaterialSystem_Config_t` on Windows
(`replay.dll` 1,502/1,502 = 100.0% B) and ALSO improves Linux `replay.so`!

Non-breaking. Linux verification (FASTAS + i386 `as`, `same.sh`, strict `.r3f`, `snap/int4` & `snap/er3`):
- `replay.so` `cl_replaymoviemanager.o`: **115 -> 117 / 117 named exact (+2 strict exact, +1,904 B, 100.0% whole TU)**:
  - `CReplayMovieManager::CReplayMovieManager()` `C1` (+952 B) & `C2` (+952 B).
- `materialsystem_srv.so`: `cmaterialsystem.o` (790 non-debug sections, `476 / 488`) and `mat_stub.o` (1,681 non-debug
  sections, `959 / 959`) both **`dis_same sym_same sec_same`**.
- `engine.so`: `client.o` (114 non-debug sections, `82 / 87`) and `matsys_interface.o` (87 non-debug sections,
  `63 / 68`) both **`dis_same sym_same sec_same`**.
- `GameUI.so`: `BasePanel.o` (730 non-debug sections, `271 / 271`), `Options.o` (784 non-debug sections, `133 / 144`),
  and `OptionsSubVideo.o` (401 non-debug sections, `78 / 82`) all **`dis_same sym_same sec_same`**.

0 regressions.

### 131. `public/p4lib/ip4.h`: `IP4` vtable `VP4001` slot order (`SetOpenFileChangeList` slot 46, `SetFileType` slot 47; intake `win-r1-headers-ip4-vtable.patch`)

From `bms-win-r1` (`3358730e5`, blob `0ed29e91e46dcde9322288ee694abd1390909f0a`): moves `SetOpenFileChangeList` from
slot 21 (`+0x54`) to slot 46 (`+0xb8`, after `GetLastError` at slot 45 / `+0xb4`) and `SetFileType` from slot 45
(`+0xb4`) to slot 47 (`+0xbc`), matching Black Mesa's `VP4001` interface ABI (Vitaliy's original `VP4001` had
`SetOpenFileChangeList` appended at the end; SDK 2013 MP's `VP4002` moved it to slot 21 and inserted `SetFileType`
before `GetFileListUsingClientSpec`).

Confirmed directly against retail Linux `engine.so` `tier2/p4helpers.o` (`0x61ccb0`-`0x61cf10`):
- `CP4File::Edit()` (`0x61ccb0`, `CP4File` vtable slot 2 at file offset `0xac6770`): calls `IP4` `+0x58` (`OpenFileForEdit`, slot 22; was `+0x5c`).
- `CP4File::Add()` (`0x61cd00`, `CP4File` vtable slot 3 at file offset `0xac6774`): calls `IP4` `+0x54` (`OpenFileForAdd`, slot 21; was `+0x58`).
- `CP4File::Revert()` (`0x61cd50`): calls `IP4` `+0x64` (`RevertFile`, slot 25; was `+0x68`).
- `CP4File::IsFileInPerforce()` (`0x61cda0`): calls `IP4` `+0x7c` (`IsFileInPerforce`, slot 31; was `+0x80`, 75 B -> 72 B).
- `CP4File::SetFileType(const CUtlString&)` (`0x61cdf0`): calls `IP4` `+0xbc` (`SetFileType`, slot 47; was `+0xb4`).
- `CP4Factory::SetOpenFileChangeList(const char*)` (`0x61ced0`): calls `IP4` `+0xb8` (`SetOpenFileChangeList`, slot 46; was `+0x54`, 59 B -> 62 B).

Symbols note (`engine.lnx.retail.map.r3f`): `0x61ccb0` (`_ZN7CP4File4EditEv`) and `0x61cd00` (`_ZN7CP4File3AddEv`) are
swapped in `.r3f` because our old `ip4.h` gave `Add()` `+0x58` (matching retail `Edit()`). Retail's `CP4File` vtable
at `0xac6768` (`D1=0x61cc40`, `D0=0x61cc70`, `Edit=0x61ccb0`, `Add=0x61cd00`, `Revert=0x61cd50`, `IsFileInPerforce=0x61cda0`,
`SetFileType=0x61cdf0`) confirms the swap.

Non-breaking, standalone. Linux verification (FASTAS + i386 `as`, `same.sh`, strict `.r3f`, `snap/int4` & `snap/er3`):
- `tier2/p4helpers.o` vs retail Linux `engine.so`:
  - With `.r3f` `Edit`/`Add` swap corrected: **19 -> 25 / 25 named exact (+6 strict exact, +455 B, 100.0% whole TU)**
    (`CP4File::Edit` 75 B, `CP4File::Add` 75 B, `CP4File::Revert` 75 B, `CP4File::IsFileInPerforce` 72 B,
    `CP4File::SetFileType` 96 B, `CP4Factory::SetOpenFileChangeList` 62 B).
  - Raw unfixed `.r3f` map: **20 -> 23 / 25** (+4 exact, -1 false-positive swapped `Add` at `0x61ccb0`).
  - `tier2_linux32_srv.mak` `p4helpers.o`: identical shift, compiles cleanly.
- `materialsystem`: `ctexture.o` in both `materialsystem_srv` (`240 / 246`, 333 non-debug sections) and
  `materialsystem.so` (333 non-debug sections): **`dis_same sym_same sec_same`**.
- `engine.so`: `cl_texturelistpanel.o` (`173 / 173`, 449 non-debug sections) and `gl_matsysiface.o` (`46 / 48`, 63
  non-debug sections): **`dis_same sym_same sec_same`** (`engine_srv` does not compile either TU).
- `launcher.so`: `launcher.o` (`60 / 60`, 133 non-debug sections): **`dis_same sym_same sec_same`**.
- `matsys_controls`: `mdlpicker.o` (274 non-debug sections): **`dis_same sym_same sec_same`**.
- `vgui_controls`: `FileOpenStateMachine.o`, `PerforceFileExplorer.o`, `PerforceFileList.o`, `perforcefilelistframe.o`
  all compile cleanly with updated `IP4` vtable offsets (not linked into any retail Linux `.so`).

0 regressions.

### 132. `public/builddisp.cpp`: duplicate `m_Alphas[i] = tmpAlphas[i];` in `CCoreDispSurface::AdjustSurfPointData` (intake `win-r2-headers-builddisp-adjustsurf.patch`)

From `bms-win-r2` (`45fd50bf8`, blob `4bd11f6d57429f61c44c2c3ecb7b18642b939cac`): adds the duplicate
`m_Alphas[i] = tmpAlphas[i];` line in `CCoreDispSurface::AdjustSurfPointData` (line 408, inside `#pragma optimize( "g", off )`
from lines 176-2262). Under MSVC with global optimizations disabled, this emits the second store present in retail
Windows `engine.dll` (+1,305 B exact). Landed unguarded because GCC 4.8 ignores `#pragma optimize( "g", off )` and
eliminates the redundant store, producing byte-identical Linux objects.

Non-breaking, standalone. Linux verification (FASTAS + i386 `as`, `same.sh`, strict `.r3f`, `snap/er3`):
- `engine_srv.so` `builddisp.o`: **`dis_same sym_same sec_same`** (40 non-debug sections), **82 / 82** strict exact
  (**46,577 / 46,577 B**, 100.0% whole TU).
- `engine.so` `builddisp.o` (`.r3f`): **`dis_same sym_same sec_same`** (40 non-debug sections), **82 / 82** strict exact
  (**46,577 / 46,577 B**, 100.0% whole TU).
- `client.so` and `server_srv.so` do not compile `public/builddisp.cpp` (only `engine` builds it on Linux; `hammer_dll`,
  `vbsp`, and `vrad_dll` also compile it on Windows).

0 regressions.

### 133. `public/saverestoretypes.h`: SDK 2013 MP `CSaveRestoreSegment::_rotr` loop on non-Windows (intake `server-r2-saverestoretypes-rotr.patch`)

From `bms-server-r2` (`6d79347e2`, blob `7227a8123bbb680244e1bbb2d8d82d781f07dd58`): restores the SDK 2013 MP (`0d8dceea`)
`#ifndef _WIN32` `#undef _rotr` member `CSaveRestoreSegment::_rotr( unsigned val, int shift )` loop in `public/saverestoretypes.h`,
dropping `<x86intrin.h>`, the Clang fallback `_rotr`, and `COMPILE_TIME_ASSERT( sizeof( unsigned int ) == 4 );` in `HashString`.
Windows (`_WIN32`) still uses MSVC's `_rotr` intrinsic untouched.

Non-breaking, standalone. Linux verification (FASTAS + i386 `as`, `--rm --cpus 2`, `same.sh`, strict `.r3f`, `snap/int4` & `snap/er3`):
- `server_srv.so` `saverestore.o`:
  - With `bms-server-r2 6d79347e2` `game/shared/saverestore.cpp`: **203 -> 206 / 209 (+3 net strict exact, +6 -3, +799 B,
    41,973 -> 42,772 / 43,921 B, 95.7% -> 97.4%)**. Gained all 6 prior misses (`CSave::WriteHeader` 336 B, `CRestore::ReadFields`
    864 B, `CRestore::ReadInterval` 235 B, `CRestore::ReadQuaternion` 227 B, `CRestore::ReadFloat` 179 B, `CRestore::ReadShort` 227 B);
    3 unit-size inline-budget shifts (`CSaveRestoreBlockSet::WriteSaveHeaders` 791 -> 783 B with out-of-line
    `CUtlMemory<SaveRestoreBlockHeader_t>::Purge` 75 B, `CRestore::ReadVector` 243 -> 187 B, `CRestore::ReadInt` 235 -> 179 B).
  - With `snap/int4` `game/shared/saverestore.cpp`: **202 -> 205 / 209 (+3 net strict exact, +6 -3, +799 B, 93.9% -> 95.7%)** (same 6 gained, same 3 unit-size shifts).
- `client.so` `saverestore.o` (`snap/int4`, `.r3f`): **291 -> 296 / 307 (+5 strict exact, -0, +3,077 B, 35,621 -> 38,698 / 39,787 B,
  88.8% -> 97.3%)** — bonus win! Gained: `CSave::WriteHeader` (336 B), `CSave::WriteGameField` (789 B), `CRestore::ReadFields`
  (864 B), `CRestore::ReadString` (176 B), `CRestore::ReadGameField` (912 B).
- All other `saverestoretypes.h` includers tested across all 4 modules are **`dis_same sym_same sec_same`** (0 regressions):
  - `engine_srv.so` (`snap/er3`): `host.o` (50 non-debug secs), `sv_main.o` (280 secs) (`engine_srv` does not compile `host_saverestore.cpp`).
  - `engine.so` (`snap/er3`): `host_saverestore.o` (416 secs), `host.o` (241 secs), `sv_main.o` (292 secs).
  - `server_srv.so` (`snap/int4`): `saverestore_gamedll.o` (23 secs), `physics_saverestore.o` (337 secs), `triggers.o` (1,358 secs), `gameinterface.o` (608 secs).
  - `client.so` (`snap/int4`): `cdll_client_int.o` (408 secs), `physics_saverestore.o` (461 secs), `view_effects.o` (295 secs).

0 regressions across non-`saverestore` callers; **+8 net strict exact (+3,876 B)** across `server_srv.so` and `client.so`.

### 134. `public/materialsystem/materialsystem_config.h`: move `SetFlag( MATSYS_VIDCFG_FLAGS_NO_WINDOW_BORDER, false )` after `RESIZING` (intake `win-r1-headers-matsys-config-noborder-order.patch`)

From `bms-win-r1` (`f9090270f`, blob `105c796c079edb711007b8fe9e5f01c98308d331`): moves
`SetFlag( MATSYS_VIDCFG_FLAGS_NO_WINDOW_BORDER, false );` in `MaterialSystem_Config_t::MaterialSystem_Config_t()` from
after `MATSYS_VIDCFG_FLAGS_VR_MODE` to immediately after `MATSYS_VIDCFG_FLAGS_RESIZING` (matching retail's flag
initialization order; fixes `g_config` dyninit 40 B exact -> `mat_stub.obj` FULL TU on Windows `materialsystem.dll`).

Landed unguarded, non-breaking, standalone. Linux verification (FASTAS + i386 `as`, `--rm --cpus 2`, `same.sh`, strict `.r3f`, `snap/int4` & `snap/er3`):
- `engine.so` `client.o`: **82 -> 83 / 87 (+1 strict exact, -0, +1,863 B, 18,995 -> 20,858 / 23,640 B, 80.4% -> 88.2%)** —
  bonus Linux win! Deterministically verified across repeated compiles (`base == base2`, `new == new2`): shifting the
  `SetFlag` order aligns GCC 4.8's stack spill-slot assignment (`-0x2cc`/`-0x2c4`/`-0x2c8`) in
  `CClientState::ConsistencyCheck(bool)` (+1,863 B) with retail `engine.so` byte-for-byte.
- `materialsystem_srv.so`: `cmaterialsystem.o` (790 non-debug sections, `476 / 488`) and `mat_stub.o` (1,681 non-debug
  sections, `959 / 959`, 100.0% whole TU) both **`dis_same sym_same sec_same`**.
- `replay.so`: `cl_replaymoviemanager.o` (189 non-debug sections, `117 / 117`, 100.0% whole TU) **`dis_same sym_same sec_same`**.
- `engine.so`: `matsys_interface.o` (87 non-debug sections, `63 / 68`) **`dis_same sym_same sec_same`**.
- `GameUI.so`: `BasePanel.o` (730 non-debug sections, `271 / 271`, 100.0% whole TU), `Options.o` (784 non-debug sections,
  `133 / 144`), and `OptionsSubVideo.o` (401 non-debug sections, `78 / 82`) all **`dis_same sym_same sec_same`**.

0 regressions; **+1 strict exact (+1,863 B)** on Linux `engine.so` `client.o`.

### 135. `public/raytrace.h` & `public/vgui_controls/Panel.h`: `virtual ~RayTracingEnvironment() {}` and `#ifdef KEYVALUES_H` for `PostMessageToAllSiblingsOfType` (intake `win-r2-headers-raytrace-panel.patch`)

From `bms-win-r2` (`4d1199daa`, blob `2177572865ed8b6828f229244a022f358d8d743a`):
1. `public/raytrace.h`: adds `virtual ~RayTracingEnvironment() {}` (Windows `vrad_dll.dll` / tool layout & vtable match;
   zero Linux shipping `.so` modules link `raytrace.a`).
2. `public/vgui_controls/Panel.h`: changes `#if 0` -> `#ifdef KEYVALUES_H` around the inline template definition of
   `Panel::PostMessageToAllSiblingsOfType<S>( KeyValues *, float )` so callers that include `KeyValues.h` before
   `Panel.h` (e.g. `bms-ui-r2` / `GameUI` `OptionsSubKeyboard` / `win-r2-ui-gameui-sectionedlist.patch`) can instantiate it.

Landed unguarded, non-breaking, standalone. Linux verification (FASTAS + i386 `as`, `--rm --cpus 2`, `same.sh`, strict `.r3f`, `snap/int4` & `snap/er3`):
- `raytrace`: `trace2.o` (30 non-debug sections; `.LFB4736 -> .LFB4740` confirms new destructor parsed) and `trace3.o`
  (21 non-debug sections) both **`dis_same sym_same sec_same`** (`raytrace.cpp` has a pre-existing unrelated
  `BoxSurfaceArea` redefinition vs `mathlib.h:1007` in both base and new; `raytrace.a` is not linked into any Linux
  retail `.so`).
- `vgui_controls` (vs retail `GameUI.so` `.r3f`): `Panel.o` (690 non-debug sections, `569 / 573`; `.LFB6591 -> .LFB6592`
  confirms `#ifdef KEYVALUES_H` template body parsed), `PropertyPage.o` (128 secs, `27 / 27`, 100.0%),
  `SectionedListPanel.o` (290 secs, `148 / 149`), and `AnimationController.o` (184 secs, `103 / 105`) all
  **`dis_same sym_same sec_same`**.
- `GameUI.so` (`.r3f`): `BasePanel.o` (730 secs, `271 / 271`, 100.0%), `OptionsSubKeyboard.o` (233 secs, `61 / 62`),
  and `Options.o` (784 secs, `133 / 144`) all **`dis_same sym_same sec_same`**.
- `engine.so` (`.r3f`): `vgui_basepanel.o` (62 secs, `18 / 18`, 100.0%) **`dis_same sym_same sec_same`**.

0 regressions.

### 136. `public/gamebspfile.h`: add `StaticPropLumpV7_t` (intake `small-gamebspfile-staticprop-v7.patch`)

From `bms-small-r2` (`09f732f7c`, blob `6e587363f16ed7092ff1cc7042820c79d9e2c24b`): adds `struct StaticPropLumpV7_t`
(V6 + `color32 m_DiffuseModulation`, with `DECLARE_BYTESWAP_DATADESC()`) between `StaticPropLumpV6_t` and
`StaticPropLumpV10_t` in `public/gamebspfile.h`. Matches retail Linux `bin/bsppack.so` `.rodata` (`StaticPropLumpV7_t`
at `0x8cb73` right after `StaticPropLumpV6_t` at `0x8cb60`), unlocking +3,437 B exact in `bsppack.so` `bsplib.o`
(`_GLOBAL__sub_I_bsplib.cpp` 3,213 B + `DataMapInit<StaticPropLumpV7_t>` 217 B + `GetBaseMap` 7 B -> `591/593 = 92.8% B`
on `bms-small-r2` once paired with `BEGIN_BYTESWAP_DATADESC( StaticPropLumpV7_t )` in `utils/common/bsplib.cpp`).

Landed unguarded, additive, non-breaking, standalone. Linux verification (FASTAS + i386 `as`, `--rm --cpus 2`, `same.sh`,
strict `.r3f`, `snap/int4` & `snap/er3`):
- `bsppack.so`: `bsplib.o` (259 non-debug sections) **`dis_same sym_same sec_same`**.
- `engine_srv.so`: `staticpropmgr.o` (251 secs, `250 / 255`) and `cmodel.o` (65 secs, `76 / 83`) both
  **`dis_same sym_same sec_same`**.
- `engine.so` (`.r3f`): `staticpropmgr.o` (253 secs, `250 / 256`) **`dis_same sym_same sec_same`**.
- `client.so` (`.r3f`): `detailobjectsystem.o` (492 secs, `314 / 331`) **`dis_same sym_same sec_same`**.

0 regressions.

Note on `common/studiobyteswap.cpp` (re-audited vs `datacache_srv.so` `720/724`, `studiobyteswap.o` `170/174`): left
untouched. Confirmed SDK 2013 MP (`0d8dceea`) `studiobyteswap.cpp` (+ `OriginalVertex_t`) produces identical `170/174`
(`+0/-0`), every function in the `11,647`-unit starting inline pool (`-fdump-ipa-inline-details`) is genuine retail code,
and the 4 remaining misses (`ByteswapVVD`, `ByteswapIKRules`, `ProcessMDLFields` net `0` `SrcNative<int>` inlines at the
`badness == -1` Fibonacci-heap tie-break right at `--param inline-unit-growth=30%`, cascading into `ByteswapMDLFile`'s
`+0x1c2a` gas `relax_frag` `eb 1f` vs `e9 1c 00 00 00` jump) are irreducible Fibonacci-heap tie-break noise (already
characterized in CHANGES 75 & 78).

### 137. `public/raytrace.h`: `Trace4RaysInternal<int nCullMode>` and `int nCullMode = 0` on both `Trace4Rays` overloads (intake `win-r1-raytrace-cullmode.patch`, header hunk only)

From `bms-win-r1` (`21ead7659`, blob `d866320a034ba08e3bca0c3e94ff92e3d986ea64`): applies ONLY the `public/raytrace.h`
hunk (adds `template <int nCullMode> void Trace4RaysInternal(...)` and `int nCullMode = 0` default parameter on both
`RayTracingEnvironment::Trace4Rays` overloads; `raytrace/raytrace.cpp` hunk — including `MAX_NODE_STACK_LEN` — stays
with `bms-small-r2`). Unlocks +7.9 KB `Trace4Rays` 3-way cull on Windows `vrad_dll.dll` (`89.7% B`).

**PAIRED MERGE** with `bms-small-r2`'s `raytrace/raytrace.cpp` half from `win-r1-raytrace-cullmode.patch` (because both
`Trace4Rays` definitions in `raytrace/raytrace.cpp` must carry the new `int nCullMode` parameter).

Landed unguarded. Linux verification (FASTAS + i386 `as`, `--rm --cpus 2`, `same.sh`, `snap/int4`):
- `raytrace/trace2.o` (30 non-debug sections): compiles cleanly with GCC 4.8, passing the new default `nCullMode = 0`
  argument (`movl $0x0, 0x14(%esp)`) to `RayTracingEnvironment::Trace4Rays`.
- `raytrace/trace3.o` (21 non-debug sections): compiles cleanly, **`dis_same sym_same sec_same`**.
- Zero Linux shipping `.so` binaries link `raytrace.a` (Windows tools only: `vrad_dll`, `hammer_dll`, etc.). 0 Linux regressions.

### 138. `public/optimize.h`: add `StripGroupHeader_t::SetVertex( int i, const Vertex_t &vert )` (intake `win-r1-optimize-setvertex.patch`)

From `bms-win-r1` (`10c1b2fed`, blob `e5ad4e55fa6a5a3af5245661325fddf01c045252`): adds inline member
`StripGroupHeader_t::SetVertex( int i, const Vertex_t &vert )` handling both `STRIPGROUP_USES_INT_VERTEX_ID` (`Vertex_t`)
and legacy `OriginalVertex_t` layouts (unlocks `studiomdl.exe` `95.8% -> 98.9% B` on `bms-small-r2` / Windows).

Landed unguarded, additive, non-breaking, standalone. Linux verification (FASTAS + i386 `as`, `--rm --cpus 2`, `same.sh`,
strict `fnmatch_named.py`, `snap/int4` & `snap/er3`):
- `studiorender_srv.so`: `r_studiodraw.o` (199 non-debug sections, `87 / 87`, 100.0%) and `studiorender.o` (53 secs,
  `32 / 33`) both **`dis_same sym_same sec_same`**.
- `datacache_srv.so`: `mdlcache.o` (402 secs, `217 / 226`) and `studiobyteswap.o` (58 secs, `170 / 174`) both
  **`dis_same sym_same sec_same`**.
- `engine_srv.so`: `l_studio.o` (238 secs, `142 / 143`) and `modelloader.o` (228 secs, `193 / 207`) both
  **`dis_same sym_same sec_same`**.

0 regressions.

### 139. `public/bspfile.h`, `public/gamebspfile.h`, `public/optimize.h`: `DWL_FLAGS_CASTENTITYSHADOWS`, `GAMELUMP_STATIC_PROPS_VERSION = 11`, `GetVertex` local `pVert` (intake `win-r1-headers-r4.patch`)

From `bms-win-r1` (`3258adb97`, blob `87cc03741fab24f2ae626cbbed99c774bf0882f3`):
1. `public/bspfile.h`: `#define DWL_FLAGS_CASTENTITYSHADOWS 0x0002` (already referenced in `dworldlight_t::shadow_cast_offset` comment).
2. `public/gamebspfile.h`: `GAMELUMP_STATIC_PROPS_VERSION` `10 -> 11` (referenced only by Windows tools `utils/vbsp/staticprop.cpp`
   and `utils/vrad/vradstaticprops.cpp`; engine `staticpropmgr.cpp` checks explicit lump version cases).
3. `public/optimize.h`: bind `Vertex_t *pVert = pVertex( i ); return *pVert;` in `StripGroupHeader_t::GetVertex`
   (unlocks `studiomdl.exe` `99.0% B` and `vrad_dll.dll` `91.5% B` on `bms-small-r2` / Windows).

Landed unguarded, non-breaking, standalone. Linux verification (FASTAS + i386 `as`, `--rm --cpus 2`, `same.sh`,
strict `fnmatch_named.py` / `.r3f`, `snap/int4` & `snap/er3`):
- `engine_srv.so`: `staticpropmgr.o` (251 secs, `250 / 255`), `l_studio.o` (238 secs, `142 / 143`), `modelloader.o`
  (228 secs, `193 / 207`) all **`dis_same sym_same sec_same`**.
- `engine.so` (`.r3f`): `lightcache.o` (126 secs, `64 / 65`) **`dis_same sym_same sec_same`**.
- `studiorender_srv.so`: `r_studiodraw.o` (199 secs, `87 / 87`, 100.0%) and `r_studiogettriangles.o` (45 secs, `9 / 9`,
  100.0%) both **`dis_same sym_same sec_same`**.
- `datacache_srv.so`: `mdlcache.o` (402 secs, `217 / 226`) and `studiobyteswap.o` (58 secs, `170 / 174`) both
  **`dis_same sym_same sec_same`**.
- `bsppack.so`: `bsplib.o` (259 secs) **`dis_same sym_same sec_same`**.

0 regressions.

### 140. `public/bspflags.h`: `#define CONTENTS_BLOCKLIGHT 0x400` (intake `win-r1-bspflags-blocklight.patch`)

From `bms-win-r1` (`306d85cee`, blob `9763cbb023faccdf8051e2fc1b302f286cdc67b2`): adds `#define CONTENTS_BLOCKLIGHT 0x400`
alongside `CONTENTS_UNUSED6` in `public/bspflags.h` (unlocks `vbsp.exe` `96.7% B` on `bms-small-r2` / Windows; 0 macro
collisions).

Landed unguarded, additive, non-breaking, standalone. Linux verification (FASTAS + i386 `as`, `--rm --cpus 2`, `same.sh`,
`snap/er3`):
- `engine_srv.so`: `cmodel.o` (65 non-debug sections) and `cmodel_bsp.o` (33 non-debug sections) both
  **`dis_same sym_same sec_same`**.

0 regressions.

### 141. `public/fgdlib/gdvar.h`: add `ivParticleSystem` (`27`) to `enum GDIV_TYPE` (intake `win-r1-fgdlib-header-particlesystem.patch`)

From `bms-win-r1` (`8e58dcc7e`, blob `f0765e4362816ee9f4b48f12924863a906a2d3dd`): adds `ivParticleSystem` (value `27`,
between `ivNodeDest` and `ivInstanceFile`) to `enum GDIV_TYPE` in `public/fgdlib/gdvar.h` (unlocks `fgdlib` 100% FULL
LIB on Windows: `gdvar.obj` 9/9 + `gamedata.obj` 37/37 `RemapKeyValue` 932 B).

Landed unguarded, non-breaking, standalone. Linux verification:
- Verified zero Linux `.mak` or shipping `.so` consumers (`fgdlib/` and `hammer/` are Windows tools-only; `grep` across
  `snap/int4` `*.mak` returned 0 hits). 0 Linux regressions.

### 142. `public/raytrace.h`: add `int nCullMode = 0` default arg to `AddToRayStream` / `FlushStreamEntry` / `FinishRayStream` (intake `win-r1-headers-raytrace-stream-cullmode.patch`)

From `bms-win-r1` (`ad223b880`, blob `0ab78c899a3b6f433b8e626061ebc701f1a19a57`): adds `int nCullMode = 0` default
argument to `RayTracingEnvironment::AddToRayStream`, `FlushStreamEntry`, and `FinishRayStream` in `public/raytrace.h`
(unlocks 100.000% FULL `raytrace.lib` + `vismat.obj` -> `vrad_dll.dll` `92.1% B` & `height2ssbump.exe` `99.14% B` on
Windows).

**PAIRED MERGE** with `bms-small-r2`'s `raytrace/trace2.cpp` half (`win-r1-raytrace-stream-cullmode.patch`), which
updates the three method definitions to match the `int nCullMode` parameter; default `= 0` preserves all existing callers.

Landed unguarded. Linux verification (FASTAS + i386 `as`, `--rm --cpus 2`, `same.sh`, `snap/int4`):
- `raytrace/trace3.o` (21 non-debug sections): compiles cleanly, **`dis_same sym_same sec_same`**.
- `raytrace/trace2.o` (paired with `win-r1-raytrace-stream-cullmode.patch` `raytrace/trace2.cpp`): compiles cleanly on
  Linux GCC 4.8 (`trace2.i386.o` 232,872 B).
- Zero Linux shipping `.so` binaries link `raytrace.a` (Windows tools only). 0 Linux regressions.

## Not done

- `IPrediction` / `CPrediction`: settled as client-lane work. Retail's table
  (client.so, `CBlackMesaPrediction`) ends `IPrediction` at slot 14
  (`SetLocalViewAngles`), as ours does. After `InPrediction` (15) retail has
  three getters (16 `bool` at +0x18 = `IsFirstTimePredicted`, 17 `int` at
  +0x2c = CS:GO's `GetLastAcknowledgedCommandNumber`
  (`m_nLastCommandAcknowledged`), 18 `int` at +0x10 =
  `GetIncomingPacketNumber`; bms-client-r2 session 6 correction), 19 CS:GO's
  `CheckMovingGround( C_BasePlayer *, double frametime )` (0x6b57e0; tests
  `FL_ONGROUND` and `FL_BASEVELOCITY`), then `RunCommand`, `SetupMove`,
  `FinishMove`, `SetIdealPitch`, a virtual `CheckError( int )` (24) and
  `_Update`. Note for bms-client-r2 in the requests README.
- `IClientLeafSystemEngine` slot 4: resolved as `DisableShadowDepthRendering`
  (see 126).
- `IClientEntityList` slot 9: see (62).
- `VEngineClient015` slot 152 stays unnamed (empty body; the others are
  named in 36, 37, 40 and 45).