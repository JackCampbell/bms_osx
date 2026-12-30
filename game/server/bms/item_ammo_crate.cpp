//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Ammo crate which will supply infinite ammo of the specified type
//			Keys: AmmoType is an ammo name from bms_ammodef.cpp (a wrong name deletes the crate), AmmoCount is
//			the rounds given each time it opens. Won't open while something solid stands on it.
//
//=============================================================================//

#include "cbase.h"
#include "player.h"
#include "gamerules.h"
#include "items.h"
#include "ammodef.h"
#include "eventlist.h"
#include "npcevent.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define	AMMO_CRATE_CLOSE_DELAY	1.5f					// seconds after the last use

// ==================================================================
// Ammo crate which will supply infinite ammo of the specified type
// ==================================================================
class CItem_AmmoCrate : public CBaseAnimating
{
public:
	DECLARE_CLASS( CItem_AmmoCrate, CBaseAnimating );
	DECLARE_DATADESC();

	CItem_AmmoCrate() : m_bCanMove( false ), m_nAmmoIndex( -1 ), m_iszAmmoType( NULL_STRING )
	{
	}

	bool CreateVPhysics( void )
	{
		return ( VPhysicsInitStatic() != NULL );
	}

	void InputKill( inputdata_t &data )
	{
		UTIL_Remove( this );
	}

	//-----------------------------------------------------------------------------
	// Purpose: allows the crate to open up when hit by a crowbar
	//-----------------------------------------------------------------------------
	virtual int OnTakeDamage( const CTakeDamageInfo &info )
	{
		// if it's the player hitting us with a crowbar, open up
		CBasePlayer *player = ToBasePlayer( info.GetAttacker() );
		if ( player )
		{
			CBaseCombatWeapon *weapon = player->GetActiveWeapon();

			if ( weapon && !stricmp( weapon->GetName(), "weapon_crowbar" ) )
			{
				// play the normal use sound
				player->EmitSound( "HL2Player.Use" );
				// open the crate
				Use( info.GetAttacker(), info.GetAttacker(), USE_TOGGLE, 0.0f );
			}
		}

		// don't actually take any damage
		return 0;
	}

	void SetupCrate( void )
	{
		if ( m_iszAmmoType != NULL_STRING )
			m_nAmmoIndex = GetAmmoDef()->Index( STRING( m_iszAmmoType ) );
		else
			m_iszAmmoType = NULL_STRING;

		if ( m_nAmmoIndex == -1 )
		{
			Msg( "LEVEL DESIGN ERROR: Invalid ammo type '%s' for crate '%s' at %f %f %f\n", STRING( m_iszAmmoType ), STRING( GetEntityName() ), GetAbsOrigin().x, GetAbsOrigin().y, GetAbsOrigin().z );
			UTIL_Remove( this );
		}
	}

	void Precache( void )
	{
		SetupCrate();
		PrecacheModel( STRING( GetModelName() ) );

		PrecacheScriptSound( "AmmoCrate.Open" );
		PrecacheScriptSound( "AmmoCrate.Close" );
	}

	void CrateThink( void )
	{
		StudioFrameAdvance();
		DispatchAnimEvents( this );

		SetNextThink( gpGlobals->curtime + TICK_INTERVAL );

		// Start closing if we're not already
		if ( GetSequence() != LookupSequence( "Close" ) )
		{
			// Not ready to close?
			if ( m_flCloseTime <= gpGlobals->curtime )
			{
				m_hActivator = NULL;

				ResetSequence( LookupSequence( "Close" ) );
			}
		}
		else
		{
			// See if we're fully closed
			if ( IsSequenceFinished() )
			{
				// Stop thinking
				SetThink( NULL );
				CPASAttenuationFilter sndFilter( this, "AmmoCrate.Close" );
				EmitSound( sndFilter, entindex(), "AmmoCrate.Close" );

				ResetSequence( LookupSequence( "Idle" ) );
				SetBodygroup( 1, true );
			}
		}
	}

	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
	{
		CBasePlayer *pPlayer = ToBasePlayer( pActivator );

		if ( pPlayer == NULL )
			return;

		// Fires on every use, also when the lid is already open or blocked.
		m_OnUsed.FireOutput( pActivator, this );

		int iSequence = LookupSequence( "Open" );

		// See if we're not opening already
		if ( GetSequence() != iSequence )
		{
			Vector mins, maxs;
			trace_t tr;

			CollisionProp()->WorldSpaceAABB( &mins, &maxs );

			Vector vOrigin = GetAbsOrigin();
			vOrigin.z += ( maxs.z - mins.z );
			mins = (mins - GetAbsOrigin()) * 0.2f;
			maxs = (maxs - GetAbsOrigin()) * 0.2f;
			mins.z = ( GetAbsOrigin().z - vOrigin.z );

			UTIL_TraceHull( vOrigin, vOrigin, mins, maxs, MASK_SOLID, this, COLLISION_GROUP_NONE, &tr );

			if ( tr.startsolid || tr.allsolid )
				 return;

			m_hActivator = pPlayer;

			// Animate!
			ResetSequence( iSequence );

			// Make sound
			CPASAttenuationFilter sndFilter( this, "AmmoCrate.Open" );
			EmitSound( sndFilter, entindex(), "AmmoCrate.Open" );

			// Start thinking to make it return
			SetThink( &CItem_AmmoCrate::CrateThink );
			SetNextThink( gpGlobals->curtime + TICK_INTERVAL );
		}

		// Using it again keeps it open but gives no more ammo: that needs a fresh opening.
		m_flCloseTime = gpGlobals->curtime + AMMO_CRATE_CLOSE_DELAY;
	}

	//FIXME: May not want to have this used in a radius
	int ObjectCaps( void ) { return (BaseClass::ObjectCaps() | (FCAP_IMPULSE_USE|FCAP_USE_IN_RADIUS)); };

	void Spawn( void )
	{
		Precache();

		BaseClass::Spawn();

		SetModel( STRING( GetModelName() ) );
		if ( m_bCanMove )
			SetMoveType( MOVETYPE_VPHYSICS );
		else
			SetMoveType( MOVETYPE_NONE );
		SetSolid( SOLID_VPHYSICS );
		CreateVPhysics();

		ResetSequence( LookupSequence( "Idle" ) );
		SetBodygroup( 1, true );

		m_flCloseTime = gpGlobals->curtime;
		m_flAnimTime = gpGlobals->curtime;
		m_flPlaybackRate = 0.0;
		SetCycle( 0 );

		m_takedamage = DAMAGE_EVENTS_ONLY;
	}

	void OnRestore( void )
	{
		BaseClass::OnRestore();

		// Restore our internal state
		SetupCrate();
	}

	//-----------------------------------------------------------------------------
	// Purpose: Catches the monster-specific messages that occur when tagged
	//			animation frames are played.
	//-----------------------------------------------------------------------------
	virtual void HandleAnimEvent( animevent_t *pEvent )
	{
		// Event in the "Open" animation: this is when the ammo is given.
		if ( pEvent->Event() == AE_AMMOCRATE_PICKUP_AMMO )
		{
			if ( m_hActivator )
			{
				if ( m_hActivator->GiveAmmo( m_iAmmoCount, m_nAmmoIndex ) != 0 )
				{
					SetBodygroup( 1, false );
				}
				m_hActivator = NULL;
			}
			return;
		}

		BaseClass::HandleAnimEvent( pEvent );
	}

protected:
	bool	m_bCanMove;
	int		m_iAmmoCount;
	int		m_nAmmoIndex;
	string_t	m_iszAmmoType;

	float	m_flCloseTime;
	COutputEvent	m_OnUsed;
	CHandle< CBasePlayer > m_hActivator;
};

BEGIN_DATADESC( CItem_AmmoCrate )

	DEFINE_FIELD( m_flCloseTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_hActivator, FIELD_EHANDLE ),

	DEFINE_KEYFIELD( m_bCanMove, FIELD_BOOLEAN, "isDynamicMoving" ),
	DEFINE_KEYFIELD( m_iAmmoCount, FIELD_INTEGER, "AmmoCount" ),
	DEFINE_KEYFIELD( m_iszAmmoType, FIELD_STRING, "AmmoType" ),

	DEFINE_OUTPUT( m_OnUsed, "OnUsed" ),

	DEFINE_INPUTFUNC( FIELD_VOID, "Kill", InputKill ),

	DEFINE_THINKFUNC( CrateThink ),

END_DATADESC()

LINK_ENTITY_TO_CLASS( item_ammo_crate, CItem_AmmoCrate );
