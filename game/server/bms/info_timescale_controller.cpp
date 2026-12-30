//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Lets maps change host_timescale (SetTimescale, 1 = normal speed) and put it back
//			(RestoreTimescale). Trap: a second SetTimescale before the restore remembers the already changed
//			speed as the one to go back to.
//
//=============================================================================//

#include "cbase.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CInfoTimescaleController : public CPointEntity
{
public:
	DECLARE_CLASS( CInfoTimescaleController, CPointEntity );
	DECLARE_DATADESC();

	CInfoTimescaleController()
	{
		m_bActive = false;
		m_pHostTimescale = NULL;
		m_flPreviousTimescale = 1.0f;
		m_flActiveTimescale = 1.0f;
	}

	virtual void Activate()
	{
		BaseClass::Activate();

		m_pHostTimescale = g_pCVar->FindVar( "host_timescale" );

		// Nothing ever sets m_bActive, so loading a save made during slow motion does not bring the slow motion back.
		if ( m_bActive )
		{
			inputdata_t inputdata;
			if ( m_flActiveTimescale > 0.0f )
			{
				inputdata.value.SetFloat( m_flActiveTimescale );
			}
			else
			{
				inputdata.value.SetFloat( 1.0f );
			}
			InputSetTimescale( inputdata );
		}
	}

	void InputSetTimescale( inputdata_t &inputdata )
	{
		float flTimescale = inputdata.value.Float();
		if ( flTimescale > 0.0f )
		{
			m_flPreviousTimescale = m_pHostTimescale->GetFloat();
			m_pHostTimescale->SetValue( flTimescale );
		}
		else
		{
			Warning( "info_timescale_controller attempting to use bad timescale: %f\n", flTimescale );
		}
	}

	void InputRestoreTimescale( inputdata_t &inputdata );

private:
	float m_flPreviousTimescale;
	float m_flActiveTimescale;
	bool m_bActive;
	ConVar *m_pHostTimescale;
};

BEGIN_DATADESC( CInfoTimescaleController )
	DEFINE_FIELD( m_bActive, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flPreviousTimescale, FIELD_FLOAT ),
	DEFINE_FIELD( m_flActiveTimescale, FIELD_FLOAT ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "SetTimescale", InputSetTimescale ),
	DEFINE_INPUTFUNC( FIELD_VOID, "RestoreTimescale", InputRestoreTimescale ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( info_timescale_controller, CInfoTimescaleController );

void CInfoTimescaleController::InputRestoreTimescale( inputdata_t &inputdata )
{
	m_pHostTimescale->SetValue( m_flPreviousTimescale );
}
