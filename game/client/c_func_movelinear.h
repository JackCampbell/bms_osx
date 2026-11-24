//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: func_movelinear / func_water_analog (moving water with a fluid controller)
//
//=============================================================================//

#ifndef C_FUNC_MOVELINEAR_H
#define C_FUNC_MOVELINEAR_H
#ifdef _WIN32
#pragma once
#endif

#include "c_basetoggle.h"
#include "materialsystem/MaterialSystemUtil.h"

class IPhysicsFluidController;

// ------------------------------------------------------------------------
class C_FuncMoveLinear: public C_BaseToggle
{
public:
	DECLARE_CLASS( C_FuncMoveLinear, C_BaseToggle );
	DECLARE_CLIENTCLASS();

	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_vecVelocity );
	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_fFlags );

	C_FuncMoveLinear();
	virtual ~C_FuncMoveLinear() {}
	virtual void OnDataChanged( DataUpdateType_t type );

	void SetupFluidController( void );
	void WakeFluidController( void );

	// Names unknown (retail offsets 0x6b8, 0x6bc).
	int					m_nUnknown6b8;
	int					m_nUnknown6bc;

	IMaterial			*m_pWaterMaterial;
	CMaterialReference	m_BottomMaterial;
	CMaterialReference	m_UnderwaterOverlay;
	char				m_netWaterMaterial[255];
	bool				m_bRefract;
	bool				m_bFogEnabled;
	Vector				m_vecFogColor;
	float				m_flFogStart;
	float				m_flFogEnd;
	IPhysicsFluidController *m_pFluidController;
	float				m_flLastMoveTargetTime;
};

#define CFuncMoveLinear C_FuncMoveLinear

C_FuncMoveLinear *GetWaterAnalogEntity( C_BaseEntity *pEntity );

#endif // C_FUNC_MOVELINEAR_H
