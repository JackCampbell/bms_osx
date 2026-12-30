//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Base class for Black Mesa items. Touching one takes it (from 24 units away), Use lifts it in the hands.
//			Single player: a loose physics object, removed when taken. It never comes back.
//			Multiplayer: fixed in place, uses <model>_mp.mdl if that file exists, and comes back after "respawntime".
//			To add an item: derive from this, give the model in the constructor, write GetItemID and OnTryPickUp.
//
//=============================================================================//

#include "cbase.h"
#include "item_basepickup.h"
#include "bms_player.h"
#include "bms_shareddefs.h"
#include "gamerules.h"
#include "igameevents.h"
#include "eventqueue.h"
#include "filesystem.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern void SendProxy_Angles( const SendProp *pProp, const void *pStruct, const void *pData, DVariant *pOut, int iElement, int objectID );

// Seconds. Read when an item is created, so a change only affects items created later. The key "respawntime" beats it.
ConVar item_respawn_delay( "sk_item_respawn_delay", "15", FCVAR_NOTIFY );

BEGIN_DATADESC( CBasePickup )
	DEFINE_FIELD( m_vOriginalSpawnOrigin, FIELD_POSITION_VECTOR ),
	DEFINE_FIELD( m_vOriginalSpawnAngles, FIELD_VECTOR ),
	DEFINE_KEYFIELD( m_fRespawnTime, FIELD_FLOAT, "respawntime" ),
	DEFINE_OUTPUT( m_OnPlayerDenied, "OnPlayerDenied" ),
	DEFINE_OUTPUT( m_OnPlayerPickup, "OnPlayerPickup" ),
	// AttachTo: sticks to the !activator and can't be taken by touch until Fall. Respawn: only works in multiplayer.
	// Disable: hides the item and stops it being taken.
	DEFINE_INPUTFUNC( FIELD_VOID, "AttachTo", InputAttachTo ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Fall", InputFall ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Respawn", InputRespawn ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Enable", InputEnable ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Disable", InputDisable ),
	DEFINE_FUNCTION( PickupTouch ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CBasePickup, DT_BasePickup )
	SendPropExclude( "DT_BaseEntity", "m_vecOrigin" ),
	SendPropExclude( "DT_BaseEntity", "m_angRotation" ),
	SendPropVector( SENDINFO( m_vecOrigin ), -1, SPROP_CHANGES_OFTEN|SPROP_COORD_MP_INTEGRAL, 0.0f, HIGH_DEFAULT, SendProxy_Origin ),
	SendPropQAngles( SENDINFO( m_angRotation ), 6, SPROP_CHANGES_OFTEN, SendProxy_Angles ),
END_SEND_TABLE()

CBasePickup::CBasePickup( const char *pszModelName )
{
	SetModelName( AllocPooledString( pszModelName ) );
	UseClientSideAnimation();
	m_fRespawnTime = item_respawn_delay.GetFloat();
	// Not saved: an item that was disabled is still invisible after loading a save, but can be taken again.
	m_bEnabled = true;
}

void CBasePickup::Spawn( void )
{
	Precache();
	SetModel( STRING( GetModelName() ) );

	m_vOriginalSpawnOrigin = GetAbsOrigin();
	m_vOriginalSpawnAngles = GetAbsAngles();

	AddSolidFlags( FSOLID_TRIGGER | FSOLID_NOT_STANDABLE );
	SetCollisionGroup( COLLISION_GROUP_DEBRIS );
	SetTouch( &CBasePickup::PickupTouch );

	int nSequence = SelectWeightedSequence( ACT_IDLE );
	if ( nSequence != ACTIVITY_NOT_AVAILABLE )
	{
		ResetSequence( nSequence );
	}

	if ( g_pGameRules && g_pGameRules->IsMultiplayer() )
	{
		SetSolid( SOLID_BBOX );
		SetMoveType( MOVETYPE_NONE );
		AddSolidFlags( FSOLID_NOT_SOLID );
		m_takedamage = DAMAGE_NO;
	}
	else
	{
		IPhysicsObject *pPhysics = VPhysicsInitNormal( SOLID_VPHYSICS, GetSolidFlags(), HasSpawnFlags( SF_PICKUP_START_ASLEEP ) );
		if ( pPhysics )
		{
			if ( HasSpawnFlags( SF_PICKUP_MOTION_DISABLED ) )
			{
				pPhysics->EnableMotion( false );
			}
		}
		else
		{
			SetSolid( SOLID_BBOX );
			SetMoveType( MOVETYPE_FLYGRAVITY );
		}

		m_takedamage = DAMAGE_EVENTS_ONLY;
	}

	CollisionProp()->UseTriggerBounds( true, 24.0f );

	// The clock starts at spawn and restarts in DoRespawn, not when somebody takes the item.
	if ( HasSpawnFlags( SF_PICKUP_TIMED_RESPAWN ) )
	{
		g_EventQueue.AddEvent( this, "Respawn", m_fRespawnTime, this, this );
	}
}

void CBasePickup::Precache( void )
{
	string_t iszModel = GetModelName();

	if ( g_pGameRules->IsMultiplayer() )
	{
		static char strippedPath[64];
		static char newPath[MAX_PATH];

		V_StripExtension( STRING( GetModelName() ), strippedPath, sizeof( strippedPath ) );
		V_snprintf( newPath, sizeof( newPath ), "%s_mp.mdl", strippedPath );

		if ( filesystem->FileExists( newPath ) )
		{
			iszModel = AllocPooledString( newPath );
		}
	}

	SetModelName( iszModel );
	SetModelIndex( PrecacheModel( STRING( iszModel ) ) );

	if ( g_pGameRules->IsMultiplayer() )
	{
		UTIL_PrecacheOther( "env_holo_emitter" );
	}

	BaseClass::Precache();
}

int CBasePickup::ObjectCaps( void )
{
	return BaseClass::ObjectCaps() | FCAP_IMPULSE_USE;
}

void CBasePickup::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	CBasePlayer *pPlayer = ToBasePlayer( pActivator );
	if ( pPlayer )
	{
		pPlayer->PickupObject( this );
	}

	BaseClass::Use( pActivator, pCaller, useType, value );
}

void CBasePickup::PickupTouch( CBaseEntity *pOther )
{
	if ( !m_bEnabled )
		return;

	if ( !OnTryPickUp( pOther ) )
		return;

	SendItemEvent( pOther );

	if ( g_pGameRules && g_pGameRules->IsMultiplayer() && !HasSpawnFlags( SF_NORESPAWN ) )
	{
		SetTouch( NULL );
		AddEffects( EF_NODRAW );

		if ( !HasSpawnFlags( SF_PICKUP_TIMED_RESPAWN ) )
		{
			g_EventQueue.AddEvent( this, "Respawn", m_fRespawnTime, this, this );
		}
	}
	else
	{
		UTIL_Remove( this );
	}
}

void CBasePickup::SendItemEvent( CBaseEntity *pPlayer )
{
	IGameEvent *event = gameeventmanager->CreateEvent( "item_pickup" );
	if ( event )
	{
		CBasePlayer *pBasePlayer = ToBasePlayer( pPlayer );
		event->SetInt( "userid", pBasePlayer ? pBasePlayer->GetUserID() : 0 );
		event->SetInt( "itemid", GetItemID() );
		event->SetInt( "ammoid", -1 );
		event->SetInt( "weaponid", -1 );
		event->SetInt( "count", 0 );
		event->SetBool( "silent", HasSpawnFlags( SF_PICKUP_SILENT ) );
		gameeventmanager->FireEvent( event );
	}
}

void CBasePickup::DoRespawn( void )
{
	SetTouch( &CBasePickup::PickupTouch );
	RemoveEffects( EF_NODRAW );

	if ( HasSpawnFlags( SF_PICKUP_TIMED_RESPAWN ) )
	{
		g_EventQueue.AddEvent( this, "Respawn", m_fRespawnTime, this, this );
	}
}

void CBasePickup::OnPlayerDenied( CBasePlayer *pPlayer )
{
	m_OnPlayerDenied.FireOutput( pPlayer, this );
}

void CBasePickup::OnPlayerPickup( CBasePlayer *pPlayer )
{
	CBlackMesaPlayer *pBMPlayer = ToBlackMesaPlayer( pPlayer );
	if ( pBMPlayer && pBMPlayer->GetHeldObject() == this )
	{
		pBMPlayer->ForceDropOfCarriedPhysObjects( pBMPlayer );
	}

	m_OnPlayerPickup.FireOutput( pPlayer, this );
}

void CBasePickup::SetEnabled( bool bEnabled )
{
	if ( m_bEnabled == bEnabled )
		return;

	if ( bEnabled )
	{
		DoRespawn();
	}
	else
	{
		AddEffects( EF_NODRAW );
	}

	m_bEnabled = bEnabled;
}

void CBasePickup::InputAttachTo( inputdata_t &inputdata )
{
	if ( !inputdata.pActivator )
		return;

	SetCollisionGroup( COLLISION_GROUP_NONE );
	SetSolid( SOLID_BBOX );
	SetMoveType( MOVETYPE_NONE );
	SetLocalOrigin( vec3_origin );
	SetLocalAngles( vec3_angle );
	SetOwnerEntity( inputdata.pActivator );
	RemoveSolidFlags( FSOLID_TRIGGER );
	FollowEntity( inputdata.pActivator, true );
}

void CBasePickup::InputFall( inputdata_t &inputdata )
{
	Vector vecOrigin;
	QAngle vecAngles;
	if ( GetBoneMergePosition( this, &vecOrigin, &vecAngles, NULL ) )
	{
		StopFollowingEntity();
		Teleport( &vecOrigin, &vecAngles, NULL );
	}
	else
	{
		StopFollowingEntity();
	}

	SetMoveType( MOVETYPE_VPHYSICS );
	SetOwnerEntity( NULL );
	SetCollisionGroup( COLLISION_GROUP_WEAPON );
	AddSolidFlags( FSOLID_TRIGGER );
}

void CBasePickup::InputRespawn( inputdata_t &inputdata )
{
	if ( g_pGameRules && g_pGameRules->IsMultiplayer() )
	{
		DoRespawn();
	}
}

void CBasePickup::InputEnable( inputdata_t &inputdata )
{
	if ( m_bEnabled == true )
		return;

	DoRespawn();
	m_bEnabled = true;
}

void CBasePickup::InputDisable( inputdata_t &inputdata )
{
	if ( m_bEnabled )
	{
		AddEffects( EF_NODRAW );
		m_bEnabled = false;
	}
}
