//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#ifndef AI_BEHAVIOR_FORCE_LEAP_H
#define AI_BEHAVIOR_FORCE_LEAP_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_behavior.h"

class CAI_ForceLeapBehavior : public CAI_SimpleBehavior
{
	DECLARE_CLASS( CAI_ForceLeapBehavior, CAI_SimpleBehavior );

public:
	virtual const char *GetName() { return "Force Jump"; }

	virtual void GatherConditionsNotActive( void );
	virtual void BuildScheduleTestBits( void );
	virtual bool IsInterruptable( void );
	virtual void RunTask( const Task_t *pTask );
	virtual bool CanSelectSchedule( void );
	virtual int SelectSchedule( void );
	virtual void HandleAnimEvent( animevent_t *pEvent );
	virtual void StartTask( const Task_t *pTask );
	void Initiate( const Vector &vecLeapVelocity, Activity leapActivity );
	void ApplyLeapVelocity( void );

	enum
	{
		SCHED_FORCE_LEAP = BaseClass::NEXT_SCHEDULE,
		NEXT_SCHEDULE,

		TASK_BEGIN_JUMP = BaseClass::NEXT_TASK,
		TASK_LEAP_PROCESS,
		TASK_END_JUMP,
		NEXT_TASK,

		COND_FORCE_LEAP_TO_TARGET = BaseClass::NEXT_CONDITION,
		NEXT_CONDITION,
	};

	DEFINE_CUSTOM_SCHEDULE_PROVIDER;

private:
	Vector		m_vecLeapVelocity;
	Activity	m_LeapActivity;
};

#endif // AI_BEHAVIOR_FORCE_LEAP_H
