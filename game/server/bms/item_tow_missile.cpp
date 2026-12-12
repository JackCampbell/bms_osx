//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: TOW missile the player carries to a TOW launcher to reload it
//
//=============================================================================//

#include "cbase.h"
#include "props.h"
#include "hierarchy.h"
#include "physics_impact_damage.h"
#include "bms_basegrenade.h"
#include "hl2_shareddefs.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CItemTowMissile : public CPhysicsProp
{
public:
	DECLARE_CLASS( CItemTowMissile, CPhysicsProp );
	DECLARE_DATADESC();

	virtual void Spawn( void );
	void OnReloaded( void )
	{
		if ( IsOnFire() || IsDissolving() )
		{
			UTIL_Remove( GetEffectEntity() );
		}

		PhysCleanupFrictionSounds( this );
		VPhysicsDestroyObject();
		PhysicsRemoveTouchedList( this );
		PhysicsRemoveGroundList( this );
		DestroyAllDataObjects();
		AddEffects( EF_NODRAW );
		Teleport( &m_vOriginalSpawnOrigin, &m_vOriginalSpawnAngles, NULL );

		SetContextThink( NULL, 0, "PROP_CLEARFLAGS" );
		SetThink( &CItemTowMissile::TowRespawn );
		SetNextThink( gpGlobals->curtime + 1.0f );
	}

	virtual void Touch( CBaseEntity *pOther )
	{
		IPhysicsObject *pPhysics = VPhysicsGetObject();
		if ( !pPhysics )
			return;

#ifdef BMS_WIN32_SERVER
		bool bAccepted = false;
#endif
		if ( pPhysics->GetGameFlags() & FVPHYSICS_PLAYER_HELD )
		{
			CUtlVector< CBaseEntity * > list;
			GetAllInHierarchy( pOther, list );

			for ( int i = 0; i < list.Count(); i++ )
			{
				if ( list[i]->AcceptInput( "ReloadTOW", this, this, variant_t(), 0 ) )
				{
					OnReloaded();
#ifdef BMS_WIN32_SERVER
					bAccepted = true;
					break;
#else
					return;
#endif
				}
			}
		}

#ifdef BMS_WIN32_SERVER
		if ( !bAccepted )
			BaseClass::Touch( pOther );
#else
		BaseClass::Touch( pOther );
#endif
	}

	void TowRespawn( void );

private:
	Vector	m_vOriginalSpawnOrigin;
	Vector	m_vOriginalMins;
	Vector	m_vOriginalMaxs;
	QAngle	m_vOriginalSpawnAngles;
};

BEGIN_DATADESC( CItemTowMissile )
	DEFINE_FIELD( m_vOriginalSpawnOrigin, FIELD_POSITION_VECTOR ),
	DEFINE_FIELD( m_vOriginalSpawnAngles, FIELD_VECTOR ),
	DEFINE_FIELD( m_vOriginalMins, FIELD_VECTOR ),
	DEFINE_FIELD( m_vOriginalMaxs, FIELD_VECTOR ),
	DEFINE_THINKFUNC( TowRespawn ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( item_tow_missile, CItemTowMissile );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CItemTowMissile::Spawn( void )
{
	if ( NULL_STRING == GetModelName() )
	{
		SetModelName( AllocPooledString( "models/props_marines/tow_missile_projectile.mdl" ) );
	}

	BaseClass::Spawn();

	m_vOriginalSpawnOrigin = GetAbsOrigin();
	m_vOriginalSpawnAngles = GetAbsAngles();
	m_vOriginalMins = CollisionProp()->OBBMins();
	m_vOriginalMaxs = CollisionProp()->OBBMaxs();

	SetCollisionGroup( BMSCOLLISION_GROUP_PROJECTILE );
}

//-----------------------------------------------------------------------------
// Purpose: Come back once nothing blocks the spawn point
//-----------------------------------------------------------------------------
void CItemTowMissile::TowRespawn( void )
{
	CTraceFilterCollisionGrenades filter( this, this );
	trace_t tr;
	UTIL_TraceHull( m_vOriginalSpawnOrigin, m_vOriginalSpawnOrigin, m_vOriginalMins, m_vOriginalMaxs, MASK_SOLID, &filter, &tr );

	if ( tr.startsolid || tr.allsolid )
	{
		SetNextThink( gpGlobals->curtime + 1.0f );
		return;
	}

	RemoveEffects( EF_NODRAW );
	Spawn();
}
