//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Health kit and health vial pickups. In single player the pickup
//			hides itself and spawns a physics ragdoll clone of its model.
//			item_healthkit and item_healthvial are the same class with the same model; only the amount differs.
//
//=============================================================================//

#include "cbase.h"
#include "item_basepickup.h"
#include "physics_prop_ragdoll.h"
#include "player.h"
#include "gamerules.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_item_healthkit_value( "sk_item_healthkit_value", "25", 0 );	// 25 shipped (skill.cfg)
ConVar sk_item_healthvial_value( "sk_item_healthvial_value", "10", 0 );	// 10 shipped (skill.cfg)

class CItem_HealthKitRagdoll : public CRagdollProp
{
public:
	DECLARE_CLASS( CItem_HealthKitRagdoll, CRagdollProp );
	DECLARE_DATADESC();

	virtual void Spawn( void )
	{
		BaseClass::Spawn();

		AddSolidFlags( FSOLID_TRIGGER | FSOLID_NOT_STANDABLE );
		SetCollisionGroup( COLLISION_GROUP_WEAPON );
		m_takedamage = DAMAGE_EVENTS_ONLY;
		CollisionProp()->UseTriggerBounds( true, 24.0f );
	}

	virtual int ObjectCaps( void )
	{
		return BaseClass::ObjectCaps() | FCAP_IMPULSE_USE;
	}

	virtual void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
	{
		CBasePlayer *pPlayer = ToBasePlayer( pActivator );
		if ( pPlayer )
		{
			pPlayer->PickupObject( this, true );
		}

		BaseClass::Use( pActivator, pCaller, useType, value );
	}

	virtual void Touch( CBaseEntity *pOther )
	{
		if ( !pOther || !pOther->IsPlayer() )
			return;

		CBasePickup *pPickup = dynamic_cast< CBasePickup * >( GetOwnerEntity() );
		if ( pPickup )
		{
			pPickup->PickupTouch( pOther );
		}
	}

	virtual void UpdateOnRemove( void )
	{
		if ( GetOwnerEntity() )
		{
			UTIL_Remove( GetOwnerEntity() );
		}

		BaseClass::UpdateOnRemove();
	}
};

BEGIN_DATADESC( CItem_HealthKitRagdoll )
END_DATADESC()

LINK_ENTITY_TO_CLASS( item_healthkit_ragdoll_clone, CItem_HealthKitRagdoll );

class CItem_HealthKit : public CBasePickup
{
public:
	DECLARE_CLASS( CItem_HealthKit, CBasePickup );
	DECLARE_DATADESC();

	CItem_HealthKit() : CBasePickup( "models/weapons/w_medkit.mdl" ) {}

	virtual void Spawn( void )
	{
		if ( g_pGameRules && g_pGameRules->IsMultiplayer() )
		{
			BaseClass::Spawn();
			return;
		}

		Precache();
		SetModel( STRING( GetModelName() ) );

		// What the player sees and touches is this clone. The Disable input stops the kit being taken but the clone
		// stays visible, and a later Enable makes the hidden original show up at the spawn point as well.
		m_pRagdollMimic = CBaseEntity::CreateNoSpawn( "item_healthkit_ragdoll_clone", GetAbsOrigin(), GetAbsAngles() );
		if ( m_pRagdollMimic )
		{
			m_pRagdollMimic->SetOwnerEntity( this );
			m_pRagdollMimic->SetModelName( GetModelName() );
			m_pRagdollMimic->AddEffects( IsEffectActive( EF_NOSHADOW ) ? EF_NOSHADOW : 0 );
			DispatchSpawn( m_pRagdollMimic );

			IPhysicsObject *pPhysicsObject = m_pRagdollMimic->VPhysicsGetObject();
			if ( pPhysicsObject )
			{
				if ( HasSpawnFlags( SF_PICKUP_MOTION_DISABLED ) )
				{
					pPhysicsObject->EnableMotion( false );
				}
			}
			else
			{
				m_pRagdollMimic->SetMoveType( MOVETYPE_FLYGRAVITY );
			}
		}

		SetCollisionGroup( COLLISION_GROUP_DEBRIS );
		SetSolid( SOLID_NONE );
		SetMoveType( MOVETYPE_NONE );
		AddEffects( EF_NODRAW );
	}

	virtual void Precache( void )
	{
		PrecacheScriptSound( "item.PickupMedkit" );

		BaseClass::Precache();
	}

	virtual int ObjectCaps( void )
	{
		if ( g_pGameRules && g_pGameRules->IsMultiplayer() )
			return BaseClass::ObjectCaps();

		return CBaseEntity::ObjectCaps();
	}

	virtual void UpdateOnRemove( void )
	{
		if ( m_pRagdollMimic )
		{
			UTIL_Remove( m_pRagdollMimic );
			m_pRagdollMimic = NULL;
		}

		BaseClass::UpdateOnRemove();
	}

	virtual int GetItemID( void ) const
	{
		return 22;
	}

	float GetHealthValue( void )
	{
		return FClassnameIs( this, "item_healthvial" ) ? sk_item_healthvial_value.GetFloat() : sk_item_healthkit_value.GetFloat();
	}

	virtual bool OnTryPickUp( CBaseEntity *pOther )
	{
		CBasePlayer *pPlayer = ToBasePlayer( pOther );
		if ( pPlayer )
		{
			if ( pPlayer->TakeHealth( MAX( FClassnameIs( this, "item_healthvial" ) ? sk_item_healthvial_value.GetFloat() : sk_item_healthkit_value.GetFloat(), 0.0f ), DMG_GENERIC ) > 0 )
			{
				if ( !HasSpawnFlags( SF_PICKUP_SILENT ) )
				{
					EmitSound( "item.PickupMedkit" );
				}

				OnPlayerPickup( pPlayer );
				return true;
			}

			OnPlayerDenied( pPlayer );
		}

		return false;
	}

private:
	EHANDLE		m_pRagdollMimic;
};

BEGIN_DATADESC( CItem_HealthKit )
	DEFINE_FIELD( m_pRagdollMimic, FIELD_EHANDLE ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( item_healthvial, CItem_HealthKit );
LINK_ENTITY_TO_CLASS( item_healthkit, CItem_HealthKit );
