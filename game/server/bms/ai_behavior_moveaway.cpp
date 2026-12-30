//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Steps aside when it hears a SOUND_MOVE_AWAY sound. Used by the scientists and guards (ai_basecolleague).
//
//=============================================================================//

#include "cbase.h"
#include "ai_behavior_moveaway.h"
#include "soundent.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

BEGIN_DATADESC( CAI_MoveAwayBehavior )
END_DATADESC()

//-----------------------------------------------------------------------------
int CAI_MoveAwayBehavior::SelectSchedule( void )
{
	return SCHED_MOVE_AWAY;
}

//-----------------------------------------------------------------------------
// Console command moveaway_test: makes such a sound where the player looks (512 units, half a second).
void MoveAwayTestCallback( const CCommand &args )
{
	CBasePlayer *pPlayer = UTIL_GetCommandClient();
	if ( !pPlayer )
		return;

	Vector vecForward;
	pPlayer->EyeVectors( &vecForward );

	trace_t tr;
	UTIL_TraceLine( pPlayer->EyePosition(), pPlayer->EyePosition() + vecForward * MAX_TRACE_LENGTH, MASK_NPCSOLID, pPlayer, COLLISION_GROUP_NONE, &tr );

	if ( tr.fraction != 1.0f )
	{
		CSoundEnt::InsertSound( SOUND_MOVE_AWAY, tr.endpos, 512, 0.5f, pPlayer );
	}
}

ConCommand moveaway_test( "moveaway_test", MoveAwayTestCallback, NULL, FCVAR_CHEAT );

//-----------------------------------------------------------------------------
bool CAI_MoveAwayBehavior::CanSelectSchedule( void )
{
	if ( !GetOuter()->IsInterruptable() )
		return false;

	return HasCondition( COND_HEAR_MOVE_AWAY );
}

//-----------------------------------------------------------------------------
void CAI_MoveAwayBehavior::BuildScheduleTestBitsNotActive( void )
{
	BuildSharedScheduleTest();
}

//-----------------------------------------------------------------------------
void CAI_MoveAwayBehavior::BuildScheduleTestBits( void )
{
	BuildSharedScheduleTest();
}

//-----------------------------------------------------------------------------
void CAI_MoveAwayBehavior::BuildSharedScheduleTest( void )
{
	// Only these schedules are interrupted by the sound.
	if ( IsCurSchedule( SCHED_HIDE_AND_RELOAD ) ||
		 IsCurSchedule( SCHED_RELOAD ) ||
		 IsCurSchedule( SCHED_STANDOFF ) ||
		 IsCurSchedule( SCHED_TAKE_COVER_FROM_ENEMY ) ||
		 IsCurSchedule( SCHED_COMBAT_FACE ) ||
		 IsCurSchedule( SCHED_ALERT_FACE ) ||
		 IsCurSchedule( SCHED_COMBAT_STAND ) ||
		 IsCurSchedule( SCHED_ALERT_FACE_BESTSOUND ) ||
		 IsCurSchedule( SCHED_ALERT_STAND ) ||
		 IsCurSchedule( SCHED_IDLE_STAND ) )
	{
		GetOuter()->SetCustomInterruptCondition( COND_HEAR_MOVE_AWAY );
	}
}
