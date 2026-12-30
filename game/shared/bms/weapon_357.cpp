//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: .357 Magnum. Ironsights only add zoom (FOV 55, or 40 with cl_ironsight_classic).
//			shipped: player 45 damage (50 in multiplayer), NPC 34, one shot per 0.75 s (weapon_357.dmx)
//
//=============================================================================//

#include "cbase.h"
#include "bms_weapon_base_ironsights.h"
#include "bms_shareddefs.h"

#ifndef CLIENT_DLL
#include "ai_basenpc.h"
#else
#include "c_bms_player.h"
#include "vgui/ISurface.h"
#include "vgui_controls/Controls.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifdef CLIENT_DLL
#define CWeapon_357 C_Weapon_357
#endif

class CWeapon_357 : public CBlackMesaBaseWeaponIronSights
{
public:
	DECLARE_CLASS( CWeapon_357, CBlackMesaBaseWeaponIronSights );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();
	DECLARE_ACTTABLE();

	CWeapon_357()
	{
		// NPC firing range in units. Players can hit at any distance.
		m_fMinRange1 = 0.0f;
		m_fMaxRange1 = 2048.0f;
	}

	virtual int		GetWeaponID( void ) const { return WEAPON_357; }
	virtual bool	IronSightsEnabled( void ) const { return true; }
#ifndef CLIENT_DLL
	virtual int		CapabilitiesGet( void ) { return bits_CAP_WEAPON_RANGE_ATTACK1; }
#endif
	virtual bool	SkipAnimations( void ) const { return false; }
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

IMPLEMENT_NETWORKCLASS_ALIASED( Weapon_357, DT_Weapon_357 )

BEGIN_NETWORK_TABLE( CWeapon_357, DT_Weapon_357 )
END_NETWORK_TABLE()

#ifdef CLIENT_DLL
BEGIN_PREDICTION_DATA( CWeapon_357 )
END_PREDICTION_DATA()
#endif

LINK_ENTITY_TO_CLASS( weapon_357, CWeapon_357 );

acttable_t	CWeapon_357::m_acttable[] = 
{
	{ ACT_IDLE,							ACT_IDLE,								true },
	{ ACT_IDLE_RELAXED,					ACT_IDLE,								false },
	{ ACT_IDLE_STIMULATED,				ACT_IDLE_ANGRY_PISTOL,					false },
	{ ACT_IDLE_AGITATED,				ACT_IDLE_ANGRY_PISTOL,					false },
	{ ACT_IDLE_ANGRY,					ACT_IDLE_ANGRY_PISTOL,					true },
	{ ACT_WALK,							ACT_WALK,								false },
	{ ACT_WALK_RELAXED,					ACT_WALK,								false },
	{ ACT_WALK_STIMULATED,				ACT_WALK_AIM_PISTOL,					false },
	{ ACT_WALK_AGITATED,				ACT_WALK_AIM_PISTOL,					false },
	{ ACT_WALK_ANGRY,					ACT_WALK_AIM_PISTOL,					false },
	{ ACT_RUN,							ACT_RUN,								true },
	{ ACT_RUN_RELAXED,					ACT_RUN,								false },
	{ ACT_RUN_STIMULATED,				ACT_RUN_AIM_PISTOL,						false },
	{ ACT_RUN_AGITATED,					ACT_RUN_AIM_PISTOL,						false },
	{ ACT_IDLE_AIM_RELAXED,				ACT_IDLE_PISTOL,						false },
	{ ACT_IDLE_AIM_STIMULATED,			ACT_IDLE_ANGRY_PISTOL,					false },
	{ ACT_IDLE_AIM_AGITATED,			ACT_IDLE_ANGRY_PISTOL,					false },
	{ ACT_WALK_AIM,						ACT_WALK_AIM_PISTOL,					true },
	{ ACT_WALK_AIM_RELAXED,				ACT_WALK_AIM_PISTOL,					false },
	{ ACT_WALK_AIM_STIMULATED,			ACT_WALK_AIM_PISTOL,					false },
	{ ACT_WALK_AIM_AGITATED,			ACT_WALK_AIM_PISTOL,					false },
	{ ACT_RUN_AIM,						ACT_RUN_AIM_PISTOL,						true },
	{ ACT_RUN_AIM_RELAXED,				ACT_RUN_AIM_PISTOL,						false },
	{ ACT_RUN_AIM_STIMULATED,			ACT_RUN_AIM_PISTOL,						false },
	{ ACT_RUN_AIM_AGITATED,				ACT_RUN_AIM_PISTOL,						false },
	{ ACT_RANGE_ATTACK1,				ACT_RANGE_ATTACK_PISTOL,				true },
	{ ACT_RELOAD,						ACT_RELOAD_PISTOL,						true },
	{ ACT_GESTURE_RANGE_ATTACK1,		ACT_GESTURE_RANGE_ATTACK_PISTOL,		true },
	{ ACT_RANGE_ATTACK1_LOW,			ACT_GESTURE_RANGE_ATTACK_PISTOL_LOW,	true },
	{ ACT_COVER_LOW,					ACT_COVER_PISTOL_LOW,					false },
	{ ACT_RANGE_AIM_LOW,				ACT_RANGE_AIM_PISTOL_LOW,				false },
	{ ACT_RELOAD_LOW,					ACT_RELOAD_PISTOL_LOW,					false },
	{ ACT_GESTURE_RELOAD,				ACT_GESTURE_RELOAD_PISTOL,				true },
	{ ACT_MP_STAND_IDLE,				ACT_BMMP_IDLE_357,						false },
	{ ACT_MP_RUN,						ACT_BMMP_RUN_357,						false },
	{ ACT_MP_CROUCH_IDLE,				ACT_BMMP_IDLE_CROUCH_357,				false },
	{ ACT_MP_CROUCHWALK,				ACT_BMMP_WALK_CROUCH_357,				false },
	{ ACT_MP_GESTURE_RANGE_ATTACK,		ACT_BMMP_GESTURE_RANGE_ATTACK_357,		false },
	{ ACT_MP_GESTURE_RELOAD,			ACT_BMMP_GESTURE_RELOAD_357,			false },
	{ ACT_MP_JUMP,						ACT_BMMP_JUMP_357,						false },
	{ ACT_MP_JUMP_START,				ACT_BMMP_JUMP_START_357,				false },
	{ ACT_MP_JUMP_FLOAT,				ACT_BMMP_JUMP_FLOAT_357,				false },
	{ ACT_MP_JUMP_LAND,					ACT_BMMP_JUMP_LAND,						false },
	{ ACT_MP_SWIM,						ACT_BMMP_SWIM_357,						false },
};

IMPLEMENT_ACTTABLE( CWeapon_357 );
