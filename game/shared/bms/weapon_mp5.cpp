//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: MP5 with grenade launcher. Attack 2 fires a grenade_mp5_contact that explodes on touch.
//			shipped: clip 30 (45 in multiplayer), 8 damage per 0.1 s, NPC 4 damage (weapon_mp5.dmx)
//
//=============================================================================//

#include "cbase.h"
#include "bms_weapon_base.h"
#include "bms_shareddefs.h"
#include "npcevent.h"

#ifndef CLIENT_DLL
#include "ai_basenpc.h"
#include "bms_player.h"
#include "bms_basedetenator.h"
#include "soundent.h"
#else
#include "c_bms_player.h"
#include "vgui/ISurface.h"
#include "vgui_controls/Controls.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifdef CLIENT_DLL
#define CWeapon_MP5 C_Weapon_MP5
#endif

#ifndef CLIENT_DLL
extern ConVar sk_detenator_mp5_airspeed;
#endif

class CWeapon_MP5 : public CBlackMesaBaseWeapon
{
public:
	DECLARE_CLASS( CWeapon_MP5, CBlackMesaBaseWeapon );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();
	DECLARE_DATADESC();
	DECLARE_ACTTABLE();

	CWeapon_MP5()
	{
		m_bFiresUnderwater = false;
		m_bAltFiresUnderwater = false;
		// NPC firing range in units
		m_fMaxRange1 = 2048.0f;
	}

#ifndef CLIENT_DLL
	virtual void	Precache( void )
	{
		UTIL_PrecacheOther( DetenatorIDToClassname( DETENATOR_MP5_CONTACT ) );
		BaseClass::Precache();
	}
#endif

	virtual int		GetWeaponID( void ) const;
#ifndef CLIENT_DLL
	virtual int		CapabilitiesGet( void );
#endif
	virtual Activity GetReloadActivity( void );

#ifdef CLIENT_DLL
	virtual void	DrawCrosshair( void )
	{
		C_BlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( !pPlayer )
			return;

		WeaponAttackMode_t mode = GetCurrentAttackMode();
		const Vector &vecSpread = GetBulletSpread( mode );
#ifdef _MSC_VER
		float flSpreadX = vecSpread.x;
		int iSpreadX = std::floor( RAD2DEG( ::asin( (double)flSpreadX ) ) * ScreenWidth() / pPlayer->GetDefaultFOV() + 0.5f );
		float flSpreadY = vecSpread.y;
		int iSpreadY = std::floor( RAD2DEG( ::asin( (double)flSpreadY ) ) * ScreenWidth() / pPlayer->GetDefaultFOV() + 0.5f );
#else
		int iSpreadX = std::floor( ScreenWidth() * RAD2DEG( asin( vecSpread.x ) ) / pPlayer->GetDefaultFOV() + 0.5f );
		int iSpreadY = std::floor( ScreenWidth() * RAD2DEG( asin( vecSpread.y ) ) / pPlayer->GetDefaultFOV() + 0.5f );
#endif
		int iLength = MIN( XRES( 2 ), YRES( 2 ) );
		int iCenterX = ScreenWidth() / 2;
		int iCenterY = ScreenHeight() / 2;

		for ( int i = 0; i < 360; i += 90 )
		{
			float flCos = cos( DEG2RAD( i ) );
			float flSin = sin( DEG2RAD( i ) );
			int x0 = std::floor( iSpreadX * flCos + iCenterX + 0.5f );
			int y0 = std::floor( iSpreadY * flSin + iCenterY + 0.5f );
			int x1 = std::floor( ( iSpreadX + iLength ) * flCos + iCenterX + 0.5f );
			int y1 = std::floor( ( iSpreadY + iLength ) * flSin + iCenterY + 0.5f );
			vgui::surface()->DrawLine( x0, y0, x1, y1 );
		}

		int iDotSize = MIN( XRES( 1 ), YRES( 1 ) );
		vgui::surface()->DrawFilledRect( iCenterX, iCenterY, iCenterX + iDotSize, iCenterY + iDotSize );
	}
#endif

	virtual bool	Reload( void )
	{
		return BaseClass::Reload();
	}

	virtual void	SecondaryAttack( void )
	{
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( !pPlayer )
			return;

		pPlayer->DoAnimationEvent( PLAYERANIMEVENT_ATTACK_PRIMARY );
#ifndef CLIENT_DLL
		LaunchGrenade( pPlayer );
		pPlayer->m_PainSoundTimer.Invalidate();
#endif

		m_bHoldingAttack2Button = true;
		SendWeaponAnimResetAttack( ACT_VM_SECONDARYATTACK, GetFireRate( WEAPON_ATTACK_SECONDARY ) );
		WeaponSound( WPN_DOUBLE );
#ifndef CLIENT_DLL
		AddViewKick( WEAPON_ATTACK_SECONDARY, 1.0f );
#endif
	}

#ifdef CLIENT_DLL
	virtual bool	OnFireEvent( C_BaseViewModel *pViewModel, const Vector &origin, const QAngle &angles, int event, const char *options )
	{
		return BaseClass::OnFireEvent( pViewModel, origin, angles, event, options );
	}
#endif

#ifndef CLIENT_DLL
	virtual void	Operator_HandleAnimEvent( animevent_t *pEvent, CBaseCombatCharacter *pOperator )
	{
		switch ( pEvent->Event() )
		{
		// 3103, sent by NPC animations and by ai_basemarine.cpp. Players launch from SecondaryAttack() instead.
		case EVENT_WEAPON_AR2_ALTFIRE:
			LaunchGrenade( pOperator );
			break;
		default:
			break;
		}
		BaseClass::Operator_HandleAnimEvent( pEvent, pOperator );
#line 134
	}

	void			LaunchGrenade( CBaseCombatCharacter *pOwner )
	{
		float flSpeed = sk_detenator_mp5_airspeed.GetFloat();

		QAngle angAim;
		pOwner->GetAimAngles( angAim );

		Vector vecForward, vecUp;
		AngleVectors( angAim, &vecForward, NULL, &vecUp );

		Vector vecVelocity = vecForward * flSpeed;
		AngularImpulse angImpulse( 750.0f, RandomFloat( -750.0f, 750.0f ), 0.0f );

		if ( pOwner->IsPlayer() )
		{
			CBlackMesaBaseDetonator::Create( DETENATOR_MP5_CONTACT, vecVelocity, angImpulse, pOwner, NULL, CBlackMesaBaseDetonator::DETONATOR_THROW_ORIGIN_DEFAULT );
			CSoundEnt::InsertSound( SOUND_DANGER | SOUND_CONTEXT_GUNFIRE | SOUND_CONTEXT_PLAYER_VEHICLE | 0x40000000, pOwner->GetAbsOrigin(), flSpeed, 0.0625f, pOwner, SOUNDENT_CHANNEL_WEAPON );
		}
		else if ( pOwner->IsNPC() )
		{
			if ( pOwner->GetEnemy() )
			{
				Vector vecTarget = pOwner->GetEnemy()->GetAbsOrigin();
				Vector vecMins( -1.0f, -1.0f, -1.0f );
				Vector vecMaxs( 1.0f, 1.0f, 1.0f );

				Vector vecThrow;
				// Trap: 1.0 plans the arc with full world gravity (600), but the grenade falls with sk_detenator_mp5_gravity
				// (400), so NPC grenades fly farther than planned.
				vecThrow = VecCheckThrow( this, pOwner->EyePosition(), vecTarget, sk_detenator_mp5_airspeed.GetFloat(), 1.0f, &vecMins, &vecMaxs );
				if ( vecThrow != vec3_origin )
				{
					CBlackMesaBaseDetonator::Create( DETENATOR_MP5_CONTACT, vecThrow, angImpulse, pOwner, NULL, CBlackMesaBaseDetonator::DETONATOR_THROW_ORIGIN_DEFAULT );
				}
			}
		}

		// Also spent when an NPC found no arc and launched nothing
		pOwner->RemoveAmmo( 1, GetSecondaryAmmoType() );
	}
#endif
};

acttable_t	CWeapon_MP5::m_acttable[] = 
{
	{ ACT_RANGE_ATTACK1,               ACT_RANGE_ATTACK_AR2,                true },
	{ ACT_RELOAD,                      ACT_RELOAD,                          true },
	{ ACT_IDLE,                        ACT_IDLE,                            true },
	{ ACT_IDLE_ANGRY,                  ACT_IDLE_ANGRY,                      true },
	{ ACT_IDLE_RELAXED,                ACT_IDLE_RELAXED,                    false },
	{ ACT_IDLE_STIMULATED,             ACT_IDLE_STIMULATED,                 false },
	{ ACT_IDLE_AGITATED,               ACT_IDLE_ANGRY,                      false },
	{ ACT_WALK_RELAXED,                ACT_WALK_RIFLE_RELAXED,              false },
	{ ACT_WALK_STIMULATED,             ACT_WALK_RIFLE_STIMULATED,           false },
	{ ACT_WALK_AGITATED,               ACT_WALK_AIM_RIFLE,                  false },
	{ ACT_RUN_RELAXED,                 ACT_RUN_RIFLE_RELAXED,               false },
	{ ACT_RUN_STIMULATED,              ACT_RUN_RIFLE_STIMULATED,            false },
	{ ACT_RUN_AGITATED,                ACT_RUN_AIM_RIFLE,                   false },
	{ ACT_IDLE_AIM_RELAXED,            ACT_IDLE_RELAXED,                    false },
	{ ACT_IDLE_AIM_STIMULATED,         ACT_IDLE_AIM_RIFLE_STIMULATED,       false },
	{ ACT_IDLE_AIM_AGITATED,           ACT_IDLE_ANGRY,                      false },
	{ ACT_WALK_AIM_RELAXED,            ACT_WALK_RIFLE_RELAXED,              false },
	{ ACT_WALK_AIM_STIMULATED,         ACT_WALK_AIM_RIFLE_STIMULATED,       false },
	{ ACT_WALK_AIM_AGITATED,           ACT_WALK_AIM_RIFLE,                  false },
	{ ACT_RUN_AIM_RELAXED,             ACT_RUN_RIFLE_RELAXED,               false },
	{ ACT_RUN_AIM_STIMULATED,          ACT_RUN_AIM_RIFLE_STIMULATED,        false },
	{ ACT_RUN_AIM_AGITATED,            ACT_RUN_AIM_RIFLE,                   false },
	{ ACT_WALK,                        ACT_WALK_RIFLE,                      true },
	{ ACT_WALK_AIM,                    ACT_WALK_AIM_RIFLE,                  true },
	{ ACT_WALK_CROUCH,                 ACT_WALK_CROUCH_RIFLE,               true },
	{ ACT_WALK_CROUCH_AIM,             ACT_WALK_CROUCH_AIM_RIFLE,           true },
	{ ACT_RUN,                         ACT_RUN_RIFLE,                       true },
	{ ACT_RUN_AIM,                     ACT_RUN_AIM_RIFLE,                   true },
	{ ACT_RUN_CROUCH,                  ACT_RUN_CROUCH_RIFLE,                true },
	{ ACT_RUN_CROUCH_AIM,              ACT_RUN_CROUCH_AIM_RIFLE,            true },
	{ ACT_GESTURE_RANGE_ATTACK1,       ACT_GESTURE_RANGE_ATTACK_AR2,        true },
	{ ACT_RANGE_ATTACK1_LOW,           ACT_RANGE_ATTACK_AR2_LOW,            true },
	{ ACT_COVER_LOW,                   ACT_COVER_LOW,                       false },
	{ ACT_RANGE_AIM_LOW,               ACT_RANGE_AIM_AR2_LOW,               false },
	{ ACT_RELOAD_LOW,                  ACT_RELOAD_LOW,                      false },
	{ ACT_GESTURE_RELOAD,              ACT_GESTURE_RELOAD,                  true },
	{ ACT_MP_STAND_IDLE,               ACT_BMMP_IDLE_MP5,                   false },
	{ ACT_MP_RUN,                      ACT_BMMP_RUN_MP5,                    false },
	{ ACT_MP_CROUCH_IDLE,              ACT_BMMP_IDLE_CROUCH_MP5,            false },
	{ ACT_MP_CROUCHWALK,               ACT_BMMP_WALK_CROUCH_MP5,            false },
	{ ACT_MP_GESTURE_RANGE_ATTACK,     ACT_BMMP_GESTURE_RANGE_ATTACK_MP5,   false },
	{ ACT_MP_GESTURE_RELOAD,           ACT_BMMP_GESTURE_RELOAD_MP5,         false },
	{ ACT_MP_JUMP,                     ACT_BMMP_JUMP_MP5,                   false },
	{ ACT_MP_JUMP_START,               ACT_BMMP_JUMP_START_MP5,             false },
	{ ACT_MP_JUMP_FLOAT,               ACT_BMMP_JUMP_FLOAT_MP5,             false },
	{ ACT_MP_JUMP_LAND,                ACT_BMMP_JUMP_LAND,                  false },
	{ ACT_MP_SWIM,                     ACT_BMMP_SWIM_MP5,                   false },
};

IMPLEMENT_ACTTABLE( CWeapon_MP5 );

IMPLEMENT_NETWORKCLASS_ALIASED( Weapon_MP5, DT_Weapon_MP5 )

BEGIN_NETWORK_TABLE( CWeapon_MP5, DT_Weapon_MP5 )
END_NETWORK_TABLE()

#ifdef CLIENT_DLL
BEGIN_PREDICTION_DATA( CWeapon_MP5 )
END_PREDICTION_DATA()
#endif

BEGIN_DATADESC( CWeapon_MP5 )
END_DATADESC()

LINK_ENTITY_TO_CLASS( weapon_mp5, CWeapon_MP5 );

int CWeapon_MP5::GetWeaponID( void ) const
{
	return WEAPON_MP5;
}

#ifndef CLIENT_DLL
int CWeapon_MP5::CapabilitiesGet( void )
{
	return bits_CAP_WEAPON_RANGE_ATTACK1;
}
#endif

Activity CWeapon_MP5::GetReloadActivity( void )
{
	return Clip1() > 0 ? ACT_VM_RELOAD : ACT_VM_RELOAD_LONG;
}
