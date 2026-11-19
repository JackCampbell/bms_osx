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

	virtual void Spawn()
	{
		BaseClass::Spawn();
		AddFlag( FL_SWIM );
		m_iLastWaterLevel = GetWaterLevel();
	}
	virtual bool FVisible( CBaseEntity *pEntity, int traceMask = MASK_BLOCKLOS, CBaseEntity **ppBlocker = NULL );
	virtual bool IsValidEnemy( CBaseEntity *pEnemy );
	virtual bool CanBeAnEnemyOf( CBaseEntity *pEnemy );
	virtual bool OverrideMove( float flInterval );
	virtual bool IsUnreachable( CBaseEntity *pEntity );
	virtual void ValidateGoalPosition( Vector &vecGoal );
	virtual void ApplyVelocity( Vector &vecVelocity );
	virtual void GetAngleLimits( float &flPitch, float &flYaw, float &flRoll );
	virtual void CheckWaterSplash();

	float	GetWaterLevelFraction();
	bool	CanMeleeAttack();

protected:
	int		m_iLastWaterLevel;	// 0xe68
};

#endif // AI_BASESWIMMER_H
