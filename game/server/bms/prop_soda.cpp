//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Soda can the player picks up for a little health. Unlike other items it never respawns, not even in
//			multiplayer, and OnPlayerPickup and OnPlayerDenied don't fire.
//
//=============================================================================//

#include "cbase.h"
#include "item_basepickup.h"
#include "player.h"
#include "igameevents.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar prop_soda_health( "prop_soda_health", "1", FCVAR_CHEAT );

class CProp_Soda : public CBasePickup
{
public:
	DECLARE_CLASS( CProp_Soda, CBasePickup );
	DECLARE_DATADESC();

	CProp_Soda() : CBasePickup( "models/props_junk/popcan01a.mdl" ) {}

	virtual void Precache( void )
	{
		PrecacheScriptSound( "item.Soda" );

		if ( GetModelName() == NULL_STRING )
		{
			SetModelName( AllocPooledString( "models/props_junk/popcan01a.mdl" ) );
		}

		BaseClass::Precache();
	}

	virtual void Spawn( void )
	{
		BaseClass::Spawn();
		SetSolid( SOLID_VPHYSICS );
	}

	virtual int GetItemID( void ) const;

	virtual bool OnTryPickUp( CBaseEntity *pOther )
	{
#ifdef _MSC_VER
		if ( !pOther || !pOther->IsPlayer() )
			return false;

		float flHealth = MAX( prop_soda_health.GetFloat(), 0.0f );
		if ( pOther->TakeHealth( flHealth, DMG_GENERIC ) <= 0 )
			return false;

		EmitSound( "item.Soda" );

		IGameEvent *event = gameeventmanager->CreateEvent( "item_pickup" );
		if ( event )
		{
			event->SetInt( "userid", pOther->IsPlayer() ? static_cast< CBasePlayer * >( pOther )->GetUserID() : 0 );
			event->SetInt( "itemid", 28 );
			event->SetInt( "ammoid", -1 );
			event->SetInt( "weaponid", -1 );
			event->SetInt( "count", 0 );
			gameeventmanager->FireEvent( event );
		}

		UTIL_Remove( this );
		return true;
#else
		bool bIsPlayer = pOther ? pOther->IsPlayer() : false;
		if ( bIsPlayer )
		{
			float flHealth = MAX( prop_soda_health.GetFloat(), 0.0f );
			if ( pOther->TakeHealth( flHealth, DMG_GENERIC ) <= 0 )
			{
				bIsPlayer = false;
			}
			else
			{
				EmitSound( "item.Soda" );

				IGameEvent *event = gameeventmanager->CreateEvent( "item_pickup" );
				if ( event )
				{
					CBasePlayer *pBasePlayer = ToBasePlayer( pOther );
					event->SetInt( "userid", pBasePlayer ? pBasePlayer->GetUserID() : 0 );
					event->SetInt( "itemid", 28 );
					event->SetInt( "ammoid", -1 );
					event->SetInt( "weaponid", -1 );
					event->SetInt( "count", 0 );
					gameeventmanager->FireEvent( event );
				}

				UTIL_Remove( this );
			}
		}
		return bIsPlayer;
#endif
	}
};

BEGIN_DATADESC( CProp_Soda )
END_DATADESC()

LINK_ENTITY_TO_CLASS( prop_soda, CProp_Soda );

int CProp_Soda::GetItemID( void ) const
{
	return 28;
}
