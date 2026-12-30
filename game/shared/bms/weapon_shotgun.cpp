//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: SPAS-12 shotgun with its own firing loop: shoot, then pump, then ready. Shells load one at a time.
//			shipped: 8 pellets of 7 damage, attack 2 uses two shells for 16 pellets (weapon_shotgun.dmx)
//			A player's fire rate is the length of the fire and pump animations. The .dmx "cycle" is only used
//			for NPCs (npc_attack/cycle).
//
//=============================================================================//

#include "cbase.h"
#include "bms_weapon_base.h"
#include "bms_shareddefs.h"
#include "in_buttons.h"
#include "gamerules.h"
#include "te_bullet.h"

#ifndef CLIENT_DLL
#include "bms_player.h"
#include "ai_basenpc.h"
#include "soundent.h"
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
		// NPC firing range in units. The range 2 values do nothing, as NPCs have no second attack with this gun.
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

#ifdef CLIENT_DLL
	virtual bool	Reload( void )
	{
		if ( m_iClip1 >= GetMaxClip1() )
			return false;

		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( !pPlayer )
			return false;

		if ( pPlayer->GetAmmoCount( GetPrimaryAmmoType() ) )
		{
			pPlayer->RemoveAmmo( 1, GetPrimaryAmmoType() );
			SendWeaponAnimResetAttack( ACT_VM_RELOAD, 0.0f );
			// The shell counts from the START of each insert animation
			m_iClip1 += 1;
			pPlayer->DoAnimationEvent( PLAYERANIMEVENT_ATTACK_SECONDARY );
			return true;
		}

		return false;
	}
#else
	virtual bool	Reload( void )
	{
		if ( m_iClip1 >= GetMaxClip1() )
			return false;

		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( !pPlayer )
			return false;

		if ( pPlayer->GetAmmoCount( GetPrimaryAmmoType() ) )
		{
			pPlayer->RemoveAmmo( 1, GetPrimaryAmmoType() );
			SendWeaponAnimResetAttack( ACT_VM_RELOAD, 0.0f );
			m_iClip1 += 1;
			pPlayer->DoAnimationEvent( PLAYERANIMEVENT_ATTACK_SECONDARY );
			return true;
		}

		return false;
	}
#endif

#ifdef CLIENT_DLL
	virtual bool	ShouldDrawCrosshair( void ) { return true; }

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
		int iRadius = MIN( iSpreadX, iSpreadY );
		vgui::surface()->DrawOutlinedCircle( ScreenWidth() / 2, ScreenHeight() / 2, iRadius, 32 );
#else
		int iSpreadX = std::floor( ScreenWidth() * RAD2DEG( asin( vecSpread.x ) ) / pPlayer->GetDefaultFOV() + 0.5f );
		int iSpreadY = std::floor( ScreenWidth() * RAD2DEG( asin( vecSpread.y ) ) / pPlayer->GetDefaultFOV() + 0.5f );
		vgui::surface()->DrawOutlinedCircle( ScreenWidth() / 2, ScreenHeight() / 2, MIN( iSpreadX, iSpreadY ), 32 );
#endif
	}
#endif

	void			Attack( WeaponAttackMode_t mode )
	{
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
#ifdef CLIENT_DLL
		bool bSecondary = ( mode == WEAPON_ATTACK_SECONDARY );
		if ( pPlayer )
		{
			FireBulletsInfo_t info;
			int nShells = MIN( m_iClip1, bSecondary ? 2 : 1 );

			Vector vecSrc = pPlayer->Weapon_ShootPosition();
			QAngle angAim;
			pPlayer->GetAimAngles( angAim );
			FireWeaponBullets( pPlayer, vecSrc, angAim, GetWeaponID(), mode, CBaseEntity::GetPredictionRandomSeed( true ) );

			pPlayer->DoAnimationEvent( PLAYERANIMEVENT_ATTACK_PRIMARY );

			m_iClip1 -= nShells;
			if ( m_iClip1 > 0 )
				// IN_WEAPON1 is used as "must pump before the next shot". Not set for the last shell; StartReload() does that.
				m_nButtons |= IN_WEAPON1;

			AddViewKick( mode, 1.0f );
		}

		WeaponSound( bSecondary ? WPN_DOUBLE : SINGLE );
		SendWeaponAnimResetAttack( bSecondary ? ACT_VM_SECONDARYATTACK : ACT_VM_PRIMARYATTACK, 0.0f );
#else
		bool bSecondary = ( mode == WEAPON_ATTACK_SECONDARY );
		if ( pPlayer )
		{
			FireBulletsInfo_t info;
			int nShells = MIN( m_iClip1, bSecondary ? 2 : 1 );

			Vector vecSrc = pPlayer->Weapon_ShootPosition();
			QAngle angAim;
			pPlayer->GetAimAngles( angAim );
			FireWeaponBullets( pPlayer, vecSrc, angAim, GetWeaponID(), mode, CBaseEntity::GetPredictionRandomSeed( true ) );

#ifndef CLIENT_DLL
			if ( GetOwner() )
				CSoundEnt::InsertSound( SOUND_COMBAT, GetOwner()->GetAbsOrigin(), 512, 0.1f, GetOwner() );
#endif

			pPlayer->DoAnimationEvent( PLAYERANIMEVENT_ATTACK_PRIMARY );

			m_iClip1 -= nShells;
			if ( m_iClip1 > 0 )
				m_nButtons |= IN_WEAPON1;

			AddViewKick( mode, 1.0f );
#ifndef CLIENT_DLL
			pPlayer->OnMyWeaponFired( this );
#endif
		}

		WeaponSound( bSecondary ? WPN_DOUBLE : SINGLE );
		SendWeaponAnimResetAttack( bSecondary ? ACT_VM_SECONDARYATTACK : ACT_VM_PRIMARYATTACK, 0.0f );
#endif
	}

	virtual void	PrimaryAttack( void )
	{
		Attack( WEAPON_ATTACK_PRIMARY );
	}

	virtual void	SecondaryAttack( void )
	{
		Attack( WEAPON_ATTACK_SECONDARY );
	}

	void			StartReload( void )
	{
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( !pPlayer )
			return;

		if ( m_iClip1 < GetMaxClip1() && pPlayer->GetAmmoCount( GetPrimaryAmmoType() ) )
		{
			SendWeaponAnimResetAttack( ACT_SHOTGUN_RELOAD_START, 0.0f );
			m_bInReload = true;
			if ( m_iClip1 == 0 )
				m_nButtons |= IN_WEAPON1;
		}
		else if ( m_iClip1 == 0 )
		{
			pPlayer->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 );
			pPlayer->SwitchToNextBestWeapon( this );
		}

		m_nButtons &= ~IN_RELOAD;
		m_nButtons &= ~( IN_ATTACK | IN_ATTACK2 );
	}

	void
#if defined( CLIENT_DLL ) && defined( _MSC_VER )
	__declspec(noinline)
#endif
	Pump( void )
	{
		SendWeaponAnimResetAttack( ACT_SHOTGUN_PUMP, 0.0f );
		m_nButtons &= ~IN_WEAPON1;
	}

#ifdef CLIENT_DLL
	virtual void	ItemPostFrame( void )
	{
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( !pPlayer )
			return;

		if ( m_bInReload )
		{
			int nAttack = pPlayer->m_nButtons & ( IN_ATTACK | IN_ATTACK2 );
			if ( nAttack && m_iClip1 != 0 )
			{
				m_nButtons |= nAttack;
				// Multiplayer: attacking stops the reload and fires at once. Single player finishes the closing animation first.
				if ( g_pGameRules && g_pGameRules->IsMultiplayer() )
				{
					SetNextPrimaryAttack( gpGlobals->curtime, false );
					m_bInReload = false;
					return;
				}
				FinishReload();
				return;
			}
		}

		if ( m_flNextPrimaryAttack > gpGlobals->curtime )
			return;

		if ( m_bInReload )
		{
			if ( !Reload() )
			{
				FinishReload();
			}
			return;
		}

		if ( pPlayer->m_nButtons )
			ResetFidgetTime();

		if ( m_nButtons & IN_WEAPON1 )
		{
			Pump();
			return;
		}

		// Clicks are remembered until they can be acted on
		m_nButtons |= pPlayer->m_nButtons;

		if ( ( m_nButtons & IN_RELOAD ) || m_iClip1 < 1 )
		{
			StartReload();
			return;
		}

		if ( m_nButtons & ( IN_ATTACK | IN_ATTACK2 ) )
		{
			void ( CWeapon_Shotgun::*pfnAttack )( void ) = &CWeapon_Shotgun::PrimaryAttack;
			// With one shell left, attack 2 fires a normal single shot
			if ( ( m_nButtons & IN_ATTACK2 ) && m_iClip1 >= 2 )
				pfnAttack = &CWeapon_Shotgun::SecondaryAttack;

			m_nButtons &= ~( IN_ATTACK | IN_ATTACK2 );

			if ( m_iClip1 < 1 )
			{
				StartReload();
				return;
			}

			if ( pPlayer->GetWaterLevel() >= WL_Eyes && !m_bFiresUnderwater )
				SetNextPrimaryAttack( gpGlobals->curtime + 0.2, false );
			else
				( this->*pfnAttack )();
		}
		else
		{
			WeaponIdle();
		}
	}
#else
	virtual void	ItemPostFrame( void )
	{
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( !pPlayer )
			return;

		if ( m_bInReload )
		{
			int nAttack = pPlayer->m_nButtons & ( IN_ATTACK | IN_ATTACK2 );
			if ( nAttack )
			{
				if ( m_iClip1 != 0 )
				{
					m_nButtons |= nAttack;
					if ( g_pGameRules && g_pGameRules->IsMultiplayer() )
					{
						SetNextPrimaryAttack( gpGlobals->curtime, false );
						m_bInReload = false;
						return;
					}
					FinishReload();
					return;
				}
			}
		}

		if ( m_flNextPrimaryAttack > gpGlobals->curtime )
			return;

		if ( m_bInReload )
		{
			if ( !Reload() )
			{
				FinishReload();
			}
			return;
		}

		if ( pPlayer->m_nButtons )
			ResetFidgetTime();

		if ( m_nButtons & IN_WEAPON1 )
		{
			Pump();
			return;
		}

		m_nButtons |= pPlayer->m_nButtons;

		if ( ( m_nButtons & IN_RELOAD ) || m_iClip1 < 1 )
		{
			StartReload();
			return;
		}

		if ( m_nButtons & ( IN_ATTACK | IN_ATTACK2 ) )
		{
			void ( CWeapon_Shotgun::*pfnAttack )( void ) = &CWeapon_Shotgun::PrimaryAttack;
			if ( ( m_nButtons & IN_ATTACK2 ) && m_iClip1 >= 2 )
				pfnAttack = &CWeapon_Shotgun::SecondaryAttack;

			m_nButtons &= ~( IN_ATTACK | IN_ATTACK2 );

			if ( m_iClip1 < 1 )
			{
				StartReload();
				return;
			}

			if ( pPlayer->GetWaterLevel() >= WL_Eyes && !m_bFiresUnderwater )
				SetNextPrimaryAttack( gpGlobals->curtime + 0.2, false );
			else
				( this->*pfnAttack )();
		}
		else
		{
			WeaponIdle();
		}
	}
#endif

#ifndef CLIENT_DLL
	virtual void	PrimaryAttackNPC( void )
	{
		CAI_BaseNPC *pNPC = GetOwner()->MyNPCPointer();
		if ( !pNPC )
			return;

		WeaponSound( SINGLE_NPC );

		Vector vecShootOrigin = pNPC->Weapon_ShootPosition();
		QAngle angShoot;
		Vector vecShootDir = pNPC->GetActualShootTrajectory( vecShootOrigin );
		VectorAngles( vecShootDir, angShoot );

		FireWeaponBullets( pNPC, vecShootOrigin, angShoot, GetWeaponID(), WEAPON_ATTACK_PRIMARY, CBaseEntity::GetPredictionRandomSeed( true ) );

		pNPC->DoMuzzleFlash();

		CSoundEnt::InsertSound( SOUND_COMBAT | SOUND_CONTEXT_GUNFIRE, pNPC->GetAbsOrigin(), SOUNDENT_VOLUME_MACHINEGUN, 0.2f, pNPC, SOUNDENT_CHANNEL_WEAPON, pNPC->GetEnemy() );

		m_iClip1 -= 1;
	}
#endif

private:
	CNetworkVar( int, m_nButtons );						// remembered IN_* clicks plus IN_WEAPON1 = needs pump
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
	return 0x80;										// BOUNCE_SHOTSHELL
}
