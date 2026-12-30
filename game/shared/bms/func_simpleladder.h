//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: func_simpleladder, a brush ladder that can be climbed from one side
//
//=============================================================================//

#ifndef FUNC_SIMPLELADDER_H
#define FUNC_SIMPLELADDER_H
#ifdef _WIN32
#pragma once
#endif

#ifndef CLIENT_DLL

class CFuncSimpleLadder : public CBaseEntity
{
public:
	DECLARE_CLASS( CFuncSimpleLadder, CBaseEntity );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CFuncSimpleLadder();
	virtual ~CFuncSimpleLadder();

	virtual void	Spawn( void );
	virtual void	Activate( void );
	virtual bool	KeyValue( const char *szKeyName, const char *szValue );
	virtual void	DrawDebugGeometryOverlays( void );
	virtual int		DrawDebugTextOverlays( void );

	const Vector	&GetClimbableNormal( void ) const { return m_climbableNormal.Get(); }

private:
	CNetworkVector( m_climbableNormal );
};

#else

#define CFuncSimpleLadder C_FuncSimpleLadder

class C_FuncSimpleLadder : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_FuncSimpleLadder, C_BaseEntity );
	DECLARE_CLIENTCLASS();
	DECLARE_DATADESC();

	C_FuncSimpleLadder();
	virtual ~C_FuncSimpleLadder();

	virtual void	Spawn( void );
	virtual void	Activate( void );
	virtual void	DrawDebugGeometryOverlays( void );
	virtual int		DrawDebugTextOverlays( void );
	virtual int		DrawModel( int flags );

	const Vector	&GetClimbableNormal( void ) const { return m_climbableNormal; }

private:
	Vector			m_climbableNormal;
};

#endif // !CLIENT_DLL

#endif // FUNC_SIMPLELADDER_H
