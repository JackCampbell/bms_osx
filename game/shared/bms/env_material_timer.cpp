//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: env_material_timer: a countdown of "length" seconds, shown on screens in the world by the
//			MaterialCountdown material proxy. The proxy uses the first timer in the map, so one per map.
//
//=============================================================================//

#include "cbase.h"
#ifdef CLIENT_DLL
#include "c_material_countdown.h"
#endif
#line 8

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifndef CLIENT_DLL

class CMaterialCountdown : public CBaseEntity
{
public:
	DECLARE_CLASS( CMaterialCountdown, CBaseEntity );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CMaterialCountdown();
	virtual ~CMaterialCountdown();

	virtual int		UpdateTransmitState( void );
	virtual void	Spawn( void );

	void			InputStart( inputdata_t &inputdata );
	void			InputStop( inputdata_t &inputdata );
	void			CountdownFinish( void );

private:
	COutputEvent	m_OnStart;
	COutputEvent	m_OnStop;
	COutputEvent	m_OnFinish;

	CNetworkVar( bool, m_bActive );
	CNetworkVar( bool, m_bStarted );
	CNetworkVar( float, m_flEndTime );
	CNetworkVar( float, m_fLength );
};

IMPLEMENT_SERVERCLASS_ST( CMaterialCountdown, DT_MaterialCountdown )
	SendPropFloat( SENDINFO( m_flEndTime ), 0, SPROP_NOSCALE ),
	SendPropFloat( SENDINFO( m_fLength ), 0, SPROP_NOSCALE ),
	SendPropBool( SENDINFO( m_bActive ) ),
	SendPropBool( SENDINFO( m_bStarted ) ),
END_SEND_TABLE()

BEGIN_DATADESC( CMaterialCountdown )
	DEFINE_FIELD( m_bStarted, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flEndTime, FIELD_TIME ),
	DEFINE_KEYFIELD( m_fLength, FIELD_FLOAT, "length" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "start", InputStart ),
	DEFINE_INPUTFUNC( FIELD_VOID, "stop", InputStop ),
	DEFINE_FUNCTION( CountdownFinish ),
	DEFINE_OUTPUT( m_OnStart, "OnStart" ),
	DEFINE_OUTPUT( m_OnStop, "OnStop" ),
	DEFINE_OUTPUT( m_OnFinish, "OnFinish" ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( material_timer, CMaterialCountdown );
LINK_ENTITY_TO_CLASS( env_material_timer, CMaterialCountdown );

CMaterialCountdown::~CMaterialCountdown()
{
}

int CMaterialCountdown::UpdateTransmitState( void )
{
	return SetTransmitState( FL_EDICT_ALWAYS );
}

void CMaterialCountdown::Spawn( void )
{
	m_flEndTime = m_fLength;

	BaseClass::Spawn();
}

void CMaterialCountdown::InputStart( inputdata_t &inputdata )
{
	if ( m_bStarted )
		return;

	m_OnStart.FireOutput( this, this );

	m_bStarted = true;
	m_bActive = true;
	m_flEndTime = gpGlobals->curtime + m_fLength;

	SetThink( &CMaterialCountdown::CountdownFinish );
	SetNextThink( m_flEndTime );
}

void CMaterialCountdown::CountdownFinish( void )
{
	m_OnFinish.FireOutput( this, this );

	// OnStop also fires after OnFinish.
	inputdata_t empty;
	InputStop( empty );
}

void CMaterialCountdown::InputStop( inputdata_t &inputdata )
{
	if ( !m_bStarted )
		return;

	m_OnStop.FireOutput( this, this );

	m_bStarted = false;
	m_flEndTime = 0.0f;

	SetThink( NULL );
}

CMaterialCountdown::CMaterialCountdown()
{
}

#endif // !CLIENT_DLL

#ifdef CLIENT_DLL

static CUtlVector< C_MaterialCountdown * > s_MaterialCountdowns;

IMPLEMENT_CLIENTCLASS( C_MaterialCountdown, DT_MaterialCountdown, CMaterialCountdown )

BEGIN_RECV_TABLE( C_MaterialCountdown, DT_MaterialCountdown )
	RecvPropFloat( RECVINFO( m_flEndTime ) ),
	RecvPropFloat( RECVINFO( m_fLength ) ),
	RecvPropBool( RECVINFO( m_bActive ) ),
	RecvPropBool( RECVINFO( m_bStarted ) ),
END_RECV_TABLE()

#define CMaterialCountdown C_MaterialCountdown

BEGIN_DATADESC( CMaterialCountdown )
END_DATADESC()
#undef CMaterialCountdown

C_MaterialCountdown::~C_MaterialCountdown()
{
	s_MaterialCountdowns.FindAndRemove( this );
}

C_MaterialCountdown *GetMaterialCountdown()
{
#ifdef _MSC_VER
	if ( s_MaterialCountdowns.Count() <= 0 )
		return NULL;

	return s_MaterialCountdowns[0];
#else
	if ( s_MaterialCountdowns.Count() > 0 )
		return s_MaterialCountdowns[0];

	return NULL;
#endif
}

C_MaterialCountdown::C_MaterialCountdown()
{
	s_MaterialCountdowns.AddToTail( this );
}

#endif // CLIENT_DLL
