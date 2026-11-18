//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Point entity that stops every sound when activated
//
//=============================================================================//

#include "cbase.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CStopAllSounds : public CPointEntity
{
public:
	DECLARE_CLASS( CStopAllSounds, CPointEntity );
	DECLARE_DATADESC();

	void InputActivate( inputdata_t &inputdata )
	{
		ConCommand *pStopSound = cvar->FindCommand( "stopsound" );
		if ( pStopSound )
		{
			CCommand args;
			pStopSound->Dispatch( args );
		}
	}
};

LINK_ENTITY_TO_CLASS( info_stopallsounds, CStopAllSounds );

BEGIN_DATADESC( CStopAllSounds )
	DEFINE_INPUTFUNC( FIELD_VOID, "activate", InputActivate ),
END_DATADESC()
