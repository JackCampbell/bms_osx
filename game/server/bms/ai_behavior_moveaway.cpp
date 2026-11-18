//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"
#include "ai_behavior_moveaway.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
int CAI_MoveAwayBehavior::SelectSchedule( void )
{
	return BaseClass::SelectSchedule();
}

//-----------------------------------------------------------------------------
bool CAI_MoveAwayBehavior::CanSelectSchedule( void )
{
	return BaseClass::CanSelectSchedule();
}

//-----------------------------------------------------------------------------
void CAI_MoveAwayBehavior::BuildScheduleTestBitsNotActive( void )
{
}

//-----------------------------------------------------------------------------
void CAI_MoveAwayBehavior::BuildScheduleTestBits( void )
{
	BaseClass::BuildScheduleTestBits();
}

//-----------------------------------------------------------------------------
void CAI_MoveAwayBehavior::BuildSharedScheduleTest( void )
{
}

BEGIN_DATADESC( CAI_MoveAwayBehavior )
END_DATADESC()
