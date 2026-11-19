//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Crossbow hitscan tracer effect
//
//=============================================================================//

#ifndef ENV_XBOW_BOLT_TRAIL_H
#define ENV_XBOW_BOLT_TRAIL_H
#ifdef _WIN32
#pragma once
#endif

class CEnvCrossbowTracerEffect : public CBaseEntity
{
public:
	DECLARE_CLASS( CEnvCrossbowTracerEffect, CBaseEntity );
	DECLARE_SERVERCLASS();

	CEnvCrossbowTracerEffect();

	virtual int		UpdateTransmitState( void );
	virtual void	Spawn( void );
	virtual void	Think( void );
	virtual void	ClientThink( void );

	void			InitTracer( const Vector &vecStart, const Vector &vecEnd );

private:
	CNetworkVar( Vector, m_vStart );
	CNetworkVar( Vector, m_vEnd );
	CNetworkVar( Vector, m_vWindDir );
	CNetworkVar( float, m_flStartTime );
	bool			m_bFirstThink;
};

#endif // ENV_XBOW_BOLT_TRAIL_H
