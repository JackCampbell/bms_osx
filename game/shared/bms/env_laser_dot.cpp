//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Laser dot that rockets (RPG, TOW) home in on
//
//=============================================================================//

#include "cbase.h"
#include "env_laser_dot.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifndef CLIENT_DLL
BEGIN_DATADESC( CEnvLaserDot )
	DEFINE_FIELD( m_vecNormal, FIELD_VECTOR ),
	DEFINE_FIELD( m_hTargetEnt, FIELD_EHANDLE ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CEnvLaserDot, DT_EnvLaserDot )
END_SEND_TABLE()

IMPLEMENT_AUTO_LIST( iRocketTargetAutoList );

LINK_ENTITY_TO_CLASS( env_laser_dot, CEnvLaserDot );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEnvLaserDot::Precache( void )
{
	PrecacheModel( "sprites/redglow1.vmt" );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEnvLaserDot::Update( CBaseEntity *pTarget, const Vector &vecOrigin, const Vector &vecNormal )
{
	SetAbsOrigin( vecOrigin );
	m_vecNormal = vecNormal;
	m_hTargetEnt = pTarget;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CEnvLaserDot *CEnvLaserDot::Create( const Vector &origin, CBaseEntity *pOwner )
{
	CEnvLaserDot *pLaserDot = (CEnvLaserDot *)CBaseEntity::Create( "env_laser_dot", origin, vec3_angle );

	if ( pLaserDot == NULL )
		return NULL;

	pLaserDot->SetMoveType( MOVETYPE_NONE );
	pLaserDot->AddSolidFlags( FSOLID_NOT_SOLID );
	pLaserDot->AddEffects( EF_NOSHADOW );
	pLaserDot->SetOwnerEntity( pOwner );
	pLaserDot->AddEFlags( EFL_FORCE_CHECK_TRANSMIT );
	UTIL_SetSize( pLaserDot, -Vector( 4, 4, 4 ), Vector( 4, 4, 4 ) );

	return pLaserDot;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CEnvLaserDot::CEnvLaserDot()
{
	m_vecNormal.Init();
}
#endif // !CLIENT_DLL
