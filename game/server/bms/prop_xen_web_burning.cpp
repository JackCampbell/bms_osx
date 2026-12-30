//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Gonarch web that burns away on the StartBurning input. Fire and damage don't start it.
//
//=============================================================================//

#include "cbase.h"
#include "props.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CPropWebBurnable : public CDynamicProp
{
public:
	DECLARE_CLASS( CPropWebBurnable, CDynamicProp );
	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();

	CPropWebBurnable()
	{
		m_fBurnFactor = 0.0f;
		m_fBurnTime = 2.0f;
		m_fBurnTimeToDie = 0.0f;
	}

	virtual void Spawn( void )
	{
		const char *pszModelName = STRING( GetModelName() );
		if ( !*pszModelName )
		{
			pszModelName = "models/props_xen/gonarch/burnableweb_01.mdl";
		}

		PrecacheModel( pszModelName );
		SetModelName( MAKE_STRING( pszModelName ) );

		m_fBurnFactor = 0.0f;
		m_fBurnTimeToDie = m_fBurnTime;

		BaseClass::Spawn();
	}

	virtual void PopulatePoseParameters( void )
	{
		BaseClass::PopulatePoseParameters();
		m_iBurnSequence = LookupSequence( "ACT_BURN" );
	}

	void InputStartBurning( inputdata_t &inputdata )
	{
		PropSetSequence( m_iBurnSequence );
		SetCycle( 0.0f );
		ResetSequenceInfo();

		SetThink( &CPropWebBurnable::ThinkBurn );
		SetNextThink( gpGlobals->curtime );
	}

	void ThinkBurn( void )
	{
		float flFrameTime = gpGlobals->frametime;
		m_fBurnTimeToDie -= flFrameTime;
		float flBurnFactor = 1.0f - m_fBurnTimeToDie / m_fBurnTime;
		if ( m_fBurnTimeToDie < -0.001f )
		{
			m_OnBurningComplete.FireOutput( this, this );
			SetThink( &CPropWebBurnable::ThinkDie );
			SetNextThink( gpGlobals->curtime + 0.1f );
			return;
		}

		SetNextThink( gpGlobals->curtime + flFrameTime );
		m_fBurnFactor = flBurnFactor;
		SetPlaybackRate( 1.0f );

		if ( !g_pGameRules->IsMultiplayer() )
		{
			StudioFrameAdvance();
			DispatchAnimEvents( this );
		}
	}

	void ThinkDie( void )
	{
		SetNextThink( TICK_NEVER_THINK );
		UTIL_Remove( this );
	}

private:
	int					m_iBurnSequence;
	CNetworkVar( float, m_fBurnFactor );
	float				m_fBurnTimeToDie;
	float				m_fBurnTime;
	COutputEvent		m_OnBurningComplete;
};

BEGIN_DATADESC( CPropWebBurnable )
	DEFINE_FIELD( m_fBurnFactor, FIELD_FLOAT ),
	DEFINE_FIELD( m_fBurnTimeToDie, FIELD_FLOAT ),
	// Seconds to burn away, 2 if not set. OnBurningComplete fires then and the web is removed 0.1 s later.
	DEFINE_KEYFIELD( m_fBurnTime, FIELD_FLOAT, "m_fBurnTime" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "StartBurning", InputStartBurning ),
	DEFINE_OUTPUT( m_OnBurningComplete, "OnBurningComplete" ),
	DEFINE_THINKFUNC( ThinkBurn ),
	DEFINE_THINKFUNC( ThinkDie ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CPropWebBurnable, DT_PropWebBurnable )
	SendPropFloat( SENDINFO( m_fBurnFactor ) ),
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( prop_web_burnable, CPropWebBurnable );
