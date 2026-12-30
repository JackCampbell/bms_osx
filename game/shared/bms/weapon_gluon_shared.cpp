//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Gluon gun code shared by both sides: firing states and the beam trace.
//			Damage and ammo are in game/server/bms/weapon_gluon.cpp, the beam drawing in
//			game/client/bms/init_0237_cl_gluon_awesome_dlight.cpp.
//
//=============================================================================//

#include "cbase.h"
#include "weapon_gluon_shared.h"
#include "bms_shareddefs.h"
#include "in_buttons.h"
#include "particle_parse.h"
#include "utlstring.h"

#ifndef CLIENT_DLL
#include "bms_player.h"
#endif
#ifdef CLIENT_DLL
#include "c_bms_player.h"
#include "bms_viewmodel.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_weapon_gluon_plr_dmg_per_tick( "sk_weapon_gluon_plr_dmg_per_tick", "15", FCVAR_NOTIFY | FCVAR_REPLICATED );	// shipped: 23 (skill.cfg)
ConVar sk_weapon_gluon_plr_dmg_tick( "sk_weapon_gluon_plr_dmg_tick", "0.2", FCVAR_NOTIFY | FCVAR_REPLICATED );	// seconds; shipped: 0.1, so 230 damage per second
// Degrees. Only moves the drawn beam end and sizes the crosshair; the damage beam goes exactly where you aim.
ConVar sk_weapon_gluon_plr_spread( "sk_weapon_gluon_plr_spread", "1.5 1.5", FCVAR_NOTIFY | FCVAR_REPLICATED | FCVAR_VECTOR_ANGLES );

int CWeapon_Gluon::GetWeaponID( void ) const
{
	return WEAPON_GLUON;
}

IMPLEMENT_NETWORKCLASS_ALIASED( Weapon_Gluon, DT_Weapon_Gluon )

acttable_t	CWeapon_Gluon::m_acttable[] = 
{
	{ ACT_MP_STAND_IDLE,               ACT_BMMP_IDLE_GLUON,                 false },
	{ ACT_MP_RUN,                      ACT_BMMP_RUN_GLUON,                  false },
	{ ACT_MP_CROUCH_IDLE,              ACT_BMMP_IDLE_CROUCH_GLUON,          false },
	{ ACT_MP_CROUCHWALK,               ACT_BMMP_WALK_CROUCH_GLUON,          false },
	{ ACT_MP_GESTURE_RANGE_ATTACK,     ACT_BMMP_GESTURE_RANGE_ATTACK_GLUON, false },
	{ ACT_MP_JUMP,                     ACT_BMMP_JUMP_GLUON,                 false },
	{ ACT_MP_JUMP_START,               ACT_BMMP_JUMP_START_GLUON,           false },
	{ ACT_MP_JUMP_FLOAT,               ACT_BMMP_JUMP_FLOAT_GLUON,           false },
	{ ACT_MP_JUMP_LAND,                ACT_BMMP_JUMP_LAND,                  false },
	{ ACT_MP_SWIM,                     ACT_BMMP_SWIM_GLUON,                 false },
};

IMPLEMENT_ACTTABLE( CWeapon_Gluon );

BEGIN_DATADESC( CWeapon_Gluon )
END_DATADESC()

BEGIN_NETWORK_TABLE( CWeapon_Gluon, DT_Weapon_Gluon )
#ifndef CLIENT_DLL
	SendPropInt( SENDINFO( m_iFiringState ) ),
	SendPropFloat( SENDINFO( m_flStartFireTime ) ),
	SendPropBool( SENDINFO( m_bHitSomething ) ),
	SendPropBool( SENDINFO( m_bIsChargedByRadiation ) ),
#else
	RecvPropInt( RECVINFO( m_iFiringState ) ),
	RecvPropFloat( RECVINFO( m_flStartFireTime ) ),
	RecvPropBool( RECVINFO( m_bHitSomething ) ),
	RecvPropBool( RECVINFO( m_bIsChargedByRadiation ) ),
#endif
END_NETWORK_TABLE()

#ifdef CLIENT_DLL
BEGIN_PREDICTION_DATA( CWeapon_Gluon )
	DEFINE_FIELD( m_iFiringState, FIELD_INTEGER ),
	DEFINE_FIELD( m_flStartFireTime, FIELD_FLOAT ),
END_PREDICTION_DATA()
#endif

LINK_ENTITY_TO_CLASS( weapon_gluon, CWeapon_Gluon );

const Vector &CWeapon_Gluon::GetBulletSpread( WeaponAttackMode_t mode ) const
{
	// Read once on the first call, so changing the cvar needs a game restart
	static Vector vecBulletSpread = sk_weapon_gluon_plr_spread.GetVector();
	return vecBulletSpread;
}

void CWeapon_Gluon::PrimaryAttack( void )
{
	CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
	if ( !pPlayer || pPlayer->GetWaterLevel() == WL_Eyes || !HasPrimaryAmmo() )
	{
		CancelPrimaryAttack();
		WeaponSound( EMPTY );
		SetWeaponIdleTime( gpGlobals->curtime );
		SetNextPrimaryAttack( gpGlobals->curtime + 0.25f, false );
		return;
	}

	switch ( m_iFiringState )
	{
	case GLUON_FIRE_OFF:
		SendWeaponAnim( GetPrimaryAttackActivity() );
		SetWeaponIdleTime( gpGlobals->curtime + 0.1f );
		WeaponSound( SPECIAL1 );
		m_iFiringState = GLUON_FIRE_STARTUP;
		m_flStartFireTime = gpGlobals->curtime;
		m_flNextDamageTime = 0.0f;
		ResetGluonAmmo();
#ifndef CLIENT_DLL
		m_bHitSomething = false;
#endif
		break;

	case GLUON_FIRE_STARTUP:
		if ( m_flStartFireTime + 0.1f <= gpGlobals->curtime )	// spin-up before the beam starts
		{
			Vector vecSrc = pPlayer->EyePosition();
			QAngle angAim;
			pPlayer->GetAimAngles( angAim );
			Vector vecForward;
			AngleVectors( angAim, &vecForward, NULL, NULL );

			RandomSeed( GetPredictionRandomSeed( true ) & 255 );
			pPlayer->ViewPunch( QAngle( SharedRandomFloat( "gluonrecoil", 1.0f, 1.5f ), RandomFloat( -1.5f, -1.0f ), 0.0f ) );

			UTIL_ScreenShake( vecSrc, 10.0f, 25.0f, 0.5f, 128.0f, SHAKE_START );

			m_iFiringState = GLUON_FIRE_CHARGING;
			m_flNextDamageTime = 0.0f;
			TakeGluonAmmo();
		}
		break;

	case GLUON_FIRE_CHARGING:
		if ( !FireGluonBeam() )
		{
			CancelPrimaryAttack();
		}
		else
		{
#ifndef CLIENT_DLL
			pPlayer->OnMyWeaponFired( this );
#endif
		}
		TakeGluonAmmo();
		break;
	}
}

void CWeapon_Gluon::Precache( void )
{
	PrecacheGluonParticleWithCharge( "gluon_beam_burst" );
	PrecacheGluonParticleWithCharge( "gluon_beam_burst_glow" );
	PrecacheGluonParticleWithCharge( "gluon_beam_end" );
	PrecacheGluonParticleWithCharge( "gluon_beam_end_small_particles" );
	PrecacheGluonParticleWithCharge( "gluon_beam_fake_ray" );
	PrecacheGluonParticleWithCharge( "gluon_beam_forward" );
	PrecacheGluonParticleWithCharge( "gluon_beam_magic_flies" );
	PrecacheGluonParticleWithCharge( "gluon_beam_startup" );
	PrecacheGluonParticleWithCharge( "gluon_beam_startup_glow" );
	PrecacheGluonParticleWithCharge( "gluon_beam_startup_glow_bits" );
	PrecacheGluonParticleWithCharge( "gluon_beam_startup_sparkle" );
	PrecacheGluonParticleWithCharge( "gluon_beam_startup_warp" );
	PrecacheGluonParticle( "gloun_entburst" );
	PrecacheGluonParticle( "gloun_zap" );
	PrecacheParticleSystem( "gluon_supercharge" );

	PrecacheModel( "models/weapons/w_egon.mdl" );
	PrecacheModel( "models/weapons/w_egon_pickup.mdl" );
	PrecacheModel( "models/weapons/w_egon_pickup_mp.mdl" );

	PrecacheMaterial( "effects/gluon_glow_trail" );
	PrecacheMaterial( "effects/gluon_burn_trail" );

	BaseClass::Precache();
}

void CWeapon_Gluon::Drop( const Vector &vecVelocity )
{
	CancelPrimaryAttack();
	BaseClass::Drop( vecVelocity );
}

bool CWeapon_Gluon::Holster( CBaseCombatWeapon *pSwitchingTo )
{
	CancelPrimaryAttack();
	return BaseClass::Holster( pSwitchingTo );
}

void CWeapon_Gluon::ItemPostFrame( void )
{
	CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
	if ( !pPlayer )
	{
		CancelPrimaryAttack();
		return;
	}

	if ( pPlayer->m_afButtonReleased & IN_ATTACK )
	{
		CancelPrimaryAttack();
	}

#ifndef CLIENT_DLL
	// The radiation charge only changes the particle effects. It adds no damage.
	SetRadiationChargeState( pPlayer->GetRadiationChargeState() );
#endif

	BaseClass::ItemPostFrame();
}

void CWeapon_Gluon::PrecacheGluonParticle( const char *pszName )
{
	PrecacheParticleSystem( pszName );
	PrecacheParticleSystem( ( CUtlString( "" ) + pszName + "_thirdperson" ).Get() );
}

void CWeapon_Gluon::PrecacheGluonParticleWithCharge( const char *pszName )
{
	PrecacheParticleSystem( pszName );
	PrecacheParticleSystem( ( CUtlString( "" ) + pszName + "_thirdperson" ).Get() );
	PrecacheParticleSystem( ( CUtlString( "" ) + pszName + "_supercharge" ).Get() );
}

void CWeapon_Gluon::CancelPrimaryAttack( void )
{
	if ( m_iFiringState == GLUON_FIRE_OFF )
		return;

	StopWeaponSound( SPECIAL1 );
	WeaponSound( SPECIAL2 );
	SetWeaponIdleTime( gpGlobals->curtime );
	SetNextPrimaryAttack( gpGlobals->curtime + 0.25f, false );
	m_iFiringState = GLUON_FIRE_OFF;
	m_bHitSomething = false;
	m_flNextDamageTime = 0.0f;
	CancelPrimaryAttack_DLL();
}

bool CWeapon_Gluon::IsFireState( int iState ) const
{
	return m_iFiringState == iState;
}

bool CWeapon_Gluon::FireGluonBeam( void )
{
	CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
	if ( !pPlayer )
		return false;

	FireGluonBeam_DLL( pPlayer );
	return true;
}

void CWeapon_Gluon::WeaponPerformGluonTrace( CBlackMesaPlayer *pPlayer, trace_t &tr )
{
	Vector vecSrc;
	vecSrc = pPlayer->Weapon_ShootPosition();
	QAngle angAim;
	pPlayer->GetAimAngles( angAim );

	Vector vecForward, vecRight, vecUp;
	AngleVectors( angAim, &vecForward, &vecRight, &vecUp );

	WeaponPerformGluonTrace_DLL( vecForward, vecRight, vecUp );

	// Dead code: this spread is never applied to the trace
	Vector vecSpread = sk_weapon_gluon_plr_spread.GetVector();
	vecSpread *= 0.5f;

	CTraceFilterSkipTwoEntities filter( pPlayer, this, COLLISION_GROUP_NONE );
	UTIL_TraceLine( vecSrc, vecSrc + vecForward * MAX_TRACE_LENGTH, MASK_SHOT, &filter, &tr );
}
