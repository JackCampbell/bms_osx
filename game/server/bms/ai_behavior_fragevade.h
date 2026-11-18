//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#ifndef AI_BEHAVIOR_FRAGEVADE_H
#define AI_BEHAVIOR_FRAGEVADE_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_behavior.h"

class CAI_FragEvadeBehavior : public CAI_SimpleBehavior
{
	DECLARE_CLASS( CAI_FragEvadeBehavior, CAI_SimpleBehavior );
	DECLARE_DATADESC();

public:
	virtual const char *GetName() { return "FragEvade"; }

	virtual bool IsInterruptable( void );
	virtual int TranslateSchedule( int scheduleType );
	void BuildScheduleTestBitsNotActive( void );
	virtual int SelectSchedule( void );
	virtual bool CanSelectSchedule( void );
	void FindGrenadeCover( CSound*, Vector & );
	virtual void StartTask( const Task_t *pTask );

	enum
	{
		SCHED_TAKE_COVER_FROM_GRENADE = BaseClass::NEXT_SCHEDULE,
		NEXT_SCHEDULE,

		TASK_RUN_FIND_GRENADE_COVER = BaseClass::NEXT_TASK,
		NEXT_TASK,

		NEXT_CONDITION = BaseClass::NEXT_CONDITION,
	};

	DEFINE_CUSTOM_SCHEDULE_PROVIDER;

private:
};

#endif // AI_BEHAVIOR_FRAGEVADE_H
