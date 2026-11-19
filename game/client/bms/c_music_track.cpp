//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client side of the music track entity.
//
//=============================================================================//

#include "cbase.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class C_MusicTrack : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_MusicTrack, C_BaseEntity );
	DECLARE_DATADESC();
	DECLARE_CLIENTCLASS();
};

BEGIN_DATADESC( C_MusicTrack )
END_DATADESC()

IMPLEMENT_CLIENTCLASS_DT( C_MusicTrack, DT_MusicTrack, CMusicTrack )
END_RECV_TABLE()
