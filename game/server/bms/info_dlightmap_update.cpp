//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: info_dlightmap_update: inputs "enable" and "disable" switch lightmap updates on and off by
//			setting r_dynamic and r_dynamiclighting. While off, switchable and flickering baked lights
//			keep the lightmaps they have and dynamic lights do not light the map.
//			No keyvalues: it always starts enabled, and removing it switches the updates on again.
//			The variables are set in the server's process, so remote clients are not affected.
//
//=============================================================================//

#include "cbase.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CDLightmap_Update : public CPointEntity
{
public:
	DECLARE_CLASS( CDLightmap_Update, CPointEntity );
	DECLARE_DATADESC();

	CDLightmap_Update()
	{
		m_bEnabled = true;
	}

	~CDLightmap_Update()
	{
		SetDynamicLightmaps( true );
	}

	virtual void Activate()
	{
		BaseClass::Activate();

		if ( m_bEnabled )
		{
			m_bEnabled = true;
			SetDynamicLightmaps( true );
		}
		else
		{
			m_bEnabled = false;
			SetDynamicLightmaps( false );
		}
	}

	void InputEnable( inputdata_t &inputdata )
	{
		m_bEnabled = true;
		SetDynamicLightmaps( true );
	}

	void InputDisable( inputdata_t &inputdata )
	{
		m_bEnabled = false;
		SetDynamicLightmaps( false );
	}

private:
	void SetDynamicLightmaps( bool bEnable )
	{
		ConVarRef r_dynamic( "r_dynamic" );
		if ( r_dynamic.IsValid() )
		{
			r_dynamic.SetValue( bEnable );
		}

		ConVarRef r_dynamiclighting( "r_dynamiclighting" );
		if ( r_dynamiclighting.IsValid() )
		{
			r_dynamiclighting.SetValue( bEnable );
		}
	}

	bool m_bEnabled;
};

LINK_ENTITY_TO_CLASS( info_dlightmap_update, CDLightmap_Update );

BEGIN_DATADESC( CDLightmap_Update )
	DEFINE_INPUTFUNC( FIELD_VOID, "enable", InputEnable ),
	DEFINE_INPUTFUNC( FIELD_VOID, "disable", InputDisable ),
	DEFINE_FIELD( m_bEnabled, FIELD_BOOLEAN ),
END_DATADESC()
