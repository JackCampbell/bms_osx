//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Glock 17, and weapon_assassin_glock, the copy that npc_human_assassin spawns with.
//			shipped: 8 damage per 0.32 s, or 9 per 0.18 s with six times the spread on attack2 (weapon_glock.dmx)
//
//=============================================================================//

#include "cbase.h"
#include "bms_weapon_base.h"
#include "bms_shareddefs.h"

#ifndef CLIENT_DLL
#include "ai_basenpc.h"
#include "bms_player.h"
#endif
#ifdef CLIENT_DLL
#include "c_bms_player.h"
#include "vgui/ISurface.h"
#include "vgui_controls/Controls.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifdef CLIENT_DLL
#define CWeapon_Glock C_Weapon_Glock
#define CWeaponAssassinGlock C_WeaponAssassinGlock
#endif

class CWeapon_Glock : public CBlackMesaBaseWeapon
{
public:
	DECLARE_CLASS( CWeapon_Glock, CBlackMesaBaseWeapon );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();
	DECLARE_DATADESC();
	DECLARE_ACTTABLE();

	CWeapon_Glock()
	{
		// NPC firing range in units
		m_fMinRange1 = 96.0f;
		m_fMaxRange1 = 2048.0f;
		m_bFiresUnderwater = true;
		m_bAltFiresUnderwater = true;
	}

	virtual int		GetWeaponID( void ) const;
#ifndef CLIENT_DLL
	virtual int		CapabilitiesGet( void );
#endif
	virtual Activity GetReloadActivity( void );

	virtual void	PrimaryAttack( void )
	{
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( pPlayer )
		{
			// Drop the kick left over from the last shot, so rapid fire does not climb
			pPlayer->ViewPunchReset();
		}

		BaseClass::PrimaryAttack();

		m_flNextSecondaryAttack = m_flNextPrimaryAttack;
	}

	virtual void	SecondaryAttack( void )
	{
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( pPlayer )
		{
			pPlayer->ViewPunchReset();
		}

		FireBullet( WEAPON_ATTACK_SECONDARY );

		m_flNextSecondaryAttack = m_flNextPrimaryAttack;
	}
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
		int iLength = MIN( XRES( 3 ), YRES( 3 ) );
		int iCenterX = ScreenWidth() / 2;
		int iCenterY = ScreenHeight() / 2;

		for ( int i = 0; i < 360; i += 90 )
		{
#ifdef _MSC_VER
			float flCos = cos( DEG2RAD( i ) );
			float flSin = sin( DEG2RAD( i ) );
			int x0 = std::floor( iSpreadX * flCos + iCenterX + 0.5f );
			int y0 = std::floor( iSpreadY * flSin + iCenterY + 0.5f );
			int x1 = std::floor( ( iSpreadX + iLength ) * flCos + iCenterX + 0.5f );
			int y1 = std::floor( ( iSpreadY + iLength ) * flSin + iCenterY + 0.5f );
#else
			float flSin = sin( DEG2RAD( i ) );
			float flCos = cos( DEG2RAD( i ) );
			int x0 = std::floor( iSpreadX * flCos + ( iCenterX + 0.5f ) );
			int y0 = std::floor( iSpreadY * flSin + ( iCenterY + 0.5f ) );
			int x1 = std::floor( ( iSpreadX + iLength ) * flCos + ( iCenterX + 0.5f ) );
			int y1 = std::floor( ( iSpreadY + iLength ) * flSin + ( iCenterY + 0.5f ) );
#endif
			vgui::surface()->DrawLine( x0, y0, x1, y1 );
		}
	}
#endif
};

acttable_t	CWeapon_Glock::m_acttable[] = 
{
	{ ACT_IDLE,                        ACT_IDLE,                            true },
	{ ACT_IDLE_RELAXED,                ACT_IDLE,                            false },
	{ ACT_IDLE_STIMULATED,             ACT_IDLE_ANGRY_PISTOL,               false },
	{ ACT_IDLE_AGITATED,               ACT_IDLE_ANGRY_PISTOL,               false },
	{ ACT_IDLE_ANGRY,                  ACT_IDLE_ANGRY_PISTOL,               true },
	{ ACT_WALK,                        ACT_WALK,                            false },
	{ ACT_WALK_RELAXED,                ACT_WALK,                            false },
	{ ACT_WALK_STIMULATED,             ACT_WALK_AIM_PISTOL,                 false },
	{ ACT_WALK_AGITATED,               ACT_WALK_AIM_PISTOL,                 false },
	{ ACT_WALK_ANGRY,                  ACT_WALK_AIM_PISTOL,                 false },
	{ ACT_RUN,                         ACT_RUN,                             true },
	{ ACT_RUN_RELAXED,                 ACT_RUN,                             false },
	{ ACT_RUN_STIMULATED,              ACT_RUN_AIM_PISTOL,                  false },
	{ ACT_RUN_AGITATED,                ACT_RUN_AIM_PISTOL,                  false },
	{ ACT_IDLE_AIM_RELAXED,            ACT_IDLE_PISTOL,                     false },
	{ ACT_IDLE_AIM_STIMULATED,         ACT_IDLE_ANGRY_PISTOL,               false },
	{ ACT_IDLE_AIM_AGITATED,           ACT_IDLE_ANGRY_PISTOL,               false },
	{ ACT_WALK_AIM,                    ACT_WALK_AIM_PISTOL,                 true },
	{ ACT_WALK_AIM_RELAXED,            ACT_WALK_AIM_PISTOL,                 false },
	{ ACT_WALK_AIM_STIMULATED,         ACT_WALK_AIM_PISTOL,                 false },
	{ ACT_WALK_AIM_AGITATED,           ACT_WALK_AIM_PISTOL,                 false },
	{ ACT_RUN_AIM,                     ACT_RUN_AIM_PISTOL,                  true },
	{ ACT_RUN_AIM_RELAXED,             ACT_RUN_AIM_PISTOL,                  false },
	{ ACT_RUN_AIM_STIMULATED,          ACT_RUN_AIM_PISTOL,                  false },
	{ ACT_RUN_AIM_AGITATED,            ACT_RUN_AIM_PISTOL,                  false },
	{ ACT_WALK_CROUCH,                 ACT_WALK_CROUCH_RIFLE,               true },
	{ ACT_WALK_CROUCH_AIM,             ACT_WALK_CROUCH_AIM_RIFLE,           true },
	{ ACT_RUN_CROUCH,                  ACT_RUN_CROUCH_RIFLE,                true },
	{ ACT_RUN_CROUCH_AIM,              ACT_RUN_CROUCH_AIM_RIFLE,            true },
	{ ACT_RANGE_ATTACK1,               ACT_RANGE_ATTACK_PISTOL,             true },
	{ ACT_RELOAD,                      ACT_RELOAD_PISTOL,                   true },
	{ ACT_GESTURE_RANGE_ATTACK1,       ACT_GESTURE_RANGE_ATTACK_PISTOL,     true },
	{ ACT_RANGE_ATTACK1_LOW,           ACT_GESTURE_RANGE_ATTACK_PISTOL_LOW, true },
	{ ACT_COVER_LOW,                   ACT_COVER_PISTOL_LOW,                false },
	{ ACT_RANGE_AIM_LOW,               ACT_RANGE_AIM_PISTOL_LOW,            false },
	{ ACT_RELOAD_LOW,                  ACT_RELOAD_PISTOL_LOW,               false },
	{ ACT_GESTURE_RELOAD,              ACT_GESTURE_RELOAD_PISTOL,           true },
	{ ACT_MP_STAND_IDLE,               ACT_BMMP_IDLE_GLOCK,                 false },
	{ ACT_MP_RUN,                      ACT_BMMP_RUN_GLOCK,                  false },
	{ ACT_MP_CROUCH_IDLE,              ACT_BMMP_IDLE_CROUCH_GLOCK,          false },
	{ ACT_MP_CROUCHWALK,               ACT_BMMP_WALK_CROUCH_GLOCK,          false },
	{ ACT_MP_GESTURE_RANGE_ATTACK,     ACT_BMMP_GESTURE_RANGE_ATTACK_GLOCK, false },
	{ ACT_MP_GESTURE_RELOAD,           ACT_BMMP_GESTURE_RELOAD_GLOCK,       false },
	{ ACT_MP_JUMP,                     ACT_BMMP_JUMP_GLOCK,                 false },
	{ ACT_MP_JUMP_START,               ACT_BMMP_JUMP_START_GLOCK,           false },
	{ ACT_MP_JUMP_FLOAT,               ACT_BMMP_JUMP_FLOAT_GLOCK,           false },
	{ ACT_MP_JUMP_LAND,                ACT_BMMP_JUMP_LAND,                  false },
	{ ACT_MP_SWIM,                     ACT_BMMP_SWIM_GLOCK,                 false },
};

IMPLEMENT_ACTTABLE( CWeapon_Glock );

IMPLEMENT_NETWORKCLASS_ALIASED( Weapon_Glock, DT_Weapon_Glock )

BEGIN_NETWORK_TABLE( CWeapon_Glock, DT_Weapon_Glock )
END_NETWORK_TABLE()

#ifdef CLIENT_DLL
BEGIN_PREDICTION_DATA( CWeapon_Glock )
END_PREDICTION_DATA()
#endif

BEGIN_DATADESC( CWeapon_Glock )
END_DATADESC()

LINK_ENTITY_TO_CLASS( weapon_glock, CWeapon_Glock );

class CWeaponAssassinGlock : public CWeapon_Glock
{
public:
	DECLARE_CLASS( CWeaponAssassinGlock, CWeapon_Glock );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();
	DECLARE_DATADESC();

	virtual int		GetWeaponID( void ) const;
};

IMPLEMENT_NETWORKCLASS_ALIASED( WeaponAssassinGlock, DT_WeaponAssassinGlock )

BEGIN_NETWORK_TABLE( CWeaponAssassinGlock, DT_WeaponAssassinGlock )
END_NETWORK_TABLE()

#ifdef CLIENT_DLL
BEGIN_PREDICTION_DATA( CWeaponAssassinGlock )
END_PREDICTION_DATA()
#endif

BEGIN_DATADESC( CWeaponAssassinGlock )
END_DATADESC()

LINK_ENTITY_TO_CLASS( weapon_assassin_glock, CWeaponAssassinGlock );

int CWeapon_Glock::GetWeaponID( void ) const
{
	return WEAPON_GLOCK;
}

#ifndef CLIENT_DLL
int CWeapon_Glock::CapabilitiesGet( void )
{
	return bits_CAP_WEAPON_RANGE_ATTACK1;
}
#endif

Activity CWeapon_Glock::GetReloadActivity( void )
{
	// ACT_GLOCK_SHOOT_RELOAD is the reload with a round still in the gun, not a shot
	return Clip1() > 0 ? ACT_GLOCK_SHOOT_RELOAD : ACT_VM_RELOAD;
}

int CWeaponAssassinGlock::GetWeaponID( void ) const
{
	return WEAPON_ASSASSIN_GLOCK;
}
