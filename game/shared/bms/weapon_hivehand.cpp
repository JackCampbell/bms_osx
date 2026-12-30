//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Hivehand. Attack 1 fires homing hornets, attack 2 a fast unguided swarm (grenade_hornet.cpp).
//			Ammo refills by itself, also while another weapon is out.
//
//=============================================================================//

#include "cbase.h"
#include "bms_weapon_base.h"
#include "bms_shareddefs.h"
#include "npcevent.h"
#include "ammodef.h"
#include "in_buttons.h"

#ifndef CLIENT_DLL
#include "bms_player.h"
#include "bms_basedetenator.h"
#include "soundent.h"
#endif
#ifdef CLIENT_DLL
#include "c_bms_player.h"
#include "bms_viewmodel.h"
#include "vgui/ISurface.h"
#include <vgui_controls/Controls.h>
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifdef CLIENT_DLL
#define CWeapon_HiveHand C_Weapon_HiveHand
#endif

#ifndef CLIENT_DLL
extern ConVar sk_detenator_hornet_intial_speed;
#endif

// Seconds after a shot before refilling starts, then seconds per hornet. An empty gun (8) is full after 2 seconds.
ConVar sk_weapon_hivehand_plr_regen_attack_delay( "sk_weapon_hivehand_plr_regen_attack_delay", "0.5", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_weapon_hivehand_plr_regen_tick( "sk_weapon_hivehand_plr_regen_tick", "0.2", FCVAR_NOTIFY | FCVAR_REPLICATED );
// Attack 2 walks around a circle about 1.4 degrees off the aim point, one full turn per "phase" shots
ConVar sk_weapon_hivehand_plr_secondary_radius( "sk_weapon_hivehand_plr_secondary_radius", "0.025", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_weapon_hivehand_plr_secondary_phase( "sk_weapon_hivehand_plr_secondary_phase", "8", FCVAR_NOTIFY | FCVAR_REPLICATED, "", true, 1.0f, false, 0.0f );

class CWeapon_HiveHand : public CBlackMesaBaseWeapon
{
public:
	DECLARE_CLASS( CWeapon_HiveHand, CBlackMesaBaseWeapon );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();
	DECLARE_DATADESC();
	DECLARE_ACTTABLE();

	CWeapon_HiveHand()
	{
#ifndef CLIENT_DLL
		m_flRegenAmmoTimer = 0;
		m_iPhase = 0;
#endif
	}

	virtual void	Precache( void )
	{
#ifndef CLIENT_DLL
		UTIL_PrecacheOther( DetenatorIDToClassname( DETENATOR_HORNET ) );
#endif
		PrecacheParticleSystem( "weapon_hgun_vent_fire" );
		BaseClass::Precache();
	}

#ifdef CLIENT_DLL
	virtual bool	ShouldDrawCrosshair( void ) { return true; }

	virtual void	DrawCrosshair( void )
	{
		int iCenterX = ScreenWidth() / 2;
		int iCenterY = ScreenHeight() / 2;

		for ( int iAngle = 45; iAngle < 360; iAngle += 90 )
		{
			float flRadians = DEG2RAD( iAngle );
			float flCos = cos( flRadians );
			float flSin = sin( flRadians );

#ifdef _MSC_VER
			vgui::surface()->DrawLine(
				std::floor( flCos * 14.0f + iCenterX + 0.5f ),
				std::floor( flSin * 14.0f + iCenterY + 0.5f ),
				std::floor( flCos * 22.0f + iCenterX + 0.5f ),
				std::floor( flSin * 22.0f + iCenterY + 0.5f ) );
#else
			int x1 = std::floor( flCos * 14.0f + iCenterX + 0.5f );
			int y1 = std::floor( flSin * 14.0f + iCenterY + 0.5f );
			int x2 = std::floor( flCos * 22.0f + iCenterX + 0.5f );
			int y2 = std::floor( flSin * 22.0f + iCenterY + 0.5f );
			vgui::surface()->DrawLine( x1, y1, x2, y2 );
#endif
		}
	}

	virtual void	DoViewModelMuzzleEffects( CBlackMesaViewModel *pViewModel )
	{
		BaseClass::DoViewModelMuzzleEffects( pViewModel );

		int iAttachment = LookupAttachment( "organL02" );
		if ( iAttachment >= 0 )
		{
			DispatchParticleEffect( "weapon_hgun_vent_fire", PATTACH_POINT_FOLLOW, pViewModel, iAttachment, false );
		}

		iAttachment = LookupAttachment( "organR02" );
		if ( iAttachment >= 0 )
		{
			DispatchParticleEffect( "weapon_hgun_vent_fire", PATTACH_POINT_FOLLOW, pViewModel, iAttachment, false );
		}
	}
#endif

	virtual int		GetWeaponID( void ) const;

	virtual float	GetWeaponFov( void ) const
	{
		if ( GetActivity() == ACT_VM_PICKUP )
			return 75.0f;								// wider view while the pickup animation plays

		return BaseClass::GetWeaponFov();
	}

#ifndef CLIENT_DLL
	virtual bool	Deploy( void )
	{
		if ( BaseClass::Deploy() )
		{
			WeaponSound( SPECIAL1 );
			SetThink( NULL );
			return true;
		}

		return false;
	}
#endif

	virtual bool	Holster( CBaseCombatWeapon *pSwitchingTo = NULL )
	{
		bool bRet = BaseClass::Holster( pSwitchingTo );
		if ( bRet )
		{
			CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
			if ( pPlayer )
			{
#ifndef CLIENT_DLL
				SetThink( &CWeapon_HiveHand::RegenAmmoThink );
				SetNextThink( m_flRegenAmmoTimer );
#endif

				StopSound( pPlayer->entindex(), "weapon_hivehand.Pickup" );
				StopSound( pPlayer->entindex(), "weapon_hivehand.BackgroundLoop" );
			}
		}

		return bRet;
	}

#ifndef CLIENT_DLL
	virtual void	Operator_HandleAnimEvent( animevent_t *pEvent, CBaseCombatCharacter *pOperator )
	{
		switch ( pEvent->Event() )
		{
		// Event 3005 in the pickup animation. Story hook: the living NPC a map names "GRD02_HiveHand" gets to comment.
		case EVENT_WEAPON_THROW:
			{
				CBaseEntity *pGrunt = gEntList.FindEntityByName( NULL, "GRD02_HiveHand" );
				if ( pGrunt && pGrunt->IsAlive() )
				{
					variant_t value;
					value.SetString( AllocPooledString( "hivegoatse:1" ) );
					pGrunt->AcceptInput( "AddContext", this, this, value, 0 );
					pGrunt->DispatchResponse( "TLK_IDLE" );
				}
			}
			break;

		default:
			BaseClass::Operator_HandleAnimEvent( pEvent, pOperator );
			break;
		}
	}
#endif

#ifndef CLIENT_DLL
	void			RegenAmmo( void )
	{
		if ( m_iPrimaryAmmoType != -1 )
		{
			CBasePlayer *pPlayer = ToBasePlayer( GetOwnerEntity() );
			if ( pPlayer )
			{
				int nMaxCarry = GetAmmoDef()->MaxCarry( GetPrimaryAmmoType() );
				if ( pPlayer->GetAmmoCount( GetPrimaryAmmoType() ) >= nMaxCarry )
				{
					SetThink( NULL );
					return;
				}

				if ( m_flRegenAmmoTimer >= gpGlobals->curtime )
					return;

#ifndef CLIENT_DLL
				pPlayer->GiveAmmo( 1, GetPrimaryAmmoType(), true );
#endif
				m_flRegenAmmoTimer = gpGlobals->curtime + sk_weapon_hivehand_plr_regen_tick.GetFloat();
			}
		}
	}

	void			RegenAmmoThink( void )
	{
		RegenAmmo();
		SetNextThink( m_flRegenAmmoTimer );
	}
#endif

	void			HornetAttack( WeaponAttackMode_t mode )
	{
#ifdef CLIENT_DLL
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( !pPlayer )
			return;

		if ( mode == WEAPON_ATTACK_PRIMARY )
		{
			m_bHoldingAttack1Button = true;
		}
		else
		{
			m_bHoldingAttack2Button = true;
		}
		SendWeaponAnim( ( mode == WEAPON_ATTACK_SECONDARY ) ? ACT_VM_SECONDARYATTACK : ACT_VM_PRIMARYATTACK );

		float flFireRate = GetFireRate( mode );
		SetNextPrimaryAttack( gpGlobals->curtime + flFireRate, false );
		SetNextSecondaryAttack( gpGlobals->curtime + flFireRate, false );
		pPlayer->DoAnimationEvent( PLAYERANIMEVENT_ATTACK_PRIMARY );
		WeaponSound( SINGLE );
		AddViewKick( mode, 1.0f );
#else
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( !pPlayer )
			return;

		SetHoldingAttackButton( mode );

		bool bSecondary = ( mode == WEAPON_ATTACK_SECONDARY );
		SendWeaponAnim( bSecondary ? ACT_VM_SECONDARYATTACK : ACT_VM_PRIMARYATTACK );

		float flFireRate = GetFireRate( mode );
		SetNextPrimaryAttack( gpGlobals->curtime + flFireRate, false );
		SetNextSecondaryAttack( gpGlobals->curtime + flFireRate, false );

		pPlayer->DoAnimationEvent( PLAYERANIMEVENT_ATTACK_PRIMARY );
#ifndef CLIENT_DLL
		pPlayer->m_PainSoundTimer.Invalidate();
#endif

		Vector vecSrc = pPlayer->EyePosition();
		QAngle angAim;
#ifndef CLIENT_DLL
		pPlayer->GetAimAngles( angAim );
#else
		angAim = pPlayer->EyeAngles();
#endif
		Vector vecForward;
		AngleVectors( angAim, &vecForward, NULL, NULL );

		if ( bSecondary )
		{
			int nPhases = sk_weapon_hivehand_plr_secondary_phase.GetInt();
			float flPhase = clamp( (float)m_iPhase / (float)nPhases, 0.0f, 1.0f );
			float flSin, flCos;
			SinCos( 2.0 * M_PI * flPhase, &flSin, &flCos );

			QAngle angForward;
			VectorAngles( vecForward, angForward );

			float flRadius = sk_weapon_hivehand_plr_secondary_radius.GetFloat();
			Vector vecRotated;
			Vector vecOffset( 0.0f, flCos, flSin );
			VectorRotate( vecOffset, angForward, vecRotated );
			VectorMA( vecForward, flRadius, vecRotated, vecForward );
			VectorNormalize( vecForward );

			m_iPhase = ( m_iPhase + 1 ) % nPhases;
		}

#ifndef CLIENT_DLL
		CTraceFilterSkipTwoEntities filter( pPlayer, this, COLLISION_GROUP_NONE );
		trace_t tr;
		UTIL_TraceLine( vecSrc, vecSrc + vecForward * MAX_TRACE_LENGTH, MASK_SHOT & ~CONTENTS_WINDOW, &filter, &tr );

		float flSpeed = sk_detenator_hornet_intial_speed.GetFloat();
		CBlackMesaBaseDetonator *pHornet = CBlackMesaBaseDetonator::Create( DETENATOR_HORNET, tr.endpos, flSpeed, GetOwner(), NULL );
		if ( pHornet )
		{
			if ( bSecondary )
			{
				variant_t angleVariant;
				angleVariant.SetFloat( RandomFloat( -M_PI, M_PI ) );

				variant_t noiseVariant;
				noiseVariant.SetFloat( RandomFloat( 0.0f, 0.4375f ) );

				// The swarm inputs replace the launch speed with the sk_hornet_swarm_* speeds
				pHornet->AcceptInput( "DisableSeeking", this, this, variant_t(), 0 );
				pHornet->AcceptInput( "SetSwarmingWithStartingAngle", this, this, angleVariant, 0 );
				pHornet->AcceptInput( "SetSwarmingWithNoiseFactor", this, this, noiseVariant, 0 );
			}

			pPlayer->RemoveAmmo( 1, GetPrimaryAmmoType() );
			CSoundEnt::InsertSound( SOUND_COMBAT, GetOwner()->GetAbsOrigin(), GetShotSoundRadius(), 0.1f, GetOwner() );
		}
#endif

		m_flRegenAmmoTimer = gpGlobals->curtime + sk_weapon_hivehand_plr_regen_attack_delay.GetFloat();	// every shot restarts the wait

		WeaponSound( SINGLE );
		AddViewKick( mode, 1.0f );
#ifndef CLIENT_DLL
		pPlayer->OnMyWeaponFired( this );
#endif
#endif
	}

	virtual void	ItemPostFrame( void )
	{
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( !pPlayer )
			return;

		int nButtons = pPlayer->m_nButtons;
		if ( nButtons )
		{
			ResetFidgetTime();
		}

		if ( gpGlobals->curtime > m_flNextPrimaryAttack )
		{
			if ( pPlayer->GetAmmoCount( GetPrimaryAmmoType() ) > 0 )
			{
				if ( nButtons & IN_ATTACK )
				{
					HornetAttack( WEAPON_ATTACK_PRIMARY );
					return;
				}

				if ( nButtons & IN_ATTACK2 )
				{
					HornetAttack( WEAPON_ATTACK_SECONDARY );
					return;
				}
			}
		}

#ifndef CLIENT_DLL
		RegenAmmo();
#endif
		WeaponIdle();
	}

#ifndef CLIENT_DLL
private:
	int				m_iPhase;							// next position on the attack 2 circle
	float			m_flRegenAmmoTimer;
#endif
};

IMPLEMENT_NETWORKCLASS_ALIASED( Weapon_HiveHand, DT_Weapon_HiveHand )

acttable_t	CWeapon_HiveHand::m_acttable[] = 
{
	{ ACT_MP_STAND_IDLE,               ACT_BMMP_IDLE_HIVEHAND,              false },
	{ ACT_MP_RUN,                      ACT_BMMP_RUN_HIVEHAND,               false },
	{ ACT_MP_CROUCH_IDLE,              ACT_BMMP_IDLE_CROUCH_HIVEHAND,       false },
	{ ACT_MP_CROUCHWALK,               ACT_BMMP_WALK_CROUCH_HIVEHAND,       false },
	{ ACT_MP_GESTURE_RANGE_ATTACK,     ACT_BMMP_GESTURE_RANGE_ATTACK_HIVEHAND, false },
	{ ACT_MP_JUMP,                     ACT_BMMP_JUMP_HIVEHAND,              false },
	{ ACT_MP_JUMP_START,               ACT_BMMP_JUMP_START_HIVEHAND,        false },
	{ ACT_MP_JUMP_FLOAT,               ACT_BMMP_JUMP_FLOAT_HIVEHAND,        false },
	{ ACT_MP_JUMP_LAND,                ACT_BMMP_JUMP_LAND,                  false },
	{ ACT_MP_SWIM,                     ACT_BMMP_SWIM_HIVEHAND,              false },
};

IMPLEMENT_ACTTABLE( CWeapon_HiveHand );

BEGIN_DATADESC( CWeapon_HiveHand )
#ifndef CLIENT_DLL
	DEFINE_THINKFUNC( RegenAmmoThink ),
	DEFINE_FIELD( m_iPhase, FIELD_INTEGER ),
	DEFINE_FIELD( m_flRegenAmmoTimer, FIELD_TIME ),
#endif
END_DATADESC()

BEGIN_NETWORK_TABLE( CWeapon_HiveHand, DT_Weapon_HiveHand )
END_NETWORK_TABLE()

#ifdef CLIENT_DLL
BEGIN_PREDICTION_DATA( CWeapon_HiveHand )
END_PREDICTION_DATA()
#endif

LINK_ENTITY_TO_CLASS( weapon_hivehand, CWeapon_HiveHand );

int CWeapon_HiveHand::GetWeaponID( void ) const
{
	return WEAPON_HIVEHAND;
}
