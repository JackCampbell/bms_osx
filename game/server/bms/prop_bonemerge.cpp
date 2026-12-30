//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Props bone-merged onto characters (helmets, glasses, ...) that
//			fall off when their owner dies. Which character gets what is set in the
//			"bonemerge_data" blocks of the character manifest script.
//
//=============================================================================//

#include "cbase.h"
#include "hierarchy.h"
#include "physics_collisionevent.h"
#include "bms_shareddefs.h"
#include "tier1/callqueue.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CProp_BoneMerge : public CBaseAnimating
{
public:
	DECLARE_CLASS( CProp_BoneMerge, CBaseAnimating );
	DECLARE_DATADESC();

	virtual void Precache( void )
	{
		PrecacheModel( STRING( GetModelName() ) );
	}

	virtual void Spawn( void )
	{
		Precache();

		CBaseEntity *pOwner = GetOwnerEntity();

		SetSolid( SOLID_BBOX );
		SetModel( STRING( GetModelName() ) );

		if ( GetBoneMergePosition( this, NULL, NULL, pOwner ? pOwner->GetBaseAnimating() : NULL ) )
		{
			FollowEntity( pOwner, true );
			SetNextThink( gpGlobals->curtime + 0.1 );
			SetThink( &CProp_BoneMerge::PropThink );
		}
		else
		{
			RemoveDeferred();
		}

		m_takedamage = DAMAGE_EVENTS_ONLY;
	}

	void PropThink( void )
	{
		CBaseEntity *pOwner = GetOwnerEntity();
		if ( !pOwner || !pOwner->IsAlive() )
		{
			g_PostSimulationQueue.QueueCall( this, &CProp_BoneMerge::FallOff );
			return;
		}

		SetNextThink( gpGlobals->curtime + 0.1 );
	}

	void PropTouch( CBaseEntity *pOther )
	{
		// Walking over a fallen one heals 5 health and removes it. At full health it stays.
		if ( pOther && pOther->IsPlayer() && pOther->TakeHealth( 5.0f, DMG_GENERIC ) )
		{
			UTIL_Remove( this );
		}
	}

	void FallOff( void )
	{
		Vector vecOrigin;
		QAngle angAngles;
		if ( GetBoneMergePosition( this, &vecOrigin, &angAngles, NULL ) )
		{
			StopFollowingEntity();
			Teleport( &vecOrigin, &angAngles, NULL );
		}
		else
		{
			StopFollowingEntity();
		}

		IPhysicsObject *pPhys = VPhysicsInitNormal( SOLID_BBOX, GetSolidFlags(), false );
		if ( pPhys )
		{
			unsigned short nGameFlags = pPhys->GetGameFlags() | FVPHYSICS_NO_IMPACT_DMG;
			pPhys->SetGameFlags( nGameFlags );
		}

		SetCollisionGroup( COLLISION_GROUP_WEAPON );
		SetOwnerEntity( NULL );
		AddSolidFlags( FSOLID_TRIGGER );
		SetTouch( &CProp_BoneMerge::PropTouch );
	}
};

BEGIN_DATADESC( CProp_BoneMerge )
	DEFINE_THINKFUNC( PropThink ),
	DEFINE_ENTITYFUNC( PropTouch ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( prop_bonemerge, CProp_BoneMerge );

void PropBoneMergeCreate( CBaseAnimating *pParent, const char *pszModelName )
{
	CBaseEntity *pProp = CBaseEntity::CreateNoSpawn( "prop_bonemerge", vec3_origin, vec3_angle, pParent );
	if ( pProp )
	{
		pProp->SetModelName( AllocPooledString( pszModelName ) );
		pProp->Spawn();
	}
}

void PropBoneMergeRemoveAll( CBaseAnimating *pParent )
{
	CUtlVector<CBaseEntity *> children;
	GetAllChildren( pParent, children );

	for ( int i = 0; i < children.Count(); i++ )
	{
		if ( dynamic_cast<CProp_BoneMerge *>( children[i] ) )
		{
			UTIL_Remove( children[i] );
		}
	}
}
