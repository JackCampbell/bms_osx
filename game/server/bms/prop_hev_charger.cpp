//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Xen crystals that recharge the HEV suit or give uranium ammo to
//			players standing near them. prop_hev_charger gives armor, prop_radiation_charger uranium.
//			Single player only: they look for the one local player, which doesn't exist in multiplayer.
//
//=============================================================================//

#include "cbase.h"
#include "props.h"
#include "triggers.h"
#include "ammodef.h"
#include "particle_parse.h"
#include "igameevents.h"
#include "in_buttons.h"
#include "saverestore_utlvector.h"
#include "dt_utlvector_send.h"
#include "bms_player.h"
#include "bms_weapon_base.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Read when a charger is created. Each has a keyvalue that beats it: radius, chargeamount, chargerate.
// Trap: amount and rate do almost nothing, see ApplyEffect. Only the range is worth changing.
static ConVar xen_hev_charger_range( "xen_hev_charger_range", "128", 0, "Range that the player needs to be within to start charging.", true, 0.0f, true, 512.0f );
static ConVar xen_hev_charger_amt( "xen_hev_charger_amt", "10", 0, "How much to charge the HEV every interval.", true, 1.0f, false, 0.0f );
static ConVar xen_hev_charger_rate( "xen_hev_charger_rate", "1", 0, "Default time interval to deliver the charge amount." );
static ConVar xen_radiation_charger_range( "xen_radiation_charger_range", "384", 0, "Range that the player needs to be within to start charging.", true, 0.0f, true, 20512.0f );
static ConVar xen_radiation_charger_amt( "xen_radiation_charger_amt", "5", 0, "How much to charge the RADIATION every second.", true, 1.0f, false, 0.0f );
static ConVar xen_radiation_charger_rate( "xen_radiation_charger_rate", "1", 0, "Default time interval to deliver the charge amount." );

namespace EChargerSounds
{
	enum
	{
		CHARGER_SOUND_HUM = 0,
		CHARGER_SOUND_CHARGING,
		CHARGER_SOUND_CHARGED,

		NUM_CHARGER_SOUNDS
	};

	const char *CHARGING_SOUNDS_HEV[NUM_CHARGER_SOUNDS] =
	{
		"sfx.xen.crystal.hev_hum01",
		"sfx.xen.crystal.hev_charging01",
		"sfx.xen.crystal.hev_charged01",
	};

	const char *CHARGING_SOUNDS_RADIATION[NUM_CHARGER_SOUNDS] =
	{
		"sfx.xen.crystal.radiation_hum01",
		"sfx.xen.crystal.radiation_charging01",
		"sfx.xen.crystal.radiation_charged01",
	};
}

namespace EChargerEffects
{
	enum
	{
		NUM_CHARGER_EFFECTS = 6
	};

	const char *PARTICLE_EFFECTS_HEV[NUM_CHARGER_EFFECTS] =
	{
		"hev_crystal_charge",
		"hev_crystal_glow",
		"hev_crystal_idle",
		"hev_crystal_idle_glow",
		"hev_crystal_spark",
		"hev_crystal_spark_b",
	};

	static const char *PARTICLE_EFFECTS_RADIATION[NUM_CHARGER_EFFECTS] =
	{
		"uranium_crystal_charge",
		"uranium_crystal_glow",
		"uranium_crystal_idle",
		"uranium_crystal_idle_glow",
		"uranium_crystal_spark",
		"uranium_crystal_spark_b",
	};
}

#define AMMO_URANIUM	5

//-----------------------------------------------------------------------------
// Not used: the chargers never create one and measure the distance in ChargerThink instead.
// Purpose: Trigger that forwards touches to the charger that owns it
//-----------------------------------------------------------------------------
class CPropChargerTouchTrigger : public CBaseTrigger
{
public:
	DECLARE_CLASS( CPropChargerTouchTrigger, CBaseTrigger );

	virtual void Spawn()
	{
		BaseClass::Spawn();
		AddSpawnFlags( SF_TRIGGER_ALLOW_CLIENTS );
		InitTrigger();
	}

	virtual void StartTouch( CBaseEntity *pOther )
	{
		if ( PassesTriggerFilters( pOther ) )
		{
			CBaseEntity *pOwner = GetOwnerEntity();
			if ( pOwner )
			{
				pOwner->StartTouch( pOther );
			}
		}
	}

	virtual void EndTouch( CBaseEntity *pOther )
	{
		if ( PassesTriggerFilters( pOther ) )
		{
			CBaseEntity *pOwner = GetOwnerEntity();
			if ( pOwner )
			{
				pOwner->EndTouch( pOther );
			}
		}
	}
};

//-----------------------------------------------------------------------------
// Purpose: Base crystal charger
//-----------------------------------------------------------------------------
class CPropChargerBase : public CDynamicProp
{
public:
	DECLARE_CLASS( CPropChargerBase, CDynamicProp );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CPropChargerBase()
	{
		m_pszSounds = NULL;
		m_pszEffects = NULL;
		m_hTouchTrigger = NULL;
		m_hPlayers.Purge();
		m_flChargerRange = 0;
		m_flChargerRate = 0;
		m_flChargerAmt = 0;
		m_bChargingPlayers = false;
	}

	virtual ~CPropChargerBase()
	{
		if ( m_hTouchTrigger )
		{
			UTIL_Remove( m_hTouchTrigger );
		}
	}

	virtual void Spawn()
	{
		BaseClass::Spawn();

		SetThink( &CPropChargerBase::ChargerThink );
		SetNextThink( gpGlobals->curtime + 0.1f );

		SetSolid( SOLID_VPHYSICS );

		m_bActiveSoundPlaying = false;
	}

	virtual void Precache()
	{
		if ( m_pszSounds )
		{
			for ( int i = 0; i < EChargerSounds::NUM_CHARGER_SOUNDS; i++ )
			{
				PrecacheScriptSound( GetChargerSound( i ) );
			}
		}

		if ( m_pszEffects )
		{
			for ( int i = 0; i < EChargerEffects::NUM_CHARGER_EFFECTS; i++ )
			{
				PrecacheParticleSystem( GetChargerEffect( i ) );
			}
		}

		BaseClass::Precache();
	}

	// Runs every 0.1 s.
	virtual void ChargerThink()
	{
		CBasePlayer *pLocalPlayer = UTIL_GetLocalPlayer();
		if ( pLocalPlayer )
		if ( pLocalPlayer->IsAlive() )
		{
			Vector vecPlayer = UTIL_GetLocalPlayer()->GetAbsOrigin();
			const Vector &vecOrigin = GetAbsOrigin();
			bool bInRange = false;
			if ( ( vecPlayer - vecOrigin ).Length() < m_flChargerRange )
				bInRange = true;
			if ( bInRange != m_bPlayerInRange )
			{
				m_bPlayerInRange = bInRange;

				CBlackMesaPlayer *pPlayer = ToBlackMesaPlayer( pLocalPlayer );
				if ( m_bPlayerInRange )
				{
					if ( !HasPlayer( pPlayer ) )
					{
						AddPlayer( pPlayer );
					}

					if ( ShouldApplyEffect( pPlayer ) )
					{
						// Only on walking into range. Armor lost while already inside is refilled without this output or its sound.
						OnStartCharging( pPlayer );
					}
				}
				else
				{
					if ( ShouldApplyEffect( pPlayer ) )
					{
						OnStopCharging( pPlayer );
					}

					RemovePlayer( pPlayer );
				}
			}
		}

		if ( !m_bActiveSoundPlaying )
		{
			PlayActiveSound();
		}

		SetNextThink( gpGlobals->curtime + 0.1f );

		int nCharging = 0;
		for ( int i = 0; i < m_hPlayers.Count(); i++ )
		{
			CBlackMesaPlayer *pPlayer = ToBlackMesaPlayer( m_hPlayers[i] );
			if ( ShouldApplyEffect( pPlayer ) )
			{
				ApplyEffect( pPlayer );

				if ( !ShouldApplyEffect( pPlayer ) )
				{
					OnFinishedCharging( pPlayer );
				}
				else
				{
					nCharging++;
				}
			}
		}

		m_bChargingPlayers = nCharging > 0;
	}

	virtual void PlayActiveSound()
	{
		if ( m_bPlayIdleSounds )
		{
			EmitSound( GetChargerSound( EChargerSounds::CHARGER_SOUND_HUM ) );
			m_bActiveSoundPlaying = true;
		}
	}

	virtual bool ShouldApplyEffect( CBlackMesaPlayer *pPlayer );
	virtual void ApplyEffect( CBlackMesaPlayer *pPlayer );

	virtual void RemovePlayer( CBlackMesaPlayer *pPlayer )
	{
		m_hPlayers.FindAndFastRemove( pPlayer );
		m_hChargingPlayers.FindAndFastRemove( pPlayer );
		NetworkStateChanged();

		if ( !m_hPlayers.Count() )
		{
			m_bChargingPlayers = false;
		}
	}

	virtual void AddPlayer( CBlackMesaPlayer *pPlayer )
	{
		m_hPlayers.AddToTail( pPlayer );
	}

	virtual bool HasPlayer( CBlackMesaPlayer *pPlayer )
	{
		return m_hPlayers.Find( pPlayer ) != -1;
	}

	virtual void OnStartCharging( CBlackMesaPlayer *pPlayer )
	{
		if ( m_hChargingPlayers.Find( pPlayer ) == -1 )
		{
			m_hChargingPlayers.AddToHead( pPlayer );
			NetworkStateChanged();
		}

		EmitSound( GetChargerSound( EChargerSounds::CHARGER_SOUND_CHARGING ) );
		m_OnStartCharging.FireOutput( pPlayer, this );
	}

	virtual void OnStopCharging( CBlackMesaPlayer *pPlayer )
	{
		if ( m_hChargingPlayers.Find( pPlayer ) != -1 )
		{
			m_hChargingPlayers.FindAndFastRemove( pPlayer );
			NetworkStateChanged();
		}

		StopSound( GetChargerSound( EChargerSounds::CHARGER_SOUND_CHARGING ) );
		m_OnStopCharging.FireOutput( pPlayer, this );
	}

	virtual void OnFinishedCharging( CBlackMesaPlayer *pPlayer )
	{
		StopSound( GetChargerSound( EChargerSounds::CHARGER_SOUND_CHARGING ) );
		EmitSound( GetChargerSound( EChargerSounds::CHARGER_SOUND_CHARGED ) );
		m_OnFinishedCharging.FireOutput( pPlayer, this );
	}

	const char *GetChargerSound( int i ) { return m_pszSounds ? m_pszSounds[i] : NULL; }
	const char *GetChargerEffect( int i ) { return m_pszEffects ? m_pszEffects[i] : NULL; }

	float		m_flChargerRange;
	float		m_flChargerRate;
	float		m_flChargerAmt;
	CNetworkVar( bool, m_bChargingPlayers );
	CNetworkVar( float, m_flWarmUpTime );
	CNetworkVar( float, m_flCoolDownTime );
	CNetworkColor32( m_WarmLightColor );
	CNetworkColor32( m_CoolLightColor );
	CNetworkVector( m_LightPosition );
	CNetworkVar( float, m_flLightIntensity );
	CNetworkVar( float, m_flLightRange );
	bool		m_bPlayIdleSounds;
	const char	**m_pszSounds;
	const char	**m_pszEffects;
	CUtlVector< CHandle< CBlackMesaPlayer > > m_hPlayers;
	CUtlVector< CHandle< CBlackMesaPlayer > > m_hChargingPlayers;
	EHANDLE		m_hTouchTrigger;
	COutputEvent	m_OnStartCharging;
	COutputEvent	m_OnStopCharging;
	COutputEvent	m_OnFinishedCharging;
	bool		m_bPlayerInRange;
	bool		m_bActiveSoundPlaying;
};

//-----------------------------------------------------------------------------
// Purpose: HEV suit charger crystal
//-----------------------------------------------------------------------------
class CPropHevCharger : public CPropChargerBase
{
public:
	DECLARE_CLASS( CPropHevCharger, CPropChargerBase );
	DECLARE_SERVERCLASS();

	CPropHevCharger()
	{
		m_flChargerRange = xen_hev_charger_range.GetFloat();
		m_flChargerRate = xen_hev_charger_rate.GetFloat();
		m_flChargerAmt = xen_hev_charger_amt.GetFloat();
		m_pszSounds = EChargerSounds::CHARGING_SOUNDS_HEV;
		m_pszEffects = EChargerEffects::PARTICLE_EFFECTS_HEV;
	}

	virtual bool ShouldApplyEffect( CBlackMesaPlayer *pPlayer );

	virtual void ApplyEffect( CBlackMesaPlayer *pPlayer )
	{
		// Rounds up to 1 for any sensible rate and amount, so it is always 1 armor every 0.1 s: about 10 a second.
		int nArmor = max( Ceil2Int( m_flChargerRate / m_flChargerAmt * gpGlobals->frametime ), 1 );
		pPlayer->IncrementArmorValue( nArmor );
	}
};

//-----------------------------------------------------------------------------
// Purpose: Uranium (radiation) charger crystal
//-----------------------------------------------------------------------------
class CPropRadiationCharger : public CPropChargerBase
{
public:
	DECLARE_CLASS( CPropRadiationCharger, CPropChargerBase );
	DECLARE_SERVERCLASS();

	CPropRadiationCharger()
	{
		m_flChargerRange = xen_radiation_charger_range.GetFloat();
		m_flChargerRate = xen_radiation_charger_rate.GetFloat();
		m_flChargerAmt = xen_radiation_charger_amt.GetFloat();
		m_pszSounds = EChargerSounds::CHARGING_SOUNDS_RADIATION;
		m_pszEffects = EChargerEffects::PARTICLE_EFFECTS_RADIATION;
	}

	virtual bool ShouldApplyEffect( CBlackMesaPlayer *pPlayer )
	{
		int nAmmo = pPlayer->GetAmmoCount( AMMO_URANIUM );
		bool bShouldApply = nAmmo < GetAmmoDef()->MaxCarry( AMMO_URANIUM );

		CBlackMesaBaseWeapon *pWeapon = pPlayer->GetActiveBlackMesaWeapon();
#ifdef _MSC_VER
		// Also counts as charging at full ammo while firing the tau or gluon gun.
		if ( pWeapon && pWeapon->GetPrimaryAmmoType() == AMMO_URANIUM && ( pPlayer->m_nButtons & IN_ATTACK ) )
			return true;
#else
		if ( !pWeapon )
			return bShouldApply;

		if ( pWeapon->GetPrimaryAmmoType() == AMMO_URANIUM && ( pPlayer->m_nButtons & IN_ATTACK ) )
			return true;
#endif

		return bShouldApply;
	}

	virtual void ApplyEffect( CBlackMesaPlayer *pPlayer )
	{
		// Same rounding as the armor crystal: 1 uranium every 0.1 s.
		pPlayer->GiveAmmo( Ceil2Int( m_flChargerRate / m_flChargerAmt * gpGlobals->frametime ), AMMO_URANIUM, true );
	}

	virtual void RemovePlayer( CBlackMesaPlayer *pPlayer )
	{
		if ( !pPlayer )
			return;

		BaseClass::RemovePlayer( pPlayer );
		pPlayer->SetRadiationChargeState( false );
	}

	virtual void AddPlayer( CBlackMesaPlayer *pPlayer )
	{
		if ( pPlayer )
		{
			BaseClass::AddPlayer( pPlayer );
			pPlayer->SetRadiationChargeState( true );
		}
	}

	virtual void OnStartCharging( CBlackMesaPlayer *pPlayer )
	{
		BaseClass::OnStartCharging( pPlayer );

		IGameEvent *event = gameeventmanager->CreateEvent( "item_pickup" );
		if ( event )
		{
			event->SetInt( "userid", pPlayer ? pPlayer->GetUserID() : 0 );
			event->SetInt( "ammoid", AMMO_URANIUM );
			event->SetInt( "weaponid", -1 );
			event->SetInt( "count", Floor2Int( m_flChargerAmt ) );
			gameeventmanager->FireEvent( event );
		}
	}
};

LINK_ENTITY_TO_CLASS( prop_charger_touch_trigger, CPropChargerTouchTrigger );
LINK_ENTITY_TO_CLASS( prop_hev_charger, CPropHevCharger );
LINK_ENTITY_TO_CLASS( prop_radiation_charger, CPropRadiationCharger );

BEGIN_DATADESC( CPropChargerBase )
	DEFINE_KEYFIELD( m_flChargerRange, FIELD_FLOAT, "radius" ),
	DEFINE_KEYFIELD( m_flChargerRate, FIELD_FLOAT, "chargerate" ),
	DEFINE_KEYFIELD( m_flChargerAmt, FIELD_FLOAT, "chargeamount" ),
	DEFINE_KEYFIELD( m_flWarmUpTime, FIELD_FLOAT, "warmuptime" ),
	DEFINE_KEYFIELD( m_flCoolDownTime, FIELD_FLOAT, "cooldowntime" ),
	DEFINE_KEYFIELD( m_WarmLightColor, FIELD_COLOR32, "warmlightcolor" ),
	DEFINE_KEYFIELD( m_CoolLightColor, FIELD_COLOR32, "coollightcolor" ),
	DEFINE_KEYFIELD( m_LightPosition, FIELD_VECTOR, "lightpos" ),
	DEFINE_KEYFIELD( m_flLightIntensity, FIELD_FLOAT, "lightintensity" ),
	DEFINE_KEYFIELD( m_flLightRange, FIELD_FLOAT, "lightrange" ),
	DEFINE_KEYFIELD( m_bPlayIdleSounds, FIELD_BOOLEAN, "bPlayIdleSounds" ),
	DEFINE_UTLVECTOR( m_hPlayers, FIELD_EHANDLE ),
	DEFINE_UTLVECTOR( m_hChargingPlayers, FIELD_EHANDLE ),
	DEFINE_FIELD( m_bChargingPlayers, FIELD_BOOLEAN ),
	DEFINE_OUTPUT( m_OnStartCharging, "OnStartCharging" ),
	DEFINE_OUTPUT( m_OnStopCharging, "OnStopCharging" ),
	DEFINE_OUTPUT( m_OnFinishedCharging, "OnFinishedCharging" ),
	DEFINE_THINKFUNC( ChargerThink ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CPropChargerBase, DT_PropChargerBase )
	SendPropFloat( SENDINFO( m_flWarmUpTime ), 0, SPROP_NOSCALE ),
	SendPropFloat( SENDINFO( m_flCoolDownTime ), 0, SPROP_NOSCALE ),
	SendPropInt( SENDINFO( m_WarmLightColor ), 32, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_CoolLightColor ), 32, SPROP_UNSIGNED ),
	SendPropBool( SENDINFO( m_bChargingPlayers ) ),
	SendPropVector( SENDINFO( m_LightPosition ), 8192 ),
	SendPropFloat( SENDINFO( m_flLightIntensity ), 0, SPROP_NOSCALE ),
	SendPropFloat( SENDINFO( m_flLightRange ), 0, SPROP_NOSCALE ),
	SendPropUtlVector( SENDINFO_UTLVECTOR( m_hChargingPlayers ), MAX_PLAYERS, SendPropEHandle( NULL, 0 ) ),
END_SEND_TABLE()

IMPLEMENT_SERVERCLASS_ST( CPropHevCharger, DT_PropHevCharger )
END_SEND_TABLE()

IMPLEMENT_SERVERCLASS_ST( CPropRadiationCharger, DT_PropRadiationCharger )
END_SEND_TABLE()

bool CPropChargerBase::ShouldApplyEffect( CBlackMesaPlayer *pPlayer )
{
	return false;
}

void CPropChargerBase::ApplyEffect( CBlackMesaPlayer *pPlayer )
{
}

bool CPropHevCharger::ShouldApplyEffect( CBlackMesaPlayer *pPlayer )
{
	bool bHasSuit = pPlayer->IsSuitEquipped();
	bool bNeedsArmor = pPlayer->ArmorValue() < pPlayer->GetMaxBattery();
	return bHasSuit && bNeedsArmor;
}
