# bms-ui request patches

Round 2 (bms-ui-r2) measures with `devtools/bytematch/bms/ui/overlay_r2.sh` on top of the merged
bms-headers and bms-tier-r2: bms-engine-r2's Steamworks 1.52 headers (`steamworks152.py`),
`headers-appsystem-tier1.patch`, bms-matsys' `matsys-bitmap.patch`, then every `ui-*.patch` here.
Round 1 used `overlay.sh` (bms-tier + bms-headers heads plus their request patches).

After integration 1 (bms-xengine 79fb2cc9) only `ui-animationcontroller`, `ui-engineclient015`, `ui-enginesound`,
`ui-igameui`, `ui-inputsystem` and the `DrawPrintText` bool of `ui-vgui-surface` are still outstanding;
`ui-vgui-surface.patch` now carries only that bool, the rest of it is in bms-xengine.

After bms-headers-r2 9f02e13e: `ui-igameui` and `ui-inputsystem` are in; `ui-igametypes` is dropped
(headers-r2's `igametypes.h` is a superset). `ui-engineclient015.patch` is now a delta on top of
headers-r2's `VEngineClient015`: it names slots 156/157 `GetStartupImage` / `GetMainMenuBackgroundImage`
`( char *, int )` (GameUI2's root panel calls them; headers-r2 has `Unknown156/157( void *, void * )`) and
appends slot 163 `IsInCommentaryMode` (engine.so `CEngineClient` has 164 slots; headers-r2 stops at 162).
Still outstanding: that delta, `ui-animationcontroller`, `ui-enginesound`, the `ui-vgui-surface` bool.

After bms-headers-r2 1f8ac8d2: slots 156/157, `ui-animationcontroller` and the `DrawPrintText` bool are in.
headers-r2 keeps `IsInCommentaryMode` out of `IVEngineClient` (no retail slot-163 caller; no UI caller
either), so `ui-engineclient015.patch` is retired. `ui-enginesound` landed in bms-headers-r2 5b0aa186
(merged at 1df7bf14); only `ui-language-bms` (below) is still outstanding.

New: `ui-language-bms.patch` (bms-headers-r2, `common/language.cpp`/`.h`) adds Crowbar's
`GetBMSLanguageForVGUILocalizationName( const char * )` and `IsLanguageSupportedBMS( const char * )` after
`GetLanguageVGUILocalization` (engine_srv.so 0x2b6c0/0x2b750 with symbols; GameUI.so 0x1b7b60/0x1b7bf0). Both
walk a 31-entry `ELanguage` table (English..Arabic, GameUI.so .rodata 0x488120) with a range-for by
reference and compare `GetLanguageShortName( eLang )`. Byte-exact in GameUI's language.o (9/9); GameUI's
`COptionsSubAudio::OnResetData` calls the first one.

After bms-headers-r2 a74677ba (merged in the tenth session): `ui-language-bms` and the
AnimationController queue declarations are in. Outstanding:

- `ui-matsys-controls-bms.patch` (updated): besides the `CMDLPanel` bodygroup helpers, the protected
  colour-picker handlers and `CPotteryWheelPanel::ResetView`, it now declares CS:GO's
  `CPotteryWheelPanel::OnMouseDoublePressed` (overrides Panel slot 107, no new slot; GameUI.so 0x3198c0),
  `SetGridColor( int, int, int )` (0x31bf20) and `SetParentMouseNotify( bool )` (0x31e310). The header
  already had the matching CS:GO bitfields (`m_bParentMouseNotify` is bit 1 of the byte at 0x4c4).
- `ui-animationcontroller-visible.patch` (new, `public/vgui_controls/AnimationController.h`): Crowbar's
  `UtlSymId_t m_sVisible` after `m_sModelPos` (retail constructor stores the "visible" symbol at +0x1b2,
  which was padding, so no layout change). `GetValue`/`SetValue` read and write it through
  `IsVisible`/`SetVisible`. vgui_controls is also linked into client.so, so client lanes see the same.

After bms-headers-r2 34b5eb93 (merged in the eleventh session): the `CMDLPanel` bodygroup helpers, colour-picker
handlers, `ResetView` and the pottery-wheel members are in. Outstanding:

- `ui-matsys-controls-bms.patch` (rebased): only CS:GO's `CPotteryWheelPanel::OnMouseDoublePressed` (overrides
  Panel slot 107), `SetGridColor( int, int, int )` and `SetParentMouseNotify( bool )` declarations are left.
- `ui-animationcontroller-visible.patch` (unchanged).
- `ui-listviewpanel-bms.patch` (new, `public/vgui_controls/ListViewPanel.h`): Crowbar's single-selection mode.
  `SetSingleSelectionMode( bool )` / `IsSingleSelectionMode()` are new virtuals right after
  `SetSingleSelectedItem` (retail GameUI slots 234/235 at 0x395cb0/0x395cd0, so `OnSliderMoved` and
  `GetItemsPerColumn` move to 236/237; the `OnSliderMoved` message-map entry stores vtable offset 0x3b0 + 1),
  an `ApplySettings` override reading `"singleSelectionMode"` (0x396100), and `bool m_bSingleSelectionMode` at
  0x1d8 (retail size 0x1dc, the constructor clears it). Bodies are in bms-ui-r2's `ListViewPanel.cpp`; client.so
  links the same vgui_controls.
- `ui-cvarslider-bms.patch` (new, `common/GameUI/cvarslider.cpp`): retail `CCvarSlider::SetupSlider` (GameUI
  0x1add90, 295 bytes) has no `ConVarRef` min/max clamp; without it `ApplySettings` and both constructors inline
  `SetupSlider` as retail does. The `use_convar_minmax` animation variable stays (retail has the string).

After bms-headers-r2 3e080a4e (merged in the twelfth session): `ui-matsys-controls-bms`,
`ui-animationcontroller-visible`, `ui-listviewpanel-bms` and `ui-cvarslider-bms` are in; their patch files are
removed. No request to bms-headers-r2 is outstanding.

Round 2 requests (details in the lane report, /Volumes/Storage/sco/bms-survey/lane-ui-r2.md):

| Patch | Owner | Why (retail evidence, build 26713286) |
|---|---|---|
| `ui-inputsystem.patch` | bms-headers (`public/inputsystem/iinputsystem.h`) | Retail `CInputSystem` vtable (65 slots) and its callers: no joystick/Novint/primary-user slots, Steam Input 005 block (slots 37-61), `ActivateSteamControllerActionSetForSlot( int, GameActionSet_t )`. Needs Steamworks 1.52 (`isteaminput.h`). vgui2 `KeyCode_VirtualKeyToVGUI` and vguimatsurface now call the right slots. |
| `ui-engineclient015.patch` | bms-headers (`public/cdll_int.h`) | engine.so's `CEngineClient` has 164 slots: `Key_LookupBindingList` (23), `GetLevelNameShort` (53), `MapHasLightMapAlphaData` (106), `Key_LookupBindingListExact` (136) inserted, 15 appended (`SolidMoved`, `TriggerMoved`, ..., `IsInCommentaryMode`); names from the engine functions each slot wraps, `UnknownNNN` where not recovered. GameUI +58 functions, GameUI2 `CRunGameEngine`. |
| `ui-igameui.patch` | bms-headers (`common/GameUI/IGameUI.h`) | `IGameUI : IBaseInterface` (retail `CGameUI` in GameUI.so and GameUI2.so starts with the destructor pair, 47 slots) and `OnLevelLoadingStarted( const char *levelName, bool bLocalServer, bool bShowProgressDialog )` (both modules read three arguments). Engine/client callers need the same. |
| `ui-igametypes.patch` | bms-headers (new `public/engine/igametypes.h`) | Both GameUI modules fetch `VENGINE_GAMETYPES_VERSION001` and call slot 2 (`Initialize( false )`) after the destructor pair. Minimal declaration. |
| `ui-steamworks152-context.patch` | bms-headers / bms-engine-r2 (`steamworks152.py` output, `public/steam/steam_api_internal.h`) | Retail `CSteamAPIContext` is 23 pointers (0x5c: GameUI `Shutdown` clears 0x5c bytes, GameUI2 `Initialize` stores offsets 0..0x58); the generated 1.52 header still has `m_pSteamTV`, which `Init()` never sets. |
| `ui-language.patch` | bms-headers (`common/language.h`, `language.cpp`) | Retail `s_LanguageNames` (GameUI.so .data.rel.ro 0x531060, 24-byte entries) is None + 31 languages: Mexican Spanish, Indonesian, Lithuanian, Vietnamese, Arabic after Ukrainian (ICU codes copied, including `"vi - VN"` / `"ar - SA"`). |
| `ui-enginesound.patch` | bms-headers (`public/engine/IEngineSound.h`) | `EmitAmbientSound` returns the sound guid (`int`): GameUI2's `CMainMenuMusic::Play` (0x7f3b0) stores slot 11's result and later passes it to `IsSoundStillPlaying` (14), `StopSoundByGuid` (15) and `SetVolumeByGuid` (16). |
| `ui-animationcontroller.patch` | bms-headers (`public/vgui_controls/AnimationController.h`) | `AnimationController::CancelAnimation( Panel *, const char *variable )`: GameUI2.so 0xabb80 (between `CancelAnimationsForPanel` and `RemoveQueuedAnimationCommands`) removes the running animation of one variable; GameUI2's main menu calls it five times per slot. Implemented in bms-ui's `vgui2/vgui_controls/AnimationController.cpp`. |
| `ui-vgui-surface.patch` (updated) | bms-headers (`public/vgui/ISurface.h`) | `DrawPrintText( text, len, drawType, bool bUnknown = false )`: retail callers push a fifth argument (`vgui::Image::DrawPrintText` is 8 bytes longer than ours, GameUI2 `HybridButton::Paint`) and `CMatSystemSurface::DrawPrintText` (vguimatsurface 0x69970) reads it as a byte. |
| `ui-engineclient015.patch` (updated) | bms-headers (`public/cdll_int.h`) | Slots 156/157 named `GetStartupImage` ("console/startup%s" + widescreen suffix) and `GetMainMenuBackgroundImage` ("console/%s%s" from `CL_GetBackgroundLevelName`), both `( char *, int )`; IVEngineClient slot 28 is `IsConnected` (GameUI2 main menu). |
| `ui-vgui-controls.patch` (updated) | bms-headers | Adds `SectionedListPanel::SetProportional( bool, int nProportionalMode = 0 )`: the one-argument override had become an extra virtual (retail 269 slots, ours 270). |

Round 1 requests:

| Patch | Owner | Why (retail evidence, build 26713286) |
|---|---|---|
| `ui-vgui-panel-scheme.patch` | bms-headers (`public/vgui/IClientPanel.h`, `IPanel.h`, `IScheme.h`, `public/vgui_controls/Panel.h`) | See below. Required by bms-ui's `vgui2/` sources (they no longer compile without it). |
| `ui-vgui-surface.patch` | bms-headers (`public/vgui/ISurface.h`) | See below. Required by bms-ui's `vguimatsurface/`; needs bms-matsys' `matsys-headers.patch` (`ITexture` shareable slots). |
| `ui-vgui-controls.patch` | bms-headers (`public/vgui_controls/TextEntry.h`, `BuildGroup.h`) | Retail `TextEntry` vtable has one slot after `GetTextRange( char *, int, int )` (GameUI.so 0x224d10, an inline `return _dataChanged;` - `_dataChanged` is at +0x1e4 in our layout, which is now retail's size, 1600); named `IsDataChanged` here. Retail `BuildGroup` has 25 slots, ours 26: slots 11/12 are `MousePressed` (1737 bytes) and `MouseReleased` (222 bytes), so `PanelAdded` is not virtual (Panel's calls through slot 16 = `HasRulersOn` confirm the shift). |

The overlay also applies bms-matsys' `matsys-bitmap.patch` and `matsys-headers.patch`: vguimatsurface
and matsys_controls call `IMaterialSystem`/`IMatRenderContext`/`ITexture` throughout, and
matsys_controls needs `BindLocalCubemap( tex, origin )` (retail `CMDLPanel::OnPaint3D` passes
`Vector( -32768, -32768, -32768 )`).

## ui-vgui-surface.patch

Retail `CMatSystemSurface` has 186 vtable slots, ours 184 (vguimatsurface.so, layouts lane):

- **Three slots after `CreateNewTextureID`** (retail slots 41-43, 0x636f0/0x63720/0x63760): each calls
  `TextureDictionary()` and forwards the id to dictionary slots 2-4, which take the texture's
  `GetTextureValue()` and call `ITexture` slots 12-14 - the shareable-texture methods bms-matsys added
  (`GetShareableHandle`, `CompareExchangeShareableTextureLock( expected, desired )`,
  `LoadShareableTextureLock`). Named here `GetTextureShareableHandle`,
  `CompareExchangeTextureShareableLock`, `LoadTextureShareableLock`. BlackMesaUI's Qt renderer is the
  likely consumer (`BlackMesaUIInstance::setShareableTextureHandle`).
- **`CreateNewTextureID( bool procedural, bool bShareable )`**: retail 0x63650 passes two bools to
  `ITextureDictionary::CreateTexture`, which sets texture flag 0x4 after the procedural flag.
- **`GetProportionalBase` is gone** from the vtable (between `GetAbsoluteWindowBounds` and
  `CalculateMouseVisible`); kept as a non-virtual 640x480 inline because vgui_controls Frame/RichText and
  client code still call it.

## ui-vgui-panel-scheme.patch

- **Proportional mode.** Retail `CSchemeManager::GetProportionalScaledValue` (vgui2.so 0x18d60) takes
  `(mode, value)` and scales the screen height by 1/480 (mode 0) or 1/1080 (mode 1), constants at
  0x5c868/0x5c870; the `Ex` forms (0x194f0, 0x191d0) take `(mode, HScheme, value)`. Same vtable slots
  as SDK 2013, so `VGUI_Scheme010` is unchanged. Panels pass their own mode: retail
  `PanelListPanel::PanelListPanel` (GameUI.so 0x3d0c9c) reads `this+0xb8`, other callers call the new
  virtual `IClientPanel` slot 22 first (`ScalableImagePanel::ApplySettings`, 0x3eaca6).
  The 2-argument (480-base) forms stay as non-virtual inline wrappers so code outside bms-ui keeps
  compiling; they generate the same call as an explicit 0.
- **`IClientPanel::GetProportionalMode()`** after `IsProportional()`, **`IPanel::GetProportionalMode(VPANEL)`**
  after `IsProportional(VPANEL)`: retail `VPanelWrapper` slots 29-32 forward to `IClientPanel` slots
  21-24 (vgui2.so 0x26530..0x265c0), one more than SDK 2013.
- **`Panel`**: `int m_nProportionalMode = 0` after `m_pinSibling` (retail ctor stores 0 at +0xb8 between
  the PHandle at +0xb4 and the CUtlString at +0xbc); `SetProportional( bool, int nProportionalMode = 0 )`
  (GameUI.so 0x3b1320 compares and propagates both); `CSizerBase *m_pSizer` as the last member (+0x158,
  cleared at the end of `Init`, 0x3bb656); `GetSizer`/`SetSizer` and the two last vtable slots
  `GetSizerMinimumSize` / `GetSizerClientArea` (retail Panel vtable has 215 slots, ours had 212).
  Frame grows by exactly these 8 bytes (retail `new` size 580, ours was 572).
- **`CSizerBase` / `CBoxSizer`** (CS:GO-era sizers; RTTI in GameUI, ServerBrowser, vguimatsurface,
  GameUI2 and client): layout recovered from retail (`m_Members` CUtlVector of 0x1c-byte members at +4,
  cached minimum size at +0x18/+0x1c, `CBoxSizer::m_eOrientation` at +0x20, vtable
  `{dtor, dtor, DoLayout, CalculateSize}`), plus CS:GO's `SizerAddArgs_t` (expand factor, padding, minor
  expand, minimum size, ignore-member-minimum) and `SizerElementType_t`. The member layout
  (`m_pPanel`, `m_pSizer`, `m_nPadding`, `m_flExpandFactor`, `m_bMinorExpand`, `m_bIgnoreMemberMin`,
  `m_nMinX`, `m_nMinY`) is recovered from `CSizerMember::Fill` (GameUI.so 0x3b1a60). All 28 sizer
  functions in retail Panel.cpp (0x3acf20.., 0x3b17f0..0x3b2230) now match byte for byte; CS:GO's
  insertion helpers (`InsertPanel`/`AddSizer`/...) are not emitted in GameUI.so and are not declared yet.

Names chosen here (`GetProportionalMode`, `m_nProportionalMode`) are ours; retail has no symbols for them.

## ui-characterfile-gameui (to bms-cb-world-r2)

Retail GameUI compiles `public/CharacterFile.cpp` too, without the `cl_flex_*` ConVars. bms-ui-r2 carries
bms-cb-world-r2's file with the ConVar block wrapped in `#if defined( CLIENT_DLL ) || defined( GAME_DLL )`.
Details in `ui-characterfile-gameui.md`.

## ui-matsys-controls-bms.patch (to bms-headers-r2)

Two `public/matsys_controls` headers for Black Mesa's character dialog (GameUI):

- **`CColorPickerButton`**: `OnPicked`, `OnPreview` and `OnCancelled` are protected, not private. GameUI's
  `CCharacterColorPickerButton` overrides all three (its vtable slots 289-291) and calls
  `BaseClass::OnPicked` / `BaseClass::OnPreview` (retail GameUI.so 0x231ac0, 0x231bf0). Layout unchanged.
- **`CMDLPanel`**: `SetBodygroup( int, int )`, `ResetBodygroups()` and `FindBodygroupByName( const char * )`
  on the root model (non-virtual; retail GameUI.so 0x318730, 0x3187b0, 0x318860, all three exact with the
  bodies in `vgui2/matsys_controls/mdlpanel.cpp`). Names are ours.
- **`CPotteryWheelPanel`**: one more virtual, `ResetView()`, declared before `OnPaint3D` (retail slot 240,
  GameUI.so 0x31a0f0: identity pivot, camera offset (100, 0, 0), rotation manipulator back to its
  constructor angles, `UpdateCameraTransform()`; exact). It moves `OnPaint3D`, `EnterManipulationMode`,
  `SetupRenderState` and every `CMDLPanel` virtual down one slot, as in retail (`CMDLPanel` 254 slots,
  `CCharacterPreview::PrePaint3D` at 249). The name is ours. Every module that compiles matsys_controls or
  derives from `CMDLPanel` (client.so) gets the new slot.

## ui-ilocalize-version.patch (to bms-headers-r2)

`public/vgui/ILocalize.h`: `VGUI_LOCALIZE_INTERFACE_VERSION` is CS:GO's `"Localize_001"` in Black Mesa. No
retail module carries `"VGUI_Localize005"`; vgui2.so, GameUI.so, vguimatsurface.so, engine.so, client.so and
replay.so all carry `"Localize_001"`. vgui2's `LocalizedStringTable.cpp` static initialiser (which exposes
the table) only became strict-exact with that name; bms-ui-r2 uses `LOCALIZE_INTERFACE_VERSION` in its own
file meanwhile. Other users in the tree: `replay/replaysystem.cpp`, `utils/hlfaceposer/mdlviewer.cpp`.

Lead (not filed): `public/bone_setup.cpp` `CBoneSetup::AccumulatePose` in retail GameUI.so (0x1cb5f0) warns
`"%s: Non-finite cycle detected in pose: %f!"`, which our copy lacks (CS:GO-era check). (Landed in bms-headers-r2 c92fc0f90; `ui-ilocalize-version.patch` landed in 3a39b6803.)

## ui-isurface-compareexchange-uint32.patch (to bms-headers-r2, land together with bms-ui-r2 and bms-ccl-hud)

`public/vgui/ISurface.h`: `CompareExchangeTextureShareableLock` returns `uint32` (not `bool`), matching
`IShaderAPI`/`ITexture::CompareExchangeShareableTextureLock`:
- Retail `vguimatsurface.so` 0x740a0 (`CTextureDictionary::CompareExchangeShareableTextureLock`) calls
  `ITexture` slot 13 and returns `%eax` directly with no `testl %eax, %eax; setne %al` (ours emits
  `setne %al` because of `bool`).
- Retail `BlackMesaUI.so` 0x120e3 (`BlackMesaUIRenderer::render`) tests the return of
  `IProxyUIEngineClient::CompareExchangeShareableTextureLock(0x21d, 0)` with `testl %eax, %eax; je ...`
  (32-bit `unsigned int`, not `bool` `testb %al, %al`).
- Retail `client.so` 0x3ff370 / 0x415b70 (`ProxyUIEngineClient` / `ProxyUIRootPanel`) forward `ISurface`'s
  return value directly.
Int-4 commit `5880c29e` (`IProxyUIEngineClient::CompareExchangeShareableTextureLock` returning `bool`) is
therefore not taken on `bms-ui-r2`; once `ISurface.h` returns `uint32`, `vguimatsurface` (`MatSystemSurface`
and `TextureDictionary`), `bms-ccl-hud` (`ProxyUIRootPanel` and `ProxyUIEngineClient`) and `BlackMesaUI`
all agree on `uint32` / `unsigned int`.
