//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#ifndef AI_BASESWIMMER_H
#define AI_BASESWIMMER_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_baseflyer.h"

class CAI_BaseSwimmer : public CAI_BaseFlyer
{
public:
	DECLARE_CLASS( CAI_BaseSwimmer, CAI_BaseFlyer );
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual bool FVisible( CBaseEntity* a0, int a1, CBaseEntity** a2 );
	virtual bool IsValidEnemy( CBaseEntity* a0 );
	virtual bool CanBeAnEnemyOf( CBaseEntity* a0 );
	virtual bool OverrideMove( float a0 );
	virtual bool IsUnreachable( CBaseEntity* a0 );
	virtual void ValidateGoalPosition( Vector& a0 );
	virtual void ApplyVelocity( Vector& a0 );
	virtual void GetAngleLimits( float& a0, float& a1, float& a2 );
	virtual void CheckWaterSplash();

protected:
	int		m_iLastWaterLevel;	// 0xe68
};

#endif // AI_BASESWIMMER_H
