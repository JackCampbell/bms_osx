//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Teleport destination that is networked to clients.
//
//=============================================================================//

#include "cbase.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifdef CLIENT_DLL
#define CNetworkedPointEntity C_NetworkedPointEntity
#endif

class CNetworkedPointEntity : public CBaseEntity
{
public:
	DECLARE_CLASS( CNetworkedPointEntity, CBaseEntity );
	DECLARE_NETWORKCLASS();

#ifndef CLIENT_DLL
	virtual void Spawn( void )
	{
		SetSolid( SOLID_NONE );
	}

	virtual int ObjectCaps( void ) { return BaseClass::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }

	virtual bool KeyValue( const char *szKeyName, const char *szValue )
	{
		if ( FStrEq( szKeyName, "mins" ) || FStrEq( szKeyName, "maxs" ) )
		{
			Warning("Warning! Can't specify mins/maxs for point entities! (%s)\n", GetClassname() );
			return true;
		}

		return BaseClass::KeyValue( szKeyName, szValue );
	}

	virtual int UpdateTransmitState( void )
	{
		return SetTransmitState( FL_EDICT_ALWAYS );
	}
#endif
};

IMPLEMENT_NETWORKCLASS_ALIASED( NetworkedPointEntity, DT_NetworkedPointEntity )

BEGIN_NETWORK_TABLE( CNetworkedPointEntity, DT_NetworkedPointEntity )
END_NETWORK_TABLE()

LINK_ENTITY_TO_CLASS( info_teleport_destination, CNetworkedPointEntity );
