//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#ifndef AI_BEHAVIOR_HEAL_H
#define AI_BEHAVIOR_HEAL_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_behavior.h"

class CAI_BehaviorHeal : public CAI_SimpleBehavior
{
	DECLARE_CLASS( CAI_BehaviorHeal, CAI_SimpleBehavior );
	DECLARE_DATADESC();

public:
	virtual const char *GetName() { return "Heal"; }

	CAI_BehaviorHeal();

	virtual int SelectSchedule( void );
	virtual void OnScheduleChange( void );
	virtual int SelectFailSchedule( int failedSchedule, int failedTask, AI_TaskFailureCode_t taskFailCode );
	virtual void StartTask( const Task_t *pTask );
	virtual void Precache( void );
	virtual void HandleAnimEvent( animevent_t *pEvent );
	virtual bool CanSelectSchedule( void );
	virtual void RunTask( const Task_t *pTask );

	DEFINE_CUSTOM_SCHEDULE_PROVIDER;

public:
	virtual CBaseEntity *FindHealTarget( void );
	virtual bool ShouldHealTarget( CBaseEntity *pTarget );
	virtual void OnHealTarget( CBaseEntity *pTarget );

	bool IsHealing( void );
	bool IsAvailableToHeal( void );
	void OnKilled( void );

	void SetHealRearmTime( float flValue );
	void SetHealAmount( float flValue );
	void SetHealthThreshold( float flValue );
	void SetMaxHealDistance( float flValue );

	enum
	{
		SCHED_HEAL = BaseClass::NEXT_SCHEDULE,
		NEXT_SCHEDULE,

		TASK_HEAL_GET_PATH_TO_TARGET = BaseClass::NEXT_TASK,
		TASK_HEAL,
		NEXT_TASK,

		COND_HEAL = BaseClass::NEXT_CONDITION,
		NEXT_CONDITION,
	};

private:
	float	m_flNextHealTime;
	float	m_flHealRearmTime;
	float	m_flAmount;
	float	m_flHealthThreshold;
	float	m_flMaxHealDistance;
};

#endif // AI_BEHAVIOR_HEAL_H
