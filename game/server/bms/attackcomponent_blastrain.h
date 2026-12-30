//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: The Nihilanth's rain of charged blasts on a set of ground points
//
//=============================================================================//

#ifndef ATTACKCOMPONENT_BLASTRAIN_H
#define ATTACKCOMPONENT_BLASTRAIN_H
#ifdef _WIN32
#pragma once
#endif

#include "attackcomponent_base.h"
#include "utlvector.h"

class CBaseCombatCharacter;
class CParticleSystem;
class CNPC_Nihilanth;

struct BlastRainAttackConfiguration
{
	Vector	m_vecOrigin;
	float	m_flDelayMin;								// seconds, per group of four blasts
	float	m_flDelayMax;
	float	m_flChargeTimeMin;							// seconds of warning before the explosion
	float	m_flChargeTimeMax;
	float	m_flDamage;
	float	m_flDamageRadius;
	float	m_flAttackRadius;
	float	m_flSpacing;								// units between blasts, only for LaunchBlastRain
};

//-----------------------------------------------------------------------------
// One blast: waits, shows a warning effect, then explodes
//-----------------------------------------------------------------------------
class CBlastRainSingleAttackController
{
public:
	DECLARE_CLASS_NOBASE( CBlastRainSingleAttackController );
	DECLARE_DATADESC();

	enum State
	{
		STATE_INIT = 0,
		STATE_DELAY,
		STATE_CHARGE,
		STATE_EXPLODE,
		STATE_FINISHED,

		STATE_COUNT
	};

	CBlastRainSingleAttackController() { m_StateCurrent = STATE_INIT; }
#ifdef BMS_WIN32_SERVER
	virtual ~CBlastRainSingleAttackController() = default;
#else
	virtual ~CBlastRainSingleAttackController() {}
#endif

	void ConfigureSingleAttackController( CBaseCombatCharacter *pParent, const Vector &vecOrigin, float flDelay, float flChargeTime, float flDamage, float flRadius, bool bPhase3 );
	void OnRestore();
	void Terminate( bool bRemove );
	bool IsFinished() const;
	void GotoState( const State &state );
	void OnBeginState( const State &state );
	void OnEndState( const State &state );
	void Tick( float flFrameTime );

	static float s_flNextAvailableSoundCue;

private:
	void Explode();
	void RemoveWarningEffect();

	float							m_ArrayStateTimeTargets[STATE_COUNT];	// 0x4
	CHandle<CParticleSystem>		m_hWarningParticleSystem;				// 0x18
	float							m_flDamageAmount;						// 0x1c
	float							m_flDamageRadius;						// 0x20
	Vector							m_vecObjectOrigin;						// 0x24
	CHandle<CBaseCombatCharacter>	m_hParentCombatCharacter;				// 0x30
	bool							m_bPhase3;								// 0x34	// only chooses the effect
	State							m_StateCurrent;							// 0x38
};

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
class CAttackComponentBlastRain : public CAttackComponentBase
{
public:
	DECLARE_CLASS( CAttackComponentBlastRain, CAttackComponentBase );
	DECLARE_DATADESC();

	CAttackComponentBlastRain() : m_pNihi( NULL ) {}
	virtual ~CAttackComponentBlastRain();

	virtual void Tick( float flFrameTime );
	virtual void OnRestore();

	void EnsureEverythingReady();
	// nMode 1 or 2 (the same): points are offsets from the floor under config.m_vecOrigin, otherwise world positions.
	// vecCenter is not used. pNihilanth is told when the last blast is over, and passing it also gives the phase 3 look.
	void LaunchBlastRainOnPoints( const CUtlVector<Vector> &points, const BlastRainAttackConfiguration &config, int nMode, Vector vecCenter, CNPC_Nihilanth *pNihilanth, bool bKeepAllPoints );
	// Fills a circle of m_flAttackRadius with rings of points.
	void LaunchBlastRain( const BlastRainAttackConfiguration &config, CNPC_Nihilanth *pNihilanth );

private:
	CUtlVector<CBlastRainSingleAttackController>	m_BlastRainSingleAttackControllersList;	// 0xc
	CNPC_Nihilanth									*m_pNihi;								// 0x20
};

#endif // ATTACKCOMPONENT_BLASTRAIN_H
