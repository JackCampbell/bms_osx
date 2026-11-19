//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Homing ball the controller throws at its target
//
//=============================================================================//

#ifndef MISC_PSYCHOKINESIS_PROJECTILE_H
#define MISC_PSYCHOKINESIS_PROJECTILE_H
#ifdef _WIN32
#pragma once
#endif

#include "baseanimating.h"

class CPsychokinesisProjectile : public CBaseAnimating
{
public:
	DECLARE_CLASS( CPsychokinesisProjectile, CBaseAnimating );
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void Precache();
	virtual void OnRestore();

	void HomingThink();
	void SetTargetEntity( CBaseEntity *pTarget );

private:
	void InitAssociatedEffects();
	void PrepareToVanish();

	float m_flSpawnTime;
	EHANDLE m_hTargetEntity;
};

#endif // MISC_PSYCHOKINESIS_PROJECTILE_H
