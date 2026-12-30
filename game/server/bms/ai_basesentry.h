//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Base class of npc_sentry_ground and npc_sentry_ceiling. How they work is described in ai_basesentry.cpp.
//
//=============================================================================//

#ifndef AI_BASESENTRY_H
#define AI_BASESENTRY_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_basenpc.h"

class SmokeTrail;

extern Activity ACT_SENTRY_CLOSE;
extern Activity ACT_SENTRY_CLOSED_IDLE;
extern Activity ACT_SENTRY_FIRE;
extern Activity ACT_SENTRY_OPEN;
extern Activity ACT_SENTRY_OPEN_IDLE;

#define SF_SENTRY_START_RETIRED		( 1 << 16 )			// 65536, switched off until input Deploy or Toggle
#define SF_SENTRY_NEVER_RETIRE		( 1 << 17 )			// 131072, keeps scanning instead of closing after one sweep
#define SF_SENTRY_NO_SHOOTING		( 1 << 18 )			// 262144, aims but doesn't fire; inputs Enable/DisableShooting

class CAI_BaseSentry : public CAI_BaseNPC
{
public:
	DECLARE_CLASS( CAI_BaseSentry, CAI_BaseNPC );
	DECLARE_DATADESC();
	DEFINE_CUSTOM_AI;	// schedule loader is the first member (0xe35), sizeof 0xec8

	virtual void Spawn();
	virtual void Activate();
	virtual Class_T Classify();
	virtual void Event_Killed( const CTakeDamageInfo &info );
	virtual void UpdateOnRemove();
	virtual void MakeTracer( const Vector &vecTracerSrc, const trace_t &tr, int iTracerType );
	virtual bool FInViewCone( const Vector &vecSpot );
	virtual bool HandleInteraction( int interactionType, void *data, CBaseCombatCharacter *sourceEnt );
	virtual Vector EyeDirection2D();
#ifdef BMS_WIN32_SERVER
	virtual bool CanBecomeServerRagdoll() { return false; }
#else
	virtual bool CanBecomeServerRagdoll();
#endif
	virtual Vector GetAttackSpread( CBaseCombatWeapon *pWeapon, CBaseEntity *pTarget );
	virtual void NPCThink();
	virtual void RunAI();
	virtual int SelectSchedule();
	virtual void StartTask( const Task_t *pTask );
	virtual void RunTask( const Task_t *pTask );
	virtual void RemoveIgnoredConditions();
	virtual void UpdateEfficiency( bool bInPVS );
	virtual bool IsValidEnemy( CBaseEntity *pEnemy );
	virtual void AimGun( float flInterval );
	virtual void OnUpdateShotRegulator();
#ifdef BMS_WIN32_SERVER
	virtual void DeploySound() {}
	virtual void RetractSound() {}
	virtual void MotorSound() {}
	virtual void MotorStopSound() {}
	virtual void PingSound() {}
	virtual void ShootSound() {}
	virtual float GetMotorSpeed() { return 1250.0f; }
	virtual float GetScanPitch() { return 0; }
#else
	virtual void DeploySound();
	virtual void RetractSound();
	virtual void MotorSound();
	virtual void MotorStopSound();
	virtual void PingSound();
	virtual void ShootSound();
	virtual float GetMotorSpeed();
	virtual float GetScanPitch();
#endif

	bool IsDeployed() const;
	bool IsRetired() const;
	bool IsClosed();
	bool IsAimGunFinished() const;
	Vector GetTargetPos( int iAttachment );
	void SetAimingGun( bool bAiming );

	void InputDeploy( inputdata_t &inputdata );
	void InputRetire( inputdata_t &inputdata );
	void InputToggle( inputdata_t &inputdata );
	void InputDisableShooting( inputdata_t &inputdata );
	void InputEnableShooting( inputdata_t &inputdata );

	enum
	{
		SCHED_SENTRY_DEPLOY = BaseClass::NEXT_SCHEDULE,
		SCHED_SENTRY_REDEPLOY,
		SCHED_SENTRY_RETIRE,
		SCHED_SENTRY_SCAN,
		SCHED_SENTRY_SCAN_AND_CLOSE,
		SCHED_SENTRY_TARGET,
		SCHED_SENTRY_WAIT_DEPLOYED,
		SCHED_SENTRY_WAIT_RETIRED,
		NEXT_SCHEDULE,

		TASK_SENTRY_RETRACT = BaseClass::NEXT_TASK,
		TASK_SENTRY_DEPLOY,
		TASK_SENTRY_RESET,
		TASK_SENTRY_SCAN,
		TASK_SENTRY_TARGET,
		NEXT_TASK,

		NEXT_CONDITION = BaseClass::NEXT_CONDITION,
	};

protected:
	COutputEvent	m_OnDeploy;	// 0xe38
	COutputEvent	m_OnRetire;	// 0xe50
	bool	m_bAimingGun;	// 0xe68
	bool	m_bDeployed;	// 0xe69					// = switched on; the gun can still be folded up
	float	m_flMaxPitch;	// 0xe6c
	float	m_flMinPitch;	// 0xe70
	float	m_flMinYaw;	// 0xe74
	float	m_flMaxYaw;	// 0xe78
	float	m_flTargetExpiry;	// 0xe7c				// when to stop aiming after the enemy is gone
	int	m_iMuzzle;	// 0xe80
	int	m_iTargetingLaser;	// 0xe84
	int	m_iPitch;	// 0xe88
	int	m_iYaw;	// 0xe8c
	int	m_iAmmoType;	// 0xe90
	CHandle<SmokeTrail>	m_hSmoke;	// 0xe94
	QAngle	m_angDelta;	// 0xe98						// degrees the barrel still has to turn
	QAngle	m_angLocalTarget;	// 0xea4				// wanted barrel angles, relative to the sentry
	QAngle	m_angWorldTarget;	// 0xeb0				// direction the bullets are fired in
	Vector	m_vecMuzzle;	// 0xebc
};

#endif // AI_BASESENTRY_H
