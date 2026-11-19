//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#ifndef AI_BASESENTRY_H
#define AI_BASESENTRY_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_basenpc.h"

//=========================================================
// schedules
//=========================================================
enum
{
	SCHED_SENTRY_DEPLOY = LAST_SHARED_SCHEDULE,
	SCHED_SENTRY_REDEPLOY,
	SCHED_SENTRY_RETIRE,
	SCHED_SENTRY_SCAN,
	SCHED_SENTRY_SCAN_AND_CLOSE,
	SCHED_SENTRY_TARGET,
	SCHED_SENTRY_WAIT_DEPLOYED,
	SCHED_SENTRY_WAIT_RETIRED,

	LAST_BASE_SENTRY_SCHEDULE,
};

//=========================================================
// tasks
//=========================================================
enum
{
	TASK_SENTRY_RETRACT = LAST_SHARED_TASK,
	TASK_SENTRY_DEPLOY,
	TASK_SENTRY_RESET,
	TASK_SENTRY_SCAN,
	TASK_SENTRY_TARGET,

	LAST_BASE_SENTRY_TASK,
};

class CAI_BaseSentry : public CAI_BaseNPC
{
public:
	DECLARE_CLASS( CAI_BaseSentry, CAI_BaseNPC );
	DECLARE_DATADESC();
	DEFINE_CUSTOM_AI;	// schedule loader is the first member (0xe35), sizeof 0xec8

	virtual void Spawn();
	virtual void Activate();
	virtual Class_T Classify();
	virtual void Event_Killed( CTakeDamageInfo const& a0 );
	virtual void UpdateOnRemove();
	virtual void MakeTracer( Vector const& a0, CGameTrace const& a1, int a2 );
	virtual bool FInViewCone( Vector const& a0 );
	virtual bool HandleInteraction( int a0, void* a1, CBaseCombatCharacter* a2 );
	virtual Vector EyeDirection2D();
	virtual bool CanBecomeServerRagdoll();
	virtual Vector GetAttackSpread( CBaseCombatWeapon* a0, CBaseEntity* a1 );
	virtual void NPCThink();
	virtual void RunAI();
	virtual int SelectSchedule();
	virtual void StartTask( Task_t const* a0 );
	virtual void RunTask( Task_t const* a0 );
	virtual void RemoveIgnoredConditions();
	virtual void UpdateEfficiency( bool a0 );
	virtual bool IsValidEnemy( CBaseEntity* a0 );
	virtual void AimGun( float a0 );
	virtual void OnUpdateShotRegulator();
	virtual void DeploySound();
	virtual void RetractSound();
	virtual void MotorSound();
	virtual void MotorStopSound();
	virtual void PingSound();
	virtual void ShootSound();
	virtual float GetMotorSpeed();
	virtual float GetScanPitch();
	void InputDeploy( inputdata_t &inputdata );
	void InputRetire( inputdata_t &inputdata );
	void InputToggle( inputdata_t &inputdata );
	void InputDisableShooting( inputdata_t &inputdata );
	void InputEnableShooting( inputdata_t &inputdata );

	bool IsDeployed() const;
	bool IsRetired() const;
	bool IsClosed();
	bool IsAimGunFinished() const;
	Vector GetTargetPos( int iAttachment );
	void SetAimingGun( bool bAiming );

protected:
	COutputEvent	m_OnDeploy;	// 0xe38
	COutputEvent	m_OnRetire;	// 0xe50
	bool	m_bAimingGun;	// 0xe68
	bool	m_bDeployed;	// 0xe69
	float	m_flMaxPitch;	// 0xe6c
	float	m_flMinPitch;	// 0xe70
	float	m_flMinYaw;	// 0xe74
	float	m_flMaxYaw;	// 0xe78
	float	m_flTargetExpiry;	// 0xe7c
	int	m_iMuzzle;	// 0xe80
	int	m_iTargetingLaser;	// 0xe84
	int	m_iPitch;	// 0xe88
	int	m_iYaw;	// 0xe8c
	int	m_iAmmoType;	// 0xe90
	EHANDLE	m_hSmoke;	// 0xe94
	QAngle	m_angDelta;	// 0xe98
	QAngle	m_angLocalTarget;	// 0xea4
	QAngle	m_angWorldTarget;	// 0xeb0
	Vector	m_vecMuzzle;	// 0xebc
};

#endif // AI_BASESENTRY_H
