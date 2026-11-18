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

	virtual Activity NPC_TranslateActivity( Activity a0 );
	virtual int SelectSchedule();
	virtual int TranslateSchedule( int a0 );
	virtual void StartTask( Task_t const* a0 );
	virtual bool IsActivityMovementPhased( Activity a0 );
	virtual bool MovementCost( int a0, Vector const& a1, Vector const& a2, int a3, int a4, float* a5 );
	virtual Activity TranslateActivity( Activity a0 );

	DEFINE_CUSTOM_AI;

protected:
	// members are the aviator template's; DEFINE_CUSTOM_AI's schedule loader ends the object (sizeof 0xe68)
};

#endif // AI_BASEFLYER_H
