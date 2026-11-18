//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#ifndef AI_BASEFLYER_H
#define AI_BASEFLYER_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_baseaviator.h"

class CAI_BaseFlyer : public CAI_BaseAviator<CAI_BaseNPC>
{
public:
	DECLARE_CLASS( CAI_BaseFlyer, CAI_BaseAviator<CAI_BaseNPC> );
	DECLARE_DATADESC();

	virtual Activity NPC_TranslateActivity( Activity eNewActivity );
	virtual int		SelectSchedule( void );
	virtual int		TranslateSchedule( int scheduleType );
	virtual void	StartTask( const Task_t *pTask );
	virtual bool	IsActivityMovementPhased( Activity activity );
	virtual bool	MovementCost( int moveType, const Vector &vecStart, const Vector &vecEnd, int iSrcNode, int iDestNode, float *pCost );
	virtual Activity TranslateActivity( Activity baseAct );

	DEFINE_CUSTOM_AI;

	enum
	{
		SCHED_FLYER_PATROL = BaseClass::NEXT_SCHEDULE,
		SCHED_FLYER_CHASE_ENEMY,
		SCHED_FLYER_CHASE_ENEMY_FAILED,
		NEXT_SCHEDULE,

		// One task and one condition, neither registered with the schedule
		// provider (derived classes start at LAST_SHARED_* + 1).
		TASK_FLYER_UNKNOWN = BaseClass::NEXT_TASK,
		NEXT_TASK,

		COND_FLYER_UNKNOWN = BaseClass::NEXT_CONDITION,
		NEXT_CONDITION,
	};

protected:
	// members are the aviator template's; DEFINE_CUSTOM_AI's schedule loader ends the object (sizeof 0xe68)
};

#endif // AI_BASEFLYER_H
