//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#ifndef AI_BEHAVIOR_CHARGE_H
#define AI_BEHAVIOR_CHARGE_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_behavior.h"

class CAI_ChargeBehavior : public CAI_SimpleBehavior
{
	DECLARE_CLASS( CAI_ChargeBehavior, CAI_SimpleBehavior );
	DECLARE_DATADESC();

public:
	CAI_ChargeBehavior();

	virtual const char *GetName() { return "Charge"; }

	virtual int SelectSchedule( void );
	virtual bool IsInterruptable( void );
	virtual void StartTask( const Task_t *pTask );
	bool IsValidPath( void );
	virtual bool CanSelectSchedule( void );
	void IdealYawChargeUpdate( const Vector &vecDir );
	virtual void RunTask( const Task_t *pTask );
	bool ShouldProbeCollideAgainstEntity( CBaseEntity *pEntity );

	enum
	{
		SCHED_CHARGE = BaseClass::NEXT_SCHEDULE,
		NEXT_SCHEDULE,

		TASK_CHARGE = BaseClass::NEXT_TASK,
		TASK_CHARGE_CRASH,
		NEXT_TASK,

		NEXT_CONDITION = BaseClass::NEXT_CONDITION,
	};

	DEFINE_CUSTOM_SCHEDULE_PROVIDER;

private:
	CSimpleStopwatch	m_flChargeTimer;
};

#endif // AI_BEHAVIOR_CHARGE_H
