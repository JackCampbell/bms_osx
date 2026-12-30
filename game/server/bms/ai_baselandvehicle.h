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

// Base of npc_lav and npc_abrams: an NPC that drives along paths and aims a turret with two pose parameters.
class CAI_BaseLandVehicle : public CAI_BlendedNPC
{
public:
	DECLARE_CLASS( CAI_BaseLandVehicle, CAI_BlendedNPC );
	DECLARE_DATADESC();
	DEFINE_CUSTOM_AI;	// schedule loader is the first member (0xe35), sizeof 0xe64

	CAI_BaseLandVehicle();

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
	virtual void UpdateEfficiency( bool bInPVS );
	virtual void AimGun( float a0 );
	virtual bool CurrentWeaponLOSCondition( Vector const& a0, bool a1 );
	virtual float GetGunSpeed() const = 0;
	virtual void OnUpdateTurret( float a0 );

	enum
	{
		SCHED_LAND_VEHICLE_IDLE_WALK = LAST_SHARED_SCHEDULE,
		NEXT_SCHEDULE,
	};

	void SetTargetPosition( const Vector &vecTarget );
	void ClearTargetPosition();
	void InputForcePathNode( inputdata_t &inputdata );
	void InputKill( inputdata_t &inputdata );


protected:
	QAngle	m_angAimDelta;	// 0xe38					// what the turret still has to turn
	QAngle	m_angAimLocal;	// 0xe44					// where it should point, seen from the hull. Invalid: no target.
	// How far the turret can turn, from the model: lowest and highest pitch, then lowest and highest yaw.
	float	m_flUnknownE50;	// 0xe50 (aim cone limits, names unknown)
	float	m_flUnknownE54;	// 0xe54
	float	m_flUnknownE58;	// 0xe58
	float	m_flUnknownE5C;	// 0xe5c
	// When m_angAimLocal is forgotten.
	float	m_flUnknownE60;	// 0xe60 (time; turret idle face-random timer)
};

#endif // AI_BASELANDVEHICLE_H
