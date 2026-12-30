//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: entity_player_base: the base that players defend in co-op survival. Hostile NPCs and bots see it
//			as a player.
//
//=============================================================================//

#include "cbase.h"
#ifndef CLIENT_DLL
#include "entity_player_base.h"
#endif
#ifdef CLIENT_DLL
#include "entity_player_base.h"
#endif
// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"
#ifndef CLIENT_DLL
#define ENTITY_PLAYER_BASE_MODEL	"models/props_am/am_ams_bottom_base.mdl"

IMPLEMENT_AUTO_LIST( IPlayerBaseAutoList );

LINK_ENTITY_TO_CLASS( entity_player_base, CEntityPlayerBase );

IMPLEMENT_SERVERCLASS_ST( CEntityPlayerBase, DT_EntityPlayerBase )
END_SEND_TABLE()

Class_T CEntityPlayerBase::Classify( void )
{
	return CLASS_PLAYER;
}

void CEntityPlayerBase::Precache( void )
{
	PrecacheModel( ENTITY_PLAYER_BASE_MODEL );
}

int CEntityPlayerBase::UpdateTransmitState( void )
{
	return SetTransmitState( FL_EDICT_ALWAYS );
}

void CEntityPlayerBase::Spawn( void )
{
	PrecacheModel( ENTITY_PLAYER_BASE_MODEL );
#ifdef _MSC_VER
	BaseClass::SetModel( ENTITY_PLAYER_BASE_MODEL );
#else
	SetModel( ENTITY_PLAYER_BASE_MODEL );
#endif
#line 45
	SetModelScale( 0.5f );

	SetSolid( SOLID_BBOX );
	AddSolidFlags( FSOLID_NOT_STANDABLE );
	SetMoveType( MOVETYPE_NONE );
	SetCollisionGroup( COLLISION_GROUP_NPC );
	// Practically endless, and no code checks whether the base was destroyed.
	m_iHealth = 9999999;

	BaseClass::Spawn();

	CollisionProp()->SetSurroundingBoundsType( USE_ROTATION_EXPANDED_SEQUENCE_BOUNDS );
#ifdef _MSC_VER
	BaseClass::UpdateLastKnownArea();
#else
	UpdateLastKnownArea();
#endif
#line 57
}
#endif // !CLIENT_DLL

#ifdef CLIENT_DLL
IMPLEMENT_AUTO_LIST( IPlayerBaseAutoList );

IMPLEMENT_CLIENTCLASS( C_EntityPlayerBase, DT_EntityPlayerBase, CEntityPlayerBase )
BEGIN_RECV_TABLE( C_EntityPlayerBase, DT_EntityPlayerBase )
END_RECV_TABLE()
#endif // CLIENT_DLL
