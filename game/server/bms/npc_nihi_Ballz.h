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

class CParticleSystem;
class CNewLightPoint;
class CBeam;

struct NihiBallzParams_t
{
	NihiBallzParams_t()
	{
		m_bNotifyNihi = false;
		m_bBeamSounds = false;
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
	bool			m_bRightHand;
	int				numShockwaves;
	bool			m_bNotifyNihi;
	int				m_nAttackType;
	bool			m_bBeamSounds;
};

class CNihiBallz : public CDynamicProp
{
	DECLARE_CLASS( CNihiBallz, CDynamicProp );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

public:
	CNihiBallz();
	~CNihiBallz();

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
	bool			SetModelScaleBasedonRadInUnits( float flRadius, float flModelRadius );
	void			NotifyNihiAboutMyDeath( void );

	int				m_nBallID;
	NihiBallzParams_t myParams;
	float			m_fTimeToActivate;
	float			m_fTimeToExplode;
	int				m_nBallzOutState;
	CHandle<CParticleSystem> m_hBallzOutParticle;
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
	CParticleSystem	*m_pParticleSystem;
	CHandle<CNewLightPoint> m_Light;
	CNetworkVar( float, m_fMyRadius );
	CNetworkVar( int, m_nBallTypeNum );
	CBeam			*m_pBeam1;
	CBeam			*m_pBeam2;
};

#endif // NPC_NIHI_BALLZ_H
