//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Restores the physics convars a map may have changed on level start
//
//=============================================================================//

#include "cbase.h"
#include "igamesystem.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CGameSystemGravityResetter : public CAutoGameSystem
{
public:
	CGameSystemGravityResetter( char const *name );

	virtual void LevelInitPreEntity();
};

static CGameSystemGravityResetter g_gameSystemGravityResetter( "GameSystemGravityResetter" );

void CGameSystemGravityResetter::LevelInitPreEntity()
{
	ConVarRef sv_gravity( "sv_gravity" );
	ConVarRef sv_friction( "sv_friction" );
	ConVarRef sv_falldamagescale( "sv_falldamagescale" );

	sv_gravity.SetValue( sv_gravity.GetDefault() );
	sv_friction.SetValue( sv_friction.GetDefault() );
	sv_falldamagescale.SetValue( sv_falldamagescale.GetDefault() );
}

CGameSystemGravityResetter::CGameSystemGravityResetter( char const *name ) : CAutoGameSystem( name )
{
}
