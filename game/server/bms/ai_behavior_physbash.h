//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#ifndef AI_BEHAVIOR_PHYSBASH_H
#define AI_BEHAVIOR_PHYSBASH_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_behavior.h"

class CAI_PhysicsBashBehavior : public CAI_SimpleBehavior
{
	DECLARE_CLASS( CAI_PhysicsBashBehavior, CAI_SimpleBehavior );
	DECLARE_DATADESC();

public:
	CAI_PhysicsBashBehavior();

	virtual const char *GetName() { return "Swat"; }

	virtual int SelectSchedule( void );
	virtual bool IsInterruptable( void );
	virtual void HandleAnimEvent( animevent_t *pEvent );
	virtual void RunTask( const Task_t *pTask );
	bool FoundBlockingOject( void );
	virtual bool CanSelectSchedule( void );
	Activity GetSwatActivity( void );
	virtual void StartTask( const Task_t *pTask );

	enum
	{
		SCHED_SWAT_OBJECT = BaseClass::NEXT_SCHEDULE,
		NEXT_SCHEDULE,

		TASK_SWAT_OBJECT = BaseClass::NEXT_TASK,
		NEXT_TASK,

		NEXT_CONDITION = BaseClass::NEXT_CONDITION,
	};

	DEFINE_CUSTOM_SCHEDULE_PROVIDER;

private:
	EHANDLE	m_hPhysicsObj;
	CSimpleStopwatch	m_flPhysAttackTimer;
};

#endif // AI_BEHAVIOR_PHYSBASH_H
