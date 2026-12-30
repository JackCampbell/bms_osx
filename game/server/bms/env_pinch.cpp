//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: env_pinch: a spot in the world that bends the view behind it and grows from "startsize" to
//			"endsize" over "timer" seconds, then fires OnFinish. Drawn by the client (c_env_pinch.cpp).
//
//=============================================================================//

#include "cbase.h"
#include "eventqueue.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define SF_PINCH_REMOVE_ON_FINISH	0x10000

class CEnv_Pinch : public CBaseEntity
{
public:
	DECLARE_CLASS( CEnv_Pinch, CBaseEntity );
	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();

	CEnv_Pinch()
	{
		m_flTimer = 1.8f;
		m_flStartSize = 10.0f;
		m_flEndSize = 30.0f;
	}

	virtual void Spawn()
	{
		AddEFlags( EFL_FORCE_CHECK_TRANSMIT );
		AddEffects( EF_NOSHADOW | EF_NORECEIVESHADOW );
		SetMoveType( MOVETYPE_NONE );
		SetSolid( SOLID_NONE );
		UTIL_SetSize( this, Vector( -8, -8, 8 ), Vector( 8, 8, 8 ) );
	}

	void InputStart( inputdata_t &inputdata )
	{
		EntityMessageBegin( this, true );
			WRITE_BYTE( 1 );
			WRITE_FLOAT( m_flTimer );
			WRITE_FLOAT( m_flStartSize );
			WRITE_FLOAT( m_flEndSize );
		MessageEnd();

		g_EventQueue.CancelEventOn( this, "finish" );
		g_EventQueue.AddEvent( this, "finish", m_flTimer, this, this );
	}

	// Cancels OnFinish. The client keeps the distortion on screen, so kill the entity to make it go away.
	void InputStop( inputdata_t &inputdata )
	{
		EntityMessageBegin( this, true );
			WRITE_BYTE( 0 );
		MessageEnd();

		g_EventQueue.CancelEventOn( this, "finish" );
	}

	void InputFinish( inputdata_t &inputdata )
	{
		m_OnFinish.FireOutput( this, this );

		if ( HasSpawnFlags( SF_PINCH_REMOVE_ON_FINISH ) )
		{
			InputKill( inputdata );
		}
	}

private:
	COutputEvent m_OnFinish;
	float m_flTimer;
	float m_flStartSize;
	float m_flEndSize;
};

BEGIN_DATADESC( CEnv_Pinch )
	DEFINE_KEYFIELD( m_flTimer, FIELD_FLOAT, "timer" ),
	DEFINE_KEYFIELD( m_flStartSize, FIELD_FLOAT, "startsize" ),
	DEFINE_KEYFIELD( m_flEndSize, FIELD_FLOAT, "endsize" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "finish", InputFinish ),
	DEFINE_INPUTFUNC( FIELD_VOID, "start", InputStart ),
	DEFINE_INPUTFUNC( FIELD_VOID, "stop", InputStop ),
	DEFINE_OUTPUT( m_OnFinish, "OnFinish" ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CEnv_Pinch, DT_Env_Pinch )
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( env_pinch, CEnv_Pinch );
