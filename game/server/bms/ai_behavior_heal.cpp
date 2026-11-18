//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"
#include "ai_behavior_heal.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

Activity ACT_HEAL;
int AE_HEAL;
int AE_CITIZEN_HEAL;

//-----------------------------------------------------------------------------
int CAI_BehaviorHeal::SelectSchedule( void )
{
	return BaseClass::SelectSchedule();
}

//-----------------------------------------------------------------------------
void CAI_BehaviorHeal::OnScheduleChange( void )
{
	BaseClass::OnScheduleChange();
}

//-----------------------------------------------------------------------------
int CAI_BehaviorHeal::SelectFailSchedule( int failedSchedule, int failedTask, AI_TaskFailureCode_t taskFailCode )
{
	return BaseClass::SelectFailSchedule( failedSchedule, failedTask, taskFailCode );
}

//-----------------------------------------------------------------------------
void CAI_BehaviorHeal::StartTask( const Task_t *pTask )
{
	BaseClass::StartTask( pTask );
}

//-----------------------------------------------------------------------------
void CAI_BehaviorHeal::OnHealTarget( CBaseEntity *pEntity )
{
}

//-----------------------------------------------------------------------------
void CAI_BehaviorHeal::Precache( void )
{
	BaseClass::Precache();
}

//-----------------------------------------------------------------------------
void CAI_BehaviorHeal::FindHealTarget( void )
{
}

//-----------------------------------------------------------------------------
void CAI_BehaviorHeal::HandleAnimEvent( animevent_t *pEvent )
{
	BaseClass::HandleAnimEvent( pEvent );
}

//-----------------------------------------------------------------------------
bool CAI_BehaviorHeal::CanSelectSchedule( void )
{
	return BaseClass::CanSelectSchedule();
}

//-----------------------------------------------------------------------------
void CAI_BehaviorHeal::RunTask( const Task_t *pTask )
{
	BaseClass::RunTask( pTask );
}

//-----------------------------------------------------------------------------
void CAI_BehaviorHeal::ShouldHealTarget( CBaseEntity *pEntity )
{
}

//-----------------------------------------------------------------------------
void CAI_BehaviorHeal::IsHealing( void )
{
}

//-----------------------------------------------------------------------------
void CAI_BehaviorHeal::SetHealRearmTime( float flValue )
{
}

//-----------------------------------------------------------------------------
void CAI_BehaviorHeal::SetHealAmount( float flValue )
{
}

//-----------------------------------------------------------------------------
void CAI_BehaviorHeal::OnKilled( void )
{
}

//-----------------------------------------------------------------------------
void CAI_BehaviorHeal::SetHealthThreshold( float flValue )
{
}

//-----------------------------------------------------------------------------
void CAI_BehaviorHeal::IsAvailableToHeal( void )
{
}

//-----------------------------------------------------------------------------
void CAI_BehaviorHeal::SetMaxHealDistance( float flValue )
{
}

AI_BEGIN_CUSTOM_SCHEDULE_PROVIDER( CAI_BehaviorHeal )

	DECLARE_ACTIVITY( ACT_HEAL )
	DECLARE_ANIMEVENT( AE_HEAL )
	DECLARE_ANIMEVENT( AE_CITIZEN_HEAL )
	DECLARE_CONDITION( COND_HEAL )
	DECLARE_TASK( TASK_HEAL_GET_PATH_TO_TARGET )
	DECLARE_TASK( TASK_HEAL )

	DEFINE_SCHEDULE
	(
		SCHED_HEAL,

		"\tTasks\t\tTASK_HEAL_GET_PATH_TO_TARGET\t\t0\t\tTASK_SPEAK_SENTENCE\t\t\t\t\t1\t\tTASK_MOVE_TO_TARGET_RANGE\t\t\t50\t\tTASK_STOP_MOVING\t\t\t\t\t0\t\tTASK_FACE_IDEAL\t\t\t\t\t\t0\t\tTASK_HEAL\t\t\t\t\t\t\t0\tInterrupts\t\tCOND_LIGHT_DAMAGE\t\tCOND_HEAVY_DAMAGE\t\tCOND_HEAR_MOVE_AWAY\t\tCOND_HEAR_DANGER"
	)

AI_END_CUSTOM_SCHEDULE_PROVIDER()

BEGIN_DATADESC( CAI_BehaviorHeal )
	DEFINE_FIELD( m_flNextHealTime, FIELD_TIME ),
	DEFINE_FIELD( m_flHealRearmTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_flAmount, FIELD_FLOAT ),
	DEFINE_FIELD( m_flHealthThreshold, FIELD_FLOAT ),
	DEFINE_FIELD( m_flMaxHealDistance, FIELD_FLOAT ),
END_DATADESC()
