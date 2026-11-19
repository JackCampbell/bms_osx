//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: SPAS-12 shotgun
//
//=============================================================================//

#include "cbase.h"
#include "bms_weapon_base.h"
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
#define CWeapon_Shotgun C_Weapon_Shotgun
#endif

class CWeapon_Shotgun : public CBlackMesaBaseWeapon
{
public:
	DECLARE_CLASS( CWeapon_Shotgun, CBlackMesaBaseWeapon );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();
	DECLARE_DATADESC();
	DECLARE_ACTTABLE();

	CWeapon_Shotgun()
	{
		m_fMinRange1 = 24.0f;
		m_fMaxRange1 = 512.0f;
		m_fMinRange2 = 64.0f;
		m_fMaxRange2 = 512.0f;
		m_nButtons = 0;
	}

	virtual int		GetWeaponID( void ) const;
#ifndef CLIENT_DLL
	virtual int		CapabilitiesGet( void );
#endif
	virtual int		GetShellCasingSound( void );

	virtual void	FinishReload( void )
	{
		SendWeaponAnimResetAttack( ACT_SHOTGUN_RELOAD_FINISH, 0.0f );
		m_bInReload = false;
	}

	virtual bool	Reload( void )
	{
		return BaseClass::Reload();
	}

#ifdef CLIENT_DLL
	virtual void	DrawCrosshair( void )
	{
		C_BlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( !pPlayer )
			return;

		WeaponAttackMode_t mode = GetCurrentAttackMode();
		const Vector &vecSpread = GetBulletSpread( mode );
		int iSpreadX = std::floor( ScreenWidth() * RAD2DEG( asin( vecSpread.x ) ) / pPlayer->GetDefaultFOV() + 0.5f );
		int iSpreadY = std::floor( ScreenWidth() * RAD2DEG( asin( vecSpread.y ) ) / pPlayer->GetDefaultFOV() + 0.5f );
		vgui::surface()->DrawOutlinedCircle( ScreenWidth() / 2, ScreenHeight() / 2, MIN( iSpreadX, iSpreadY ), 32 );
	}
#endif

	virtual void	PrimaryAttack( void )
	{
		BaseClass::PrimaryAttack();
	}

	virtual void	SecondaryAttack( void )
	{
		BaseClass::SecondaryAttack();
	}

	virtual void	ItemPostFrame( void )
	{
		BaseClass::ItemPostFrame();
	}

#ifndef CLIENT_DLL
	virtual void	PrimaryAttackNPC( void )
	{
		BaseClass::PrimaryAttackNPC();
	}
#endif

private:
	CNetworkVar( int, m_nButtons );
};

acttable_t	CWeapon_Shotgun::m_acttable[] = 
{
	{ ACT_IDLE,                        ACT_IDLE_SHOTGUN,                    true },
	{ ACT_RANGE_ATTACK1,               ACT_RANGE_ATTACK_SHOTGUN,            true },
	{ ACT_RANGE_ATTACK2,               ACT_RANGE_ATTACK2,                   true },
	{ ACT_RELOAD,                      ACT_RELOAD_SHOTGUN,                  false },
	{ ACT_WALK,                        ACT_WALK_RIFLE,                      true },
	{ ACT_IDLE_ANGRY,                  ACT_IDLE_ANGRY_SHOTGUN,              true },
	{ ACT_IDLE_RELAXED,                ACT_IDLE_SHOTGUN_RELAXED,            false },
	{ ACT_IDLE_STIMULATED,             ACT_IDLE_SHOTGUN_STIMULATED,         false },
	{ ACT_IDLE_AGITATED,               ACT_IDLE_SHOTGUN_AGITATED,           false },
	{ ACT_WALK_RELAXED,                ACT_WALK_RIFLE_RELAXED,              false },
	{ ACT_WALK_STIMULATED,             ACT_WALK_RIFLE_STIMULATED,           false },
	{ ACT_WALK_AGITATED,               ACT_WALK_AIM_RIFLE,                  false },
	{ ACT_RUN_RELAXED,                 ACT_RUN_RIFLE_RELAXED,               false },
	{ ACT_RUN_STIMULATED,              ACT_RUN_RIFLE_STIMULATED,            false },
	{ ACT_RUN_AGITATED,                ACT_RUN_AIM_RIFLE,                   false },
	{ ACT_IDLE_AIM_RELAXED,            ACT_IDLE_SMG1_RELAXED,               false },
	{ ACT_IDLE_AIM_STIMULATED,         ACT_IDLE_AIM_RIFLE_STIMULATED,       false },
	{ ACT_IDLE_AIM_AGITATED,           ACT_IDLE_ANGRY_SMG1,                 false },
	{ ACT_WALK_AIM_RELAXED,            ACT_WALK_RIFLE_RELAXED,              false },
	{ ACT_WALK_AIM_STIMULATED,         ACT_WALK_AIM_RIFLE_STIMULATED,       false },
	{ ACT_WALK_AIM_AGITATED,           ACT_WALK_AIM_RIFLE,                  false },
	{ ACT_RUN_AIM_RELAXED,             ACT_RUN_RIFLE_RELAXED,               false },
	{ ACT_RUN_AIM_STIMULATED,          ACT_RUN_AIM_RIFLE_STIMULATED,        false },
	{ ACT_RUN_AIM_AGITATED,            ACT_RUN_AIM_RIFLE,                   false },
	{ ACT_WALK_AIM,                    ACT_WALK_AIM_SHOTGUN,                true },
	{ ACT_WALK_CROUCH,                 ACT_WALK_CROUCH_RIFLE,               true },
	{ ACT_WALK_CROUCH_AIM,             ACT_WALK_CROUCH_AIM_RIFLE,           true },
	{ ACT_RUN,                         ACT_RUN_RIFLE,                       true },
	{ ACT_RUN_AIM,                     ACT_RUN_AIM_SHOTGUN,                 true },
	{ ACT_RUN_CROUCH,                  ACT_RUN_CROUCH_RIFLE,                true },
	{ ACT_RUN_CROUCH_AIM,              ACT_RUN_CROUCH_AIM_RIFLE,            true },
	{ ACT_GESTURE_RANGE_ATTACK1,       ACT_GESTURE_RANGE_ATTACK_SHOTGUN,    true },
	{ ACT_RANGE_ATTACK1_LOW,           ACT_RANGE_ATTACK_SHOTGUN_LOW,        true },
	{ ACT_RELOAD_LOW,                  ACT_RELOAD_SHOTGUN_LOW,              false },
	{ ACT_GESTURE_RELOAD,              ACT_GESTURE_RELOAD_SHOTGUN,          false },
	{ ACT_MP_STAND_IDLE,               ACT_BMMP_IDLE_SHOTGUN,               false },
	{ ACT_MP_RUN,                      ACT_BMMP_RUN_SHOTGUN,                false },
	{ ACT_MP_CROUCH_IDLE,              ACT_BMMP_IDLE_CROUCH_SHOTGUN,        false },
	{ ACT_MP_CROUCHWALK,               ACT_BMMP_WALK_CROUCH_SHOTGUN,        false },
	{ ACT_MP_GESTURE_RANGE_ATTACK,     ACT_BMMP_GESTURE_RANGE_ATTACK_SHOTGUN, false },
	{ ACT_MP_GESTURE_RELOAD,           ACT_BMMP_GESTURE_RELOAD_SHOTGUN,     false },
	{ ACT_MP_JUMP,                     ACT_BMMP_JUMP_SHOTGUN,               false },
	{ ACT_MP_JUMP_START,               ACT_BMMP_JUMP_START_SHOTGUN,         false },
	{ ACT_MP_JUMP_FLOAT,               ACT_BMMP_JUMP_FLOAT_SHOTGUN,         false },
	{ ACT_MP_JUMP_LAND,                ACT_BMMP_JUMP_LAND,                  false },
	{ ACT_MP_SWIM,                     ACT_BMMP_SWIM_SHOTGUN,               false },
};

IMPLEMENT_ACTTABLE( CWeapon_Shotgun );

IMPLEMENT_NETWORKCLASS_ALIASED( Weapon_Shotgun, DT_Weapon_Shotgun )

BEGIN_DATADESC( CWeapon_Shotgun )
	DEFINE_FIELD( m_nButtons, FIELD_INTEGER ),
END_DATADESC()

BEGIN_NETWORK_TABLE( CWeapon_Shotgun, DT_Weapon_Shotgun )
#ifdef CLIENT_DLL
	RecvPropInt( RECVINFO( m_nButtons ) ),
#else
	SendPropInt( SENDINFO( m_nButtons ) ),
#endif
END_NETWORK_TABLE()

#ifdef CLIENT_DLL
BEGIN_PREDICTION_DATA( CWeapon_Shotgun )
	DEFINE_PRED_FIELD( m_nButtons, FIELD_INTEGER, FTYPEDESC_INSENDTABLE ),
END_PREDICTION_DATA()
#endif

LINK_ENTITY_TO_CLASS( weapon_shotgun, CWeapon_Shotgun );

int CWeapon_Shotgun::GetWeaponID( void ) const
{
	return WEAPON_SHOTGUN;
}

#ifndef CLIENT_DLL
int CWeapon_Shotgun::CapabilitiesGet( void )
{
	return bits_CAP_WEAPON_RANGE_ATTACK1;
}
#endif

int CWeapon_Shotgun::GetShellCasingSound( void )
{
	return 0x80;
}
