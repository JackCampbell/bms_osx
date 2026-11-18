//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#ifndef AI_BASELANDVEHICLE_H
#define AI_BASELANDVEHICLE_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_blended_movement.h"
#include "ai_basenpc.h"

class CAI_BaseLandVehicle : public CAI_BlendedNPC
{
public:
	DECLARE_CLASS( CAI_BaseLandVehicle, CAI_BlendedNPC );
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual Class_T Classify();
	virtual bool PassesDamageFilter( CTakeDamageInfo const& a0 );
	virtual void TraceAttack( CTakeDamageInfo const& a0, Vector const& a1, trace_t * a2, CDmgAccumulator* a3 );
	virtual void PopulatePoseParameters();
	virtual bool FInAimCone( Vector const& a0 );
	virtual Vector Weapon_ShootPosition();
	virtual bool ShouldGib( CTakeDamageInfo const& a0 );
	virtual int TranslateSchedule( int a0 );
	virtual void StartTask( Task_t const* a0 );
	virtual void RunTask( Task_t const* a0 );
	virtual void UpdateEfficiency( bool a0 );
	virtual void AimGun( float a0 );
	virtual bool CurrentWeaponLOSCondition( Vector const& a0, bool a1 );
	virtual void OnUpdateTurret( float a0 );
	void InputForcePathNode( inputdata_t &inputdata );
	void InputKill( inputdata_t &inputdata );


protected:
	Vector	m_angAimDelta;	// 0xe38
	Vector	m_angAimLocal;	// 0xe44
	float	m_flUnknownE50;	// 0xe50 (aim cone limits, names unknown)
	float	m_flUnknownE54;	// 0xe54
	float	m_flUnknownE58;	// 0xe58
	float	m_flUnknownE5C;	// 0xe5c
	int		m_iUnknownE60;	// 0xe60

	DEFINE_CUSTOM_AI;	// schedule loader at 0xe64, sizeof 0xe68
};

#endif // AI_BASELANDVEHICLE_H
