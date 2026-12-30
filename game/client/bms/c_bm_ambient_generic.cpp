//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client side of ambient_generic, meant to stop the sound when disabled. Not in use: the server's
//			ambient_generic has no network table, so this never gets any data.
//
//=============================================================================//

#include "cbase.h"
#include "engine/IEngineSound.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class C_BMS_AmbientGeneric : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_BMS_AmbientGeneric, C_BaseEntity );
	DECLARE_CLIENTCLASS();

	C_BMS_AmbientGeneric();

	static const char *UpdateTypeToString( DataUpdateType_t updateType );
	void DebugPrint();

	virtual void PostDataUpdate( DataUpdateType_t updateType );

private:
	char	m_iszSound[256];
	int		m_nSoundSourceEntIndex;
	bool	m_bEnabled;
};

IMPLEMENT_CLIENTCLASS_DT( C_BMS_AmbientGeneric, DT_BMS_AmbientGeneric, CBMS_AmbientGeneric )
	RecvPropString( RECVINFO_STRING( m_iszSound ) ),
	RecvPropInt( RECVINFO( m_nSoundSourceEntIndex ) ),
	RecvPropBool( RECVINFO( m_bEnabled ) ),
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS( ambient_generic, C_BMS_AmbientGeneric );

C_BMS_AmbientGeneric::C_BMS_AmbientGeneric()
{
	m_bEnabled = true;
}

const char *C_BMS_AmbientGeneric::UpdateTypeToString( DataUpdateType_t updateType )
{
	switch ( updateType )
	{
	case DATA_UPDATE_CREATED:
		return "DATA_UPDATE_CREATED";
	case DATA_UPDATE_DATATABLE_CHANGED:
		return "DATA_UPDATE_DATATABLE_CHANGED";
	}

	return "UNKNOWN";
}

void C_BMS_AmbientGeneric::DebugPrint()
{
	ConColorMsg( 0, Color( 153, 255, 153, 255 ), "[C_BMS_AmbientGeneric]: %d\n", entindex() );
	ConColorMsg( 0, Color( 153, 255, 153, 255 ), "\tEnabled: %s\n", m_bEnabled ? "Yes." : "No." );
	ConColorMsg( 0, Color( 153, 255, 153, 255 ), "\tSound: %s\n", m_iszSound );
}

void C_BMS_AmbientGeneric::PostDataUpdate( DataUpdateType_t updateType )
{
	BaseClass::PostDataUpdate( updateType );

	if ( !m_bEnabled )
	{
		enginesound->StopSound( m_nSoundSourceEntIndex, CHAN_STATIC, m_iszSound );
	}
}
