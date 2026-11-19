# ccl-hud: CPotteryWheelPanel::ResetView and CMDLPanel body groups

**Superseded** by bms-ui-r2 45614f59 `requests/ui-matsys-controls-bms.patch` (same ResetView and body group
declarations, plus their bodies); ccl-hud applies that patch as its overlay (copy in
`devtools/bytematch/bms/ccl-hud/ui-matsys-controls-bms.patch`, apply with `git apply -C1`). Notes below kept for reference.

Header part (`ccl-hud-matsys-controls-resetview-bodygroups.patch`, for bms-headers-r2, on top of
2c998a2a's retail CPotteryWheelPanel layout):

- `CPotteryWheelPanel` has one more virtual than ours: retail vtable slot 240 of every
  `CPotteryWheelPanel`-derived class is 0x7cfea0, a no-argument camera reset (CS:GO's `ResetView`),
  declared before `OnPaint3D`. Without it every `CMDLPanel` virtual from slot 240 on is one slot
  low (`OnPaint3D` 241, `EnterManipulationMode` 242, `SetupRenderState` 243, `SetMDL` 244/245,
  `SetModelAnglesAndPosition` 246, `SetupFlexWeights` 247, `FireEvent` 248, `PrePaint3D` 249,
  `PostPaint3D` 250, `RenderingRootModel` 251, `RenderingMergedModel` 252, `GetOverrideMaterial` 253).
  Retail `ProxyUICharacterPreview` (client TU 276) calls `SetMDL` through +0x3d0/+0x3d4.
- `CMDLPanel` has three non-virtual body group helpers (retail client.so, TU 662/667 range):
  0x7ce510 `SetBodygroup( int iGroup, int iValue )`, 0x7ce590 `ResetBodygroups()` (sets every
  body part to 0), 0x7ce640 `FindBodygroupByName( const char * )` (returns -1 when absent).
  Names are ours.

Implementation part, for bms-ui-r2 (`vgui2/matsys_controls`), from retail disassembly:

```cpp
void CPotteryWheelPanel::ResetView()     // 0x7cfea0, 246 bytes
{
	// m_vecCameraOffset = (100, 0, 0); SetIdentityMatrix( m_CameraPivot );
	// reset the three camera manipulators' state (the first one's +0x10..+0x24 fields:
	// 0, 0, 0.523599 (30 deg), -2.35619 (-135 deg), 0, false) then call its vtable +0x2c;
	// offset matrix from m_vecCameraOffset, ConcatTransforms( m_CameraPivot, offset, worldToCamera ),
	// MatrixAngles( worldToCamera, m_Camera.m_angles ), MatrixGetColumn( worldToCamera, 3, m_Camera.m_origin )
}

void CMDLPanel::SetBodygroup( int iGroup, int iValue )   // 0x7ce510
{
	studiohdr_t *pStudioHdr = m_RootMDL.m_MDL.GetStudioHdr();
	if ( !pStudioHdr || iGroup >= pStudioHdr->numbodyparts )
		return;
	mstudiobodyparts_t *pBodyPart = pStudioHdr->pBodypart( iGroup );
	if ( iValue >= pBodyPart->nummodels )
		return;
	int iCurrent = ( m_RootMDL.m_MDL.m_nBody / pBodyPart->base ) % pBodyPart->nummodels;
	m_RootMDL.m_MDL.m_nBody = ( m_RootMDL.m_MDL.m_nBody - ( iCurrent * pBodyPart->base ) + ( iValue * pBodyPart->base ) );
}

void CMDLPanel::ResetBodygroups()   // 0x7ce590
{
	studiohdr_t *pStudioHdr = m_RootMDL.m_MDL.GetStudioHdr();
	if ( !pStudioHdr )
		return;
	for ( int i = 0; i < pStudioHdr->numbodyparts; ++i )
		SetBodygroup( i, 0 );
}

int CMDLPanel::FindBodygroupByName( const char *pName )   // 0x7ce640
{
	studiohdr_t *pStudioHdr = m_RootMDL.m_MDL.GetStudioHdr();
	if ( pStudioHdr )
	{
		for ( int i = 0; i < pStudioHdr->numbodyparts; ++i )
		{
			if ( !V_stricmp( pName, pStudioHdr->pBodypart( i )->pszName() ) )
				return i;
		}
	}
	return -1;
}
```

Measured with the header part applied locally (ccl-hud overlay): client TU 276 33/37 functions.
