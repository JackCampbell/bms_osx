//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Crossbow hitscan tracer effect
//
//=============================================================================//

#include "cbase.h"
#ifndef CLIENT_DLL
#include "env_xbow_bolt_trail.h"
#endif
// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"
#ifndef CLIENT_DLL
static ConVar bm_crossbow_tracer_fade_duration( "bm_crossbow_tracer_fade_duration", "0.66", FCVAR_REPLICATED );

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

CEnvCrossbowTracerEffect::CEnvCrossbowTracerEffect()
{
	m_vStart.GetForModify().Init();
	m_vEnd.GetForModify().Init();
	m_vWindDir.GetForModify().Init();
	m_flStartTime = 0.0f;
	m_bFirstThink = true;
}

void CEnvCrossbowTracerEffect::InitTracer( const Vector &vecStart, const Vector &vecEnd )
{
	if ( m_vStart != vecStart )
		m_vStart.GetForModify() = vecStart;
	if ( m_vEnd != vecEnd )
		m_vEnd.GetForModify() = vecEnd;
	if ( m_flStartTime != gpGlobals->curtime )
		m_flStartTime = gpGlobals->curtime;

	Vector vecWindDir = vecEnd - vecStart;
	VectorYawRotate( vecWindDir, 90.0f, vecWindDir );

	Vector vecNormal = vecWindDir.Normalized();
	if ( m_vWindDir != vecNormal )
		m_vWindDir.GetForModify() = vecNormal;
}
#endif // !CLIENT_DLL
