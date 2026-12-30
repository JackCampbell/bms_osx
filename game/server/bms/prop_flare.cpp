//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Road flare the player can light, carry and set things on fire with. Use lights and lifts it.
//			Burns 30 s and can't be lit again. Water doesn't put it out.
//
//=============================================================================//

#include "cbase.h"
#include "props.h"
#include "eventqueue.h"
#include "particle_parse.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Angles it is held at while carried, degrees
static ConVar prop_flare_pitch( "prop_flare_pitch", "45", FCVAR_CHEAT );
static ConVar prop_flare_yaw( "prop_flare_yaw", "55", FCVAR_CHEAT );
static ConVar prop_flare_roll( "prop_flare_roll", "45", FCVAR_CHEAT );

#define SF_FLARE_INFINITE	0x00080000					// never burns out

class CProp_Flare : public CPhysicsProp
{
public:
	DECLARE_CLASS( CProp_Flare, CPhysicsProp );
	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();

	CProp_Flare()
	{
		m_bUsedOnce = false;
		m_bUnderwater = false;
		m_bActive = false;
		m_bInfinite = false;
	}

	virtual int ObjectCaps( void )
	{
		return BaseClass::ObjectCaps() | FCAP_USE_IN_RADIUS;
	}

	virtual void Precache( void )
	{
		PrecacheParticleSystem( "prop_flare_fire" );
		PrecacheParticleSystem( "prop_flare_smoke" );
		PrecacheScriptSound( "prop_flare.Burn" );

		if ( GetModelName() == NULL_STRING )
		{
			SetModelName( AllocPooledString( "models/props_junk/flare.mdl" ) );
		}

		BaseClass::Precache();
	}

	virtual void Spawn( void )
	{
		BaseClass::Spawn();
		m_bInfinite = HasSpawnFlags( SF_FLARE_INFINITE );
	}

	virtual void UpdateOnRemove( void )
	{
		AcceptInput( "TurnOff", NULL, NULL, variant_t(), 0 );

		BaseClass::UpdateOnRemove();
	}

	virtual void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
	{
		if ( pActivator && pActivator->IsPlayer() )
		{
			AcceptInput( "TurnOn", pActivator, pCaller, variant_t(), 0 );
		}

		BaseClass::Use( pActivator, pCaller, useType, value );
	}

	virtual unsigned int PhysicsSolidMaskForEntity( void ) const;
	virtual bool HasPreferredCarryAnglesForPlayer( CBasePlayer *pPlayer );
	virtual QAngle PreferredCarryAngles( void );

	void FlareTouch( CBaseEntity *pOther )
	{
		if ( !pOther )
			return;

		CBaseAnimating *pAnimating = pOther->GetBaseAnimating();
		if ( !pAnimating || pAnimating->m_takedamage == DAMAGE_NO )
			return;

		// 30 s of fire. The second argument means NPCs only, so props and players don't catch fire.
		pAnimating->Ignite( 30.0f, true, 0.0f, false );

		if ( m_hActivator.Get() )
		{
			// Read by the BMS_KILL_IT_WITH_FIRE achievement (bms_achievements.cpp).
			pAnimating->AddContext( UTIL_VarArgs( "ignitedby:%s", m_hActivator->GetClassname() ) );
		}
	}

	void FlareThink( void )
	{
		if ( GetWaterLevel() > WL_NotInWater )
		{
			Vector vecFuse;
			if ( GetAttachment( "fuse", vecFuse ) )
			{
				UTIL_Bubbles( vecFuse - Vector( 2, 2, 2 ), vecFuse + Vector( 2, 2, 2 ), 1 );
			}

			if ( !m_bUnderwater )
				m_bUnderwater = true;
		}
		else
		{
			if ( m_bUnderwater )
				m_bUnderwater = false;
		}

		SetNextThink( gpGlobals->curtime + gpGlobals->interval_per_tick );
	}

	void InputTurnOn( inputdata_t &inputdata )
	{
		if ( m_bUsedOnce )
			return;

		AddFlag( FL_ONFIRE );
		m_bActive = true;
		m_bUsedOnce = true;
		m_hActivator = inputdata.pActivator;

		SetTouch( &CProp_Flare::FlareTouch );
		SetThink( &CProp_Flare::FlareThink );
		SetNextThink( gpGlobals->curtime );

		if ( !m_bInfinite )
		{
			g_EventQueue.AddEvent( this, "TurnOff", 30.0f, NULL, NULL );
		}
	}

	void InputTurnOff( inputdata_t &inputdata )
	{
		RemoveFlag( FL_ONFIRE );
		m_bActive = false;
		m_nSkin = 1;									// burnt out look

		SetTouch( NULL );
		SetThink( NULL );
		SetNextThink( TICK_NEVER_THINK );
	}

private:
	EHANDLE				m_hActivator;
	bool				m_bUsedOnce;
	bool				m_bInfinite;
	CNetworkVar( bool, m_bUnderwater );
	CNetworkVar( bool, m_bActive );
};

BEGIN_DATADESC( CProp_Flare )
	DEFINE_FIELD( m_hActivator, FIELD_EHANDLE ),
	DEFINE_FIELD( m_bUsedOnce, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bUnderwater, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bActive, FIELD_BOOLEAN ),

	DEFINE_ENTITYFUNC( FlareTouch ),
	DEFINE_THINKFUNC( FlareThink ),

	DEFINE_INPUTFUNC( FIELD_VOID, "TurnOn", InputTurnOn ),
	DEFINE_INPUTFUNC( FIELD_VOID, "TurnOff", InputTurnOff ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CProp_Flare, DT_Prop_Flare )
	SendPropBool( SENDINFO( m_bUnderwater ) ),
	SendPropBool( SENDINFO( m_bActive ) ),
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( prop_flare, CProp_Flare );

unsigned int CProp_Flare::PhysicsSolidMaskForEntity( void ) const
{
	return MASK_NPCSOLID;
}

bool CProp_Flare::HasPreferredCarryAnglesForPlayer( CBasePlayer *pPlayer )
{
	return true;
}

QAngle CProp_Flare::PreferredCarryAngles( void )
{
	return QAngle( prop_flare_pitch.GetFloat(), prop_flare_yaw.GetFloat(), prop_flare_roll.GetFloat() );
}
