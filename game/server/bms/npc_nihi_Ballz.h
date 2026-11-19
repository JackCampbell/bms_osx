//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Energy balls the Nihilanth and its vortex shield throw.
//
//=============================================================================//

#ifndef NPC_NIHI_BALLZ_H
#define NPC_NIHI_BALLZ_H
#ifdef _WIN32
#pragma once
#endif

#include "props.h"

struct NihiBallzParams_t
{
	NihiBallzParams_t()
	{
		m_bUnused1 = false;
		m_bUnused2 = false;
	}

	int				ballType;
	float			m_fScale;
	float			m_fActivationDelay;
	int				m_nActualExplosionType;
	float			m_fExplosionDmg;
	float			m_fExplosionDelay;
	float			m_fExplosionRadius;
	bool			m_bDamageOverTime;
	float			m_fDOTDamage;
	float			m_fDOTDamageRadius;
	CBaseEntity		*m_pTarget;
	float			m_fPredictionTime;
	float			m_fVelocityTime;
	Vector			m_vecVelocity;
	int				m_nUnknown40;
	int				numShockwaves;
	bool			m_bUnused1;
	int				m_nUnknown4C;
	bool			m_bUnused2;
};

class CNihiBallz : public CDynamicProp
{
	DECLARE_CLASS( CNihiBallz, CDynamicProp );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

public:
	CNihiBallz();

	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual void	OnRestore( void );
	virtual Class_T	Classify( void );
	virtual int		OnTakeDamage( const CTakeDamageInfo &info );
	virtual void	Event_Killed( const CTakeDamageInfo &info );
	virtual void	Touch( CBaseEntity *pOther );

	static CNihiBallz *Shoot( CBaseEntity *pOwner, Vector vecOrigin, NihiBallzParams_t params );

	void			ManualAwake( float flDelay );
	void			Explode( CBaseEntity *pOther, trace_t *pTrace );
	void			MyThink( void );
	void			MyThinkSleep( void );
	void			SetModelScaleBasedonRadInUnits( float flRadius, float flChangeDuration );
	void			NotifyNihiAboutMyDeath( void );

	int				m_nBallID;
	NihiBallzParams_t myParams;
	float			m_fTimeToActivate;
	float			m_fTimeToExplode;
	int				m_nBallzOutState;
	EHANDLE			m_hUnknown6E8;
	bool			m_bBallActive;
	bool			m_bTouched;
	bool			m_bSupposeToBeDEAD;
	Vector			m_vecMyLocalPos;
	Vector			m_vecMyLocalPosDirection;
	float			m_fMYLocalPosDist;
	float			m_fSuckSpeed;
	float			m_fSinThetaFreq;
	float			m_fCosThetaFreq;
	float			m_fSinThetaScale;
	float			m_fCosThetaScale;
	CNetworkVar( int, m_nNumShockwaves );
	CNetworkVar( int, m_iShockwavesIndex );
	int				m_nUnknown728;
	EHANDLE			m_Light;
	CNetworkVar( float, m_fMyRadius );
	CNetworkVar( int, m_nBallTypeNum );
	int				m_nUnknown738;
	int				m_nUnknown73C;
};

#endif // NPC_NIHI_BALLZ_H
