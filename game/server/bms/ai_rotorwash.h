//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Rotor wash component for helicopters (pushes physics objects, kicks up dust).
//
//=============================================================================//

#ifndef AI_ROTORWASH_H
#define AI_ROTORWASH_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_component.h"
#include "utlvector.h"

struct washentity_t
{
	DECLARE_DATADESC();

	EHANDLE		hEntity;
	float		flWashStartTime;
};

class CAI_RotorWash : public CAI_Component
{
	DECLARE_CLASS( CAI_RotorWash, CAI_Component );

public:
	DECLARE_SIMPLE_DATADESC();

	CAI_RotorWash();
	~CAI_RotorWash();

	void	Init( CAI_BaseNPC *pOuter );
	void	SetRadius( float flRadius );
	void	SetPushForce( float flPushForce, float flPushForceMax );
	void	StartRotorWash( void );
	void	StopRotorWash( void );
	void	Transmit( CCheckTransmitInfo *pInfo, bool bAlways );
	void	Update( void );

private:
	bool	DidPush( washentity_t *pWash, const Vector &vecForce );
	void	PhysicsPush( void );

	EHANDLE						m_hRotorWash;				// +0x08
	CUtlVector<washentity_t>	m_hEntitiesPushedByWash;	// +0x0c
	float						m_flEntSearchTime;			// +0x20
	float						m_flRadius;					// +0x24
	float						m_flPushForce;				// +0x28
	float						m_flPushForceMax;			// +0x2c
};

#endif // AI_ROTORWASH_H
