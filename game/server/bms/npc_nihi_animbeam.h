//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: The Nihilanth's final flash beam.
//
//=============================================================================//

#ifndef NPC_NIHI_ANIMBEAM_H
#define NPC_NIHI_ANIMBEAM_H
#ifdef _WIN32
#pragma once
#endif

#include "baseanimating.h"
#include "newlights.h"

class CBeam;
class CNewLightPoint;

class CNihiAnimeBeam : public CBaseAnimating
{
	DECLARE_CLASS( CNihiAnimeBeam, CBaseAnimating );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

public:
	CNihiAnimeBeam();
	~CNihiAnimeBeam();

	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual void	OnRestore( void );
	virtual Class_T	Classify( void );
	virtual void	Touch( CBaseEntity *pOther );

	static CNihiAnimeBeam *Shoot( CBaseEntity *pOwner, Vector vecOrigin, CBaseEntity *pTarget );

	void			UpdateDirectionFromTarget( CBaseEntity *pTarget, bool bInstant );
	void			MyThink( void );

	CNewLightPoint	*m_pLight;
	GodRaysSettings_t m_GodRaysStart;
	GodRaysSettings_t m_GodRaysCharge;
	GodRaysSettings_t m_GodRaysDamage;
	chLightsSettings_t m_LightStart;
	chLightsSettings_t m_LightCharge;
	chLightsSettings_t m_LightDamage;
	CBaseEntity		*m_pTarget;
	CBeam			*m_pBeamTracker;
	CBaseEntity		*m_pDamageBeam;
	CBaseEntity		*m_pParticle;
	float			m_fTimeToSpawnBall;
	float			m_fTimeToSpawnDmgBeam;
	float			m_fTTLTracking;
	float			m_fTTLChargeUp;
	float			m_fTTLDamage;
	CNetworkVar( int, m_nState );
	CNetworkVar( float, m_fChargeUpFactor );
	CNetworkVar( float, m_fDamageLength );
	CNetworkVar( float, m_fRadiusMdlX );
	CNetworkVar( float, m_fRadiusMdlY );
	CNetworkVar( float, m_fRadiusMdlZ );
};

#endif // NPC_NIHI_ANIMBEAM_H
