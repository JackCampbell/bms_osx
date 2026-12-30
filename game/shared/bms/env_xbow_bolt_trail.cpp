//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Smoke line of the scoped multiplayer crossbow shot. It fades out and drifts sideways.
//
//=============================================================================//

#include "cbase.h"
#line 9
#include "env_xbow_bolt_trail.h"
#line 11
// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"
#line 14
// Seconds. The server also removes the entity after this time.
static ConVar bm_crossbow_tracer_fade_duration( "bm_crossbow_tracer_fade_duration", "0.66", FCVAR_REPLICATED );
#ifdef CLIENT_DLL
// Sideways drift, units per second
static ConVar bm_crossbow_tracer_wind_scalar( "bm_crossbow_tracer_wind_scalar", "1.5", 0 );
// No effect: ClientThink() uses the end width for both ends
static ConVar bm_crossbow_tracer_start_width( "bm_crossbow_tracer_start_width", "0.75", 0 );
static ConVar bm_crossbow_tracer_end_width( "bm_crossbow_tracer_end_width", "2.0", 0 );
// Out of 255
static ConVar bm_crossbow_tracer_alpha( "bm_crossbow_tracer_alpha", "40", 0 );

IMPLEMENT_CLIENTCLASS( C_EnvCrossbowTracerEffect, DT_EnvCrossbowTracerEffect, CEnvCrossbowTracerEffect )

LINK_ENTITY_TO_CLASS( blackmesa_crossbow_tracer, C_EnvCrossbowTracerEffect );

BEGIN_RECV_TABLE( C_EnvCrossbowTracerEffect, DT_EnvCrossbowTracerEffect )
	RecvPropVector( RECVINFO( m_vEnd ) ),
	RecvPropVector( RECVINFO( m_vStart ) ),
	RecvPropVector( RECVINFO( m_vWindDir ) ),
	RecvPropFloat( RECVINFO( m_flStartTime ) ),
END_RECV_TABLE()
#else
#line 15

IMPLEMENT_SERVERCLASS( CEnvCrossbowTracerEffect, DT_EnvCrossbowTracerEffect );

LINK_ENTITY_TO_CLASS( blackmesa_crossbow_tracer, CEnvCrossbowTracerEffect );

BEGIN_SEND_TABLE( CEnvCrossbowTracerEffect, DT_EnvCrossbowTracerEffect )
	SendPropVector( SENDINFO( m_vEnd ) ),
	SendPropVector( SENDINFO( m_vStart ) ),
	SendPropVector( SENDINFO( m_vWindDir ) ),
	SendPropFloat( SENDINFO( m_flStartTime ) ),
END_SEND_TABLE()

void CEnvCrossbowTracerEffect::ClientThink( void )
{
}

int CEnvCrossbowTracerEffect::UpdateTransmitState( void )
{
	return SetTransmitState( FL_EDICT_ALWAYS );
}

void CEnvCrossbowTracerEffect::Spawn( void )
{
	SetNextThink( gpGlobals->curtime );

	BaseClass::Spawn();
}

void CEnvCrossbowTracerEffect::Think( void )
{
	BaseClass::Think();

	if ( m_bFirstThink )
	{
		SetNextThink( gpGlobals->curtime + bm_crossbow_tracer_fade_duration.GetFloat() );
		m_bFirstThink = false;
	}
	else
	{
		UTIL_Remove( this );
	}
}

#endif // !CLIENT_DLL
#line 58
CEnvCrossbowTracerEffect::CEnvCrossbowTracerEffect()
{
	m_vStart.GetForModify().Init();
	m_vEnd.GetForModify().Init();
	m_vWindDir.GetForModify().Init();
	m_flStartTime = 0.0f;
#ifndef CLIENT_DLL
#line 64
	m_bFirstThink = true;
#endif
#line 65
}

void CEnvCrossbowTracerEffect::InitTracer( const Vector &vecStart, const Vector &vecEnd )
{
	m_vStart = vecStart;
	m_vEnd = vecEnd;
	m_flStartTime = gpGlobals->curtime;

	Vector vecWindDir = vecEnd - vecStart;
	VectorYawRotate( vecWindDir, 90.0f, vecWindDir );

	m_vWindDir = vecWindDir.Normalized();
}

#ifdef CLIENT_DLL

void TE_BeamPoints( IRecipientFilter& filter, float delay,
	const Vector* start, const Vector* end, int modelindex, int haloindex, int startframe, int framerate,
	float life, float width, float endWidth, int fadeLength, float amplitude,
	int r, int g, int b, int a, int speed );

void C_EnvCrossbowTracerEffect::ClientThink( void )
{
	C_RecipientFilter filter;
	filter.MakeReliable();
	filter.AddAllPlayers();
	filter.SetIgnorePredictionCull( true );

	int nModelIndex = modelinfo->GetModelIndex( "sprites/bolttrail.vmt" );
	if ( nModelIndex > -1 )
	{
		float flWidth = bm_crossbow_tracer_end_width.GetFloat();
		float flEndWidth = bm_crossbow_tracer_end_width.GetFloat();
		float flLife = gpGlobals->frametime;

		float flFade = clamp( ( gpGlobals->curtime - m_flStartTime ) / bm_crossbow_tracer_fade_duration.GetFloat(), 0.0f, 1.0f );
		int nAlpha = (int)( bm_crossbow_tracer_alpha.GetFloat() * ( 1.0f - flFade ) );

		float flElapsed = gpGlobals->curtime - m_flStartTime;
		Vector vecWind = m_vWindDir.Get() * flElapsed * bm_crossbow_tracer_wind_scalar.GetFloat();
		Vector vecStart = m_vStart.Get() + vecWind;
		Vector vecEnd = m_vEnd.Get() + vecWind;

		if ( nAlpha > 0 )
		{
			TE_BeamPoints( filter, 0.0f, &vecStart, &vecEnd, nModelIndex, 0, 0, 10, flLife, flWidth, flEndWidth, flLife, 0, 255, 255, 255, nAlpha, 10 );
		}
	}

	SetNextClientThink( gpGlobals->curtime + gpGlobals->frametime );
	BaseClass::ClientThink();
}

void C_EnvCrossbowTracerEffect::Spawn( void )
{
	SetNextClientThink( gpGlobals->curtime );

	BaseClass::Spawn();
}

#endif // CLIENT_DLL
