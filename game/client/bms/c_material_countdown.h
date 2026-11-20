//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client side of env_material_timer: the countdown the MaterialCountdown proxy reads
//
//=============================================================================//

#ifndef C_MATERIAL_COUNTDOWN_H
#define C_MATERIAL_COUNTDOWN_H
#ifdef _WIN32
#pragma once
#endif

class C_MaterialCountdown : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_MaterialCountdown, C_BaseEntity );
	DECLARE_CLIENTCLASS();
	DECLARE_DATADESC();

	C_MaterialCountdown();
	virtual ~C_MaterialCountdown();

	bool	m_bActive;
	bool	m_bStarted;
	float	m_flEndTime;
	float	m_fLength;
};

C_MaterialCountdown *GetMaterialCountdown();

#endif // C_MATERIAL_COUNTDOWN_H
