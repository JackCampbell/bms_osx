# Note for bms-ccl-hud: retail 0x4558d0 is TU 308's ammo HUD boot-up (not TU 307's)

**WITHDRAWN (session 17): don't apply `ccl-npc-weapons-tu308-hudweaponselectionbootup.patch`.** My session 16
reading of TU 291's boot table was one phase off. The table at 0x98e158 (indexed by the phase at +0x230, read at
0x42a226) sends phase 3 to 0x450cb0 and phase 4 to 0x4558d0. 0x450cb0 (214 B) looks up "CHudWeaponSelection" and
runs its "BootingUp"/"BootUpSlot" animations, so it is the real `HudWeaponSelectionBootUp`, now written in
`hl2/hud_weaponselection.cpp` (TU 307, exact). 0x4558d0 is bms-ccl-hud's `HudAmmoBootUp` (f2817244, exact), which
supersedes the patch below.

Session 16: written as `ccl-npc-weapons-tu308-hudweaponselectionbootup.patch` (against bms-ccl-hud
bfa2172f's `init_0308.cpp`, which bms-int-4 also has). It keeps the caller's name
`HudWeaponSelectionBootUp`, calls `QueueAnimationCommand` (retail 0x835b20/0x835cc0, not
`RunAnimationCommand` as sketched below) and stores the 99s one per statement in retail's order. Strict:
byte-exact (1,945 B); the rest of TU 308 unchanged (67/83, 16,639 B). Retail's factories register
both reserve vars as `"reserveammo"` too, so the duplicate name below is retail's and stays.

The client manifest puts 0x4558d0 (1,945 B) at the end of TU 307 (`hl2/hud_weaponselection.cpp`),
but it belongs to TU 308 (`init_0308.cpp`, ammo HUD):

- It follows every in-class (COMDAT) function of TU 307, so it can't be a plain function of that
  object; TU 308's factories start right after it (0x456070), so it's TU 308's first `.text`
  function (defined after the class bodies, before the two `DECLARE_HUDELEMENT` lines).
- It reads and writes only `CHudBaseAmmo` members (private in our class: a friend, like
  `HudArmorBootUp` in TU 290).
- Its only caller is TU 291's boot sequence (0x42a270), which `init_0291.cpp` declares as
  `HudWeaponSelectionBootUp()`. A name like `HudAmmoBootUp()` fits better; the symbol is unexported,
  so either name matches.

Body (offsets in `CHudBaseAmmo`; Panel at +0x28):

```cpp
void HudAmmoBootUp()
{
	CHudBaseAmmo *pPrimary = (CHudBaseAmmo *)gHUD.FindElement( "CHudWeaponPrimaryAmmo" );
	CHudBaseAmmo *pSecondary = (CHudBaseAmmo *)gHUD.FindElement( "CHudSecondaryPrimaryAmmo" );
	if ( pPrimary )
	{
		vgui::AnimationController *pController = vgui::GetAnimationController();
		if ( pController )
		{
			// +0x1cc, +0x1d4, +0x1e4, +0x1dc (store order) = 99; +0x1bc (m_bBootingUp) = 1.0f
			pPrimary->m_nClipAmmo = pPrimary->m_nClipMaxAmmo = pPrimary->m_nReserveMaxAmmo = pPrimary->m_nReserveAmmo = 99;
			pPrimary->m_bBootingUp = 1.0f;
			pController->RunAnimationCommand( pPrimary, "clipammo", 0, 0.1f, 3.0f, INTERPOLATOR_LINEAR );
			pController->RunAnimationCommand( pPrimary, "reserveammo", 0, 0.1f, 3.0f, INTERPOLATOR_LINEAR );
			pController->RunAnimationCommand( pPrimary, "bootingup", 0, 0.0f, 5.0f, INTERPOLATOR_LINEAR );
			pController->RunAnimationCommand( pPrimary, "clipammo", -1, 3.1f, 0.1f, INTERPOLATOR_LINEAR );
			pController->RunAnimationCommand( pPrimary, "reserveammo", -1, 3.1f, 0.1f, INTERPOLATOR_LINEAR );
			pController->RunAnimationCommand( pPrimary, "clipmaxammo", -1, 3.1f, 0.1f, INTERPOLATOR_LINEAR );
			pController->RunAnimationCommand( pPrimary, "reservemaxammo", -1, 3.1f, 0.1f, INTERPOLATOR_LINEAR );
			// colour arguments: +0x201 m_cWarnBrightTextFGColor, +0x1fc m_cWarnTextFGColor, +0x206 m_cWarnTextBGColor
			pController->RunAnimationCommand( pPrimary, "ClipFGColor", pPrimary->m_cWarnBrightTextFGColor, 0.0f, 0.1f, INTERPOLATOR_LINEAR );
			pController->RunAnimationCommand( pPrimary, "ClipFGColor", pPrimary->m_cWarnTextFGColor, 0.1f, 1.2f, INTERPOLATOR_LINEAR );
			pController->RunAnimationCommand( pPrimary, "ClipBGColor", pPrimary->m_cWarnTextBGColor, 0.0f, 0.1f, INTERPOLATOR_LINEAR );
			pController->RunAnimationCommand( pPrimary, "ReserveFGColor", pPrimary->m_cWarnBrightTextFGColor, 0.0f, 0.1f, INTERPOLATOR_LINEAR );
			pController->RunAnimationCommand( pPrimary, "ReserveFGColor", pPrimary->m_cWarnTextFGColor, 0.1f, 1.2f, INTERPOLATOR_LINEAR );
			pController->RunAnimationCommand( pPrimary, "ReserveBGColor", pPrimary->m_cWarnTextBGColor, 0.0f, 0.1f, INTERPOLATOR_LINEAR );
		}
	}
	if ( pSecondary )
	{
		// the same block for the secondary display
	}
}
```

Retail registers `"reservemaxammo"` as an animation variable name; `init_0308.cpp` registers
`m_nReserveMaxAmmo` as `"reserveammo"` (duplicate of `m_nReserveAmmo`'s name), worth checking
against the factory's anim-map strings.
