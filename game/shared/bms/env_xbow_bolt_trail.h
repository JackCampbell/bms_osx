//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Smoke line of the scoped multiplayer crossbow shot. Effect only, the shot itself is in
//			weapon_crossbow.cpp.
//
//=============================================================================//

#ifndef ENV_XBOW_BOLT_TRAIL_H
#define ENV_XBOW_BOLT_TRAIL_H
#ifdef _WIN32
#pragma once
#endif

#ifdef CLIENT_DLL

#define CEnvCrossbowTracerEffect C_EnvCrossbowTracerEffect

class C_EnvCrossbowTracerEffect : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_EnvCrossbowTracerEffect, C_BaseEntity );
	DECLARE_CLIENTCLASS();

	C_EnvCrossbowTracerEffect();
	virtual ~C_EnvCrossbowTracerEffect() {}

	virtual int		UpdateTransmitState( void ) { return 0; }
	virtual void	Spawn( void );
	virtual void	Think( void ) { BaseClass::Think(); }
	virtual void	ClientThink( void );

	void			InitTracer( const Vector &vecStart, const Vector &vecEnd );

private:
	CNetworkVar( Vector, m_vStart );
	CNetworkVar( Vector, m_vEnd );
	CNetworkVar( Vector, m_vWindDir );
	CNetworkVar( float, m_flStartTime );
};

#else

class CEnvCrossbowTracerEffect : public CBaseEntity
{
public:
	DECLARE_CLASS( CEnvCrossbowTracerEffect, CBaseEntity );
	DECLARE_SERVERCLASS();

	CEnvCrossbowTracerEffect();
	virtual ~CEnvCrossbowTracerEffect() {}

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

#endif // CLIENT_DLL

#endif // ENV_XBOW_BOLT_TRAIL_H
