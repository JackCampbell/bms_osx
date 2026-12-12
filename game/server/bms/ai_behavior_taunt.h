//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#ifndef AI_BEHAVIOR_TAUNT_H
#define AI_BEHAVIOR_TAUNT_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_behavior.h"

class CAI_TauntBehavior : public CAI_SimpleBehavior
{
	DECLARE_CLASS( CAI_TauntBehavior, CAI_SimpleBehavior );

public:
#ifdef BMS_WIN32_SERVER
	virtual const char *GetName();
#else
	virtual const char *GetName() { return "Taunt"; }
#endif

	virtual bool FValidateHintType( CAI_Hint *pHint );
	virtual bool IsInterruptable( void );
	virtual void StartTask( const Task_t *pTask );
	virtual void RunTask( const Task_t *pTask );
	virtual int SelectSchedule( void );
	CAI_Hint *GetNearestHintNode( void );
	virtual bool CanSelectSchedule( void );
	virtual void GatherConditions( void );

	enum
	{
		SCHED_GARGA_TAUNT = BaseClass::NEXT_SCHEDULE,
		NEXT_SCHEDULE,

		TASK_GET_PATH_TO_TAUNT = BaseClass::NEXT_TASK,
		TASK_TAUNT_INDEFINITE,
		NEXT_TASK,

		COND_CANCEL_TAUNT = BaseClass::NEXT_CONDITION,
		COND_CHANGE_HINT,
		NEXT_CONDITION,
	};

	DEFINE_CUSTOM_SCHEDULE_PROVIDER;

private:
};

#endif // AI_BEHAVIOR_TAUNT_H
