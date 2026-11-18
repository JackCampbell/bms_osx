# bms-ui request patches

Measured on bms-ui with `devtools/bytematch/bms/ui/overlay.sh` (bms-tier + bms-headers heads,
`headers-appsystem-tier1.patch`, `tier-icvar-cvar-linkage.patch`, then the `ui-*.patch` files here).

| Patch | Owner | Why (retail evidence, build 26713286) |
|---|---|---|
| `ui-vgui-panel-scheme.patch` | bms-headers (`public/vgui/IClientPanel.h`, `IPanel.h`, `IScheme.h`, `public/vgui_controls/Panel.h`) | See below. Required by bms-ui's `vgui2/` sources (they no longer compile without it). |
| `ui-vgui-surface.patch` | bms-headers (`public/vgui/ISurface.h`) | See below. Required by bms-ui's `vguimatsurface/`; needs bms-matsys' `matsys-headers.patch` (`ITexture` shareable slots). |
| `ui-vgui-controls.patch` | bms-headers (`public/vgui_controls/TextEntry.h`, `BuildGroup.h`) | Retail `TextEntry` vtable has one slot after `GetTextRange( char *, int, int )` (GameUI.so 0x224d10, an inline `return _dataChanged;` - `_dataChanged` is at +0x1e4 in our layout, which is now retail's size, 1600); named `IsDataChanged` here. Retail `BuildGroup` has 25 slots, ours 26: slots 11/12 are `MousePressed` (1737 bytes) and `MouseReleased` (222 bytes), so `PanelAdded` is not virtual (Panel's calls through slot 16 = `HasRulersOn` confirm the shift). |

The overlay also applies bms-matsys' `matsys-bitmap.patch` and `matsys-headers.patch`: vguimatsurface
and matsys_controls call `IMaterialSystem`/`IMatRenderContext`/`ITexture` throughout, and
matsys_controls needs `BindLocalCubemap( tex, origin )` (bms-ui passes `vec3_origin`).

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
