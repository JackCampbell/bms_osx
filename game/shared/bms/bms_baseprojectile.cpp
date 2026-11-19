//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Base class of the flying, non-physics Black Mesa projectiles
//
//=============================================================================//

#include "cbase.h"
#include "bms_basedetenator.h"
#include "hl2_shareddefs.h"

#ifndef CLIENT_DLL
extern void SendProxy_Angles( const SendProp *pProp, const void *pStruct, const void *pData, DVariant *pOut, int iElement, int objectID );
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifndef CLIENT_DLL

BEGIN_DATADESC( CBlackMesaBaseProjectile )
	DEFINE_FIELD( m_vInitialVelocity, FIELD_VECTOR ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CBlackMesaBaseProjectile, DT_BlackMesaBaseProjectile )
	SendPropExclude( "DT_BaseEntity", "m_vecOrigin" ),
	SendPropExclude( "DT_BaseEntity", "m_angRotation" ),
	SendPropVector( SENDINFO( m_vecOrigin ), -1, SPROP_CHANGES_OFTEN|SPROP_COORD_MP_INTEGRAL, 0.0f, HIGH_DEFAULT, SendProxy_Origin ),
	SendPropQAngles( SENDINFO( m_angRotation ), 6, SPROP_CHANGES_OFTEN, SendProxy_Angles ),
	SendPropVector( SENDINFO( m_vInitialVelocity ), 12, 0, -2000.0f, 2000.0f ),
END_SEND_TABLE()

CBlackMesaBaseProjectile::~CBlackMesaBaseProjectile()
{
}

unsigned int CBlackMesaBaseProjectile::PhysicsSolidMaskForEntity( void ) const
{
	return BaseClass::PhysicsSolidMaskForEntity() | CONTENTS_HITBOX;
}

void CBlackMesaBaseProjectile::Spawn( void )
{
	Precache();

	SetSolid( SOLID_BBOX );
	SetMoveType( MOVETYPE_FLY, MOVECOLLIDE_FLY_CUSTOM );
	AddEFlags( EFL_NO_WATER_VELOCITY_CHANGE );
	AddEffects( EF_NOSHADOW );
	SetCollisionGroup( BMSCOLLISION_GROUP_PROJECTILE );
	UTIL_SetSize( this, -Vector( 0, 0, 0 ), Vector( 0, 0, 0 ) );
	m_takedamage = DAMAGE_NO;
	SetGravity( 0.0f );
	AddFlag( FL_GRENADE );
}

CBlackMesaBaseProjectile::CBlackMesaBaseProjectile()
{
	m_vInitialVelocity.Init();
}

void CBlackMesaBaseProjectile::Precache( void )
{
	BaseClass::Precache();
}

void CBlackMesaBaseProjectile::Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower )
{
	BaseClass::Init( vecVelocity, vecAngVelocity, pThrower );

	m_vInitialVelocity = vecVelocity;
}

#endif // !CLIENT_DLL
