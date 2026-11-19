//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Simple brush ladder with a climbable normal
//
//=============================================================================//

#include "cbase.h"

#ifndef CLIENT_DLL
#include "team.h"
#else
#include "func_simpleladder.h"
#include "model_types.h"
#endif
#line 12

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifndef CLIENT_DLL

extern ConVar sv_showladders;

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

private:
	CNetworkVector( m_climbableNormal );
};

IMPLEMENT_SERVERCLASS_ST( CFuncSimpleLadder, DT_FuncSimpleLadder )
	SendPropVector( SENDINFO( m_climbableNormal ), 8192 ),
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( func_simpleladder, CFuncSimpleLadder );
LINK_ENTITY_TO_CLASS( info_ladder, CFuncSimpleLadder );

BEGIN_DATADESC( CFuncSimpleLadder )
	DEFINE_FIELD( m_climbableNormal, FIELD_VECTOR ),
END_DATADESC()

CFuncSimpleLadder::~CFuncSimpleLadder()
{
}

void CFuncSimpleLadder::Spawn( void )
{
	SetClassname( "func_simpleladder" );
	Precache();
	SetSolid( SOLID_BSP );
	SetModel( STRING( GetModelName() ) );
}

void CFuncSimpleLadder::Activate( void )
{
	BaseClass::Activate();

	if ( sv_showladders.GetBool() )
	{
		m_debugOverlays |= OVERLAY_TEXT_BIT;
	}
}

void CFuncSimpleLadder::DrawDebugGeometryOverlays( void )
{
	BaseClass::DrawDebugGeometryOverlays();
}

int CFuncSimpleLadder::DrawDebugTextOverlays( void )
{
	int text_offset = BaseClass::DrawDebugTextOverlays();

	char tempstr[512];
	Q_snprintf( tempstr, sizeof( tempstr ), "Team: %s", GetGlobalTeam( GetTeamNumber() )->GetName() );
	EntityText( text_offset, tempstr, 0 );
	text_offset++;

	return text_offset;
}

bool CFuncSimpleLadder::KeyValue( const char *szKeyName, const char *szValue )
{
	if ( FStrEq( szKeyName, "normal.x" ) )
	{
		m_climbableNormal.GetForModify().x = atof( szValue );
	}
	else if ( FStrEq( szKeyName, "normal.y" ) )
	{
		m_climbableNormal.GetForModify().y = atof( szValue );
	}
	else if ( FStrEq( szKeyName, "normal.z" ) )
	{
		m_climbableNormal.GetForModify().z = atof( szValue );
	}

	return BaseClass::KeyValue( szKeyName, szValue );
}

CFuncSimpleLadder::CFuncSimpleLadder()
{
}

#else

extern ConVar sv_showladders;

IMPLEMENT_CLIENTCLASS( C_FuncSimpleLadder, DT_FuncSimpleLadder, CFuncSimpleLadder )
BEGIN_RECV_TABLE( C_FuncSimpleLadder, DT_FuncSimpleLadder )
	RecvPropVector( RECVINFO( m_climbableNormal ) ),
END_RECV_TABLE()

BEGIN_DATADESC( C_FuncSimpleLadder )
END_DATADESC()

C_FuncSimpleLadder::C_FuncSimpleLadder()
{
}

C_FuncSimpleLadder::~C_FuncSimpleLadder()
{
}

void C_FuncSimpleLadder::Spawn( void )
{
}

void C_FuncSimpleLadder::Activate( void )
{
	BaseClass::Activate();
}

void C_FuncSimpleLadder::DrawDebugGeometryOverlays( void )
{
}

int C_FuncSimpleLadder::DrawDebugTextOverlays( void )
{
	return 0;
}

int C_FuncSimpleLadder::DrawModel( int flags )
{
	if ( !sv_showladders.GetBool() )
		return 0;

	if ( ( flags & ( STUDIO_RENDER | STUDIO_SHADOWDEPTHTEXTURE ) ) == ( STUDIO_RENDER | STUDIO_SHADOWDEPTHTEXTURE ) )
		return 0;

	return BaseClass::DrawModel( flags );
}

#endif // !CLIENT_DLL
