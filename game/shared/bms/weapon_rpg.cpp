//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: RPG with laser guidance. Attack 2 toggles the laser.
//			With the laser on, reloading waits until the rocket is gone. With it off, the reload key works while it flies.
//			Launching another rocket blows up the one still in the air.
//
//=============================================================================//

#include "cbase.h"
#include "bms_weapon_base_thrown.h"
#include "bms_shareddefs.h"
#include "bms_basedetenator.h"
#include "in_buttons.h"
#include "vstdlib/random.h"

#ifndef CLIENT_DLL
#include "ai_basenpc.h"
#include "bms_player.h"
#include "env_laser_dot.h"
#include "soundent.h"
#endif
#ifdef CLIENT_DLL
#include "c_bms_player.h"
#include "in_buttons.h"
#include "vgui/ISurface.h"
#include "vgui_controls/Controls.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifdef CLIENT_DLL
#define CWeapon_RPG C_Weapon_RPG
#endif

#ifndef CLIENT_DLL
extern ConVar sk_detenator_rpg_intial_speed;
#endif

class CWeapon_RPG : public CBlackMesaBaseWeaponThrown
{
public:
	DECLARE_CLASS( CWeapon_RPG, CBlackMesaBaseWeaponThrown );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();
	DECLARE_DATADESC();
	DECLARE_ACTTABLE();

	CWeapon_RPG()
	{
		m_bLaserOn = false;
#ifndef CLIENT_DLL
		m_hLaserDot = NULL;
#endif
	}

#ifndef CLIENT_DLL
	virtual void	Precache( void )
	{
		PrecacheMaterial( "sprites/redglow1.vmt" );
		UTIL_PrecacheOther( "env_laser_dot" );
		UTIL_PrecacheOther( DetenatorIDToClassname( DETENATOR_RPG ) );
		// Only loaded here. No weapon launches it.
		UTIL_PrecacheOther( DetenatorIDToClassname( DETENATOR_NUKE ) );
		BaseClass::Precache();
	}
#endif

	virtual int		GetWeaponID( void ) const;
#ifndef CLIENT_DLL
	virtual int		CapabilitiesGet( void );

	virtual bool	HasAnyAmmo( void )
	{
		// Stay selected with 0 rockets while one is flying, so the player can still steer it
		return m_hHomingGrenade.Get() || BaseClass::HasAnyAmmo();
	}

	virtual void	OnRestore( void )
	{
		m_bNeedReload = ( m_hHomingGrenade.Get() && m_bLaserOn );
	}

	virtual void	UpdateOnRemove( void )
	{
		// Always removes the dot entity, otherwise it would stay behind in the world
		StopLaser();
		BaseClass::UpdateOnRemove();
	}

	virtual bool	Deploy( void )
	{
		if ( BaseClass::Deploy() )
		{
			if ( m_bLaserOn )
				StartLaser();
			return true;
		}
		return false;
#line 100
	}

	virtual bool	Holster( CBaseCombatWeapon *pSwitchingTo = NULL )
	{
		if ( BaseClass::Holster( pSwitchingTo ) )
		{
			// StopLaser() clears m_bLaserOn; remember it so the laser comes back on the next draw
			bool bLaserOn = m_bLaserOn;
			StopLaser();
			m_bLaserOn = bLaserOn;
			return true;
		}

		return false;
	}

	virtual void	PrimaryAttackNPC( void )
	{
		CAI_BaseNPC *pNPC = GetOwner()->MyNPCPointer();
		if ( pNPC )
		{
			pNPC->RemoveAmmo( 1, GetPrimaryAmmoType() );
			WeaponSound( SINGLE );

			Vector vecTarget;
			if ( pNPC->GetEnemy() )
			{
				vecTarget = pNPC->GetEnemy()->BodyTarget( pNPC->GetAbsOrigin(), true );
			}
			else
			{
				trace_t tr;
				CTraceFilterSkipTwoEntities filter( pNPC, this, COLLISION_GROUP_NONE );
				UTIL_TraceHull( pNPC->EyePosition(), pNPC->EyePosition() + pNPC->EyeDirection3D() * MAX_TRACE_LENGTH,
					Vector( -4, -4, -4 ), Vector( 4, 4, 4 ), MASK_SHOT & ~CONTENTS_WINDOW, &filter, &tr );
				vecTarget = tr.endpos;
			}

			CBlackMesaBaseDetonator *pRocket = CBlackMesaBaseDetonator::Create( DETENATOR_RPG, vecTarget, sk_detenator_rpg_intial_speed.GetFloat(), pNPC, NULL );
#ifndef CLIENT_DLL
#ifdef _MSC_VER
			SetHomingGrenade( pRocket );
#else
			CBlackMesaBaseDetonator *pOld = static_cast< CBlackMesaBaseDetonator * >( m_hHomingGrenade.Get() );
			if ( pOld )
				pOld->SetDetonateTimer( 0.0f );
			m_hHomingGrenade = pRocket;
#endif
#endif

			Vector vecMuzzle = EyePosition();
			GetAttachment( "muzzle", vecMuzzle );
			pRocket->SetAbsOrigin( vecMuzzle );
			UTIL_ScreenShake( pNPC->GetAbsOrigin(), 45.0f, 60.0f, 0.75f, 128.0f, SHAKE_START );
		}
	}
#endif

#ifdef CLIENT_DLL
	virtual bool	ShouldDrawCrosshair( void ) { return true; }

	virtual void	DrawCrosshair( void )
	{
		C_BlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( !pPlayer )
			return;

		int iSpreadX = std::floor( ScreenWidth() * 0.5f / pPlayer->GetDefaultFOV() + 0.5f );
		int iSpreadY = std::floor( ScreenWidth() * 0.5f / pPlayer->GetDefaultFOV() + 0.5f );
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

		if ( m_bLaserOn )
		{
			// four triangles circling the crosshair, pointing at it
			vgui::surface()->DrawSetColor( 255, 0, 0, 255 );

			float flRadius = XRES( 6 );
			float flSize = XRES( 1 );
			float flTime = gpGlobals->curtime;

			for ( float flAngle = 0.0f; flAngle < 2.0 * M_PI; flAngle += M_PI / 2 )
			{
				float flCos = cos( flTime + flAngle );
				float flSin = sin( flTime + flAngle );

				int x[3], y[3];

				float flX = flRadius * flCos + iCenterX;
				x[0] = std::floor( flX - flSize * flSin + 0.5f );
				x[1] = std::floor( flX + flSize * flSin + 0.5f );
				x[2] = std::floor( ( flRadius - flSize ) * flCos + iCenterX + 0.5f );

				float flY = flRadius * flSin + iCenterY;
				y[0] = std::floor( flY + flSize * flCos + 0.5f );
				y[1] = std::floor( flY - flSize * flCos + 0.5f );
				y[2] = std::floor( ( flRadius - flSize ) * flSin + iCenterY + 0.5f );
				vgui::surface()->DrawPolyLine( x, y, 3 );
			}
		}
	}
#endif

#ifdef CLIENT_DLL
	virtual void	PrimaryAttack( void )
	{
		m_bNeedReload = true;

		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( pPlayer )
		{
			RandomSeed( CBaseEntity::GetPredictionRandomSeed() & 255 );
			pPlayer->RemoveAmmo( 1, GetPrimaryAmmoType() );
			pPlayer->ViewPunch( QAngle( RandomFloat( 1.0f, 2.0f ), RandomFloat( -3.5f, -1.5f ), 0 ) );
			pPlayer->DoAnimationEvent( PLAYERANIMEVENT_ATTACK_PRIMARY );
		}

		SendWeaponAnimResetAttack( ACT_VM_PRIMARYATTACK, 0.0f );
		SetNextReload( gpGlobals->curtime + SequenceDuration() );
		WeaponSound( SINGLE );
	}

	void			CheckLaserToggle( void )
	{
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( pPlayer && ( pPlayer->m_afButtonPressed & IN_ATTACK2 ) && GetActivity() != ACT_VM_RELOAD )
		{
			m_bLaserOn = !m_bLaserOn;
		}
	}

	virtual void	ItemPostFrame( void )
	{
		CheckLaserToggle();

		if ( m_bNeedReload )
		{
			CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
			if ( pPlayer )
			{
				if ( m_flNextPrimaryAttack < gpGlobals->curtime &&
					( !m_hHomingGrenade || ( !m_bLaserOn && ( pPlayer->m_afButtonPressed & IN_RELOAD ) ) ) )
				{
					m_bNeedReload = false;
					SendWeaponAnimResetAttack( ACT_VM_RELOAD, 0.0f );
					pPlayer->DoAnimationEvent( PLAYERANIMEVENT_ATTACK_SECONDARY );
				}
			}
		}
		else
		{
			BaseClass::ItemPostFrame();
		}
	}

	virtual void	ItemBusyFrame( void )
	{
		CheckLaserToggle();
		BaseClass::ItemBusyFrame();
	}
#line 261
#else
	virtual void	PrimaryAttack( void )
	{
		m_bNeedReload = true;

#ifndef CLIENT_DLL
		float flSpeed = sk_detenator_rpg_intial_speed.GetFloat();
		trace_t tr;
		WeaponPerformShotTrace( tr, MASK_SHOT & ~CONTENTS_WINDOW, COLLISION_GROUP_NONE );
		CBlackMesaBaseProjectile *pRocket = dynamic_cast< CBlackMesaBaseProjectile * >( CBlackMesaBaseDetonator::Create( DETENATOR_RPG, tr.endpos, flSpeed, GetOwner(), NULL ) );
#ifdef _MSC_VER
		SetHomingGrenade( pRocket );
#else
		if ( m_hHomingGrenade )
			static_cast< CBlackMesaBaseDetonator * >( m_hHomingGrenade.Get() )->SetDetonateTimer( 0.0f );
		m_hHomingGrenade = pRocket;
#endif

		UTIL_ScreenShake( GetOwner()->GetAbsOrigin(), 45.0f, 60.0f, 0.75f, 128.0f, SHAKE_START );
		CSoundEnt::InsertSound( SOUND_COMBAT, GetOwner()->GetAbsOrigin(), GetShotSoundRadius(), 0.1f, GetOwner() );
#endif

		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( pPlayer )
		{
			RandomSeed( CBaseEntity::GetPredictionRandomSeed( true ) & 255 );
			pPlayer->RemoveAmmo( 1, GetPrimaryAmmoType() );
			pPlayer->ViewPunch( QAngle( RandomFloat( 1.0f, 2.0f ), RandomFloat( -3.5f, -1.5f ), 0.0f ) );
			pPlayer->DoAnimationEvent( PLAYERANIMEVENT_ATTACK_PRIMARY );
		}

		SendWeaponAnimResetAttack( ACT_VM_PRIMARYATTACK, 0.0f );
		SetNextReload( gpGlobals->curtime + SequenceDuration() );
		WeaponSound( SINGLE );
#ifndef CLIENT_DLL
		pPlayer->OnMyWeaponFired( this );
#endif
	}

	virtual void	ItemPostFrame( void )
	{
		UpdateLaser();

		if ( m_bNeedReload )
		{
			CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
			if ( pPlayer )
			{
				if ( m_flNextPrimaryAttack < gpGlobals->curtime &&
					( !m_hHomingGrenade || ( !m_bLaserOn && ( pPlayer->m_afButtonPressed & IN_RELOAD ) ) ) )
				{
					m_bNeedReload = false;
					SendWeaponAnimResetAttack( ACT_VM_RELOAD, 0.0f );
					pPlayer->DoAnimationEvent( PLAYERANIMEVENT_ATTACK_SECONDARY );
				}
			}
		}
		else
		{
			BaseClass::ItemPostFrame();
		}
	}

	virtual void	ItemBusyFrame( void )
	{
		UpdateLaser();
		BaseClass::ItemBusyFrame();
	}
#endif

#ifndef CLIENT_DLL
	void			StartLaser( void )
	{
		if ( !m_hLaserDot )
			m_hLaserDot = CEnvLaserDot::Create( GetAbsOrigin(), GetOwner() );
		m_bLaserOn = ( m_hLaserDot.Get() != NULL );
	}

	void			StopLaser( void )
	{
		if ( m_hLaserDot )
		{
			UTIL_Remove( m_hLaserDot );
			m_hLaserDot = NULL;
		}
		m_bLaserOn = ( m_hLaserDot.Get() != NULL );
	}

	void			UpdateLaser( void )
	{
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( !pPlayer )
			return;

		// The dot is hidden during the reload animation and comes back after it
		if ( m_hLaserDot && GetActivity() == ACT_VM_RELOAD )
		{
			bool bLaserOn = m_bLaserOn;
			StopLaser();
			m_bLaserOn = bLaserOn;
		}
		else if ( GetActivity() != ACT_VM_RELOAD && m_bLaserOn && !m_hLaserDot )
		{
			StartLaser();
		}
		else if ( ( pPlayer->m_afButtonPressed & IN_ATTACK2 ) && GetActivity() != ACT_VM_RELOAD )
		{
			if ( m_hLaserDot != NULL )
				StopLaser();
			else
				StartLaser();
		}

		if ( m_hLaserDot )
		{
			trace_t tr;
			// An 8 unit wide box instead of a line, so the dot catches on targets slightly off the aim point
			WeaponPerformShotTraceHull( tr, Vector( -4, -4, -4 ), Vector( 4, 4, 4 ), MASK_SHOT & ~CONTENTS_WINDOW, COLLISION_GROUP_NONE );

			CBaseEntity *pTarget = NULL;
			if ( tr.DidHitNonWorldEntity() )
			{
				pTarget = tr.m_pEnt;
				if ( !pTarget || pTarget->m_takedamage == DAMAGE_NO )
					pTarget = NULL;
			}

			static_cast< CEnvLaserDot * >( m_hLaserDot.Get() )->Update( pTarget, tr.endpos, tr.plane.normal );
		}
	}
#endif

private:
	CNetworkHandle( CBaseEntity, m_hHomingGrenade );
	CNetworkVar( bool, m_bNeedReload );
	CNetworkVar( bool, m_bLaserOn );
#ifndef CLIENT_DLL
#ifdef _MSC_VER
	void			SetHomingGrenade( CBaseEntity *pRocket );
#endif
	EHANDLE			m_hLaserDot;
#endif
};

#if !defined( CLIENT_DLL ) && defined( _MSC_VER )
void CWeapon_RPG::SetHomingGrenade( CBaseEntity *pRocket )
{
	if ( m_hHomingGrenade )
		static_cast< CBlackMesaBaseDetonator * >( m_hHomingGrenade.Get() )->SetDetonateTimer( 0.0f );
	m_hHomingGrenade = pRocket;
}
#endif

IMPLEMENT_NETWORKCLASS_ALIASED( Weapon_RPG, DT_Weapon_RPG )

acttable_t	CWeapon_RPG::m_acttable[] = 
{
	{ ACT_RANGE_ATTACK1,               ACT_RANGE_ATTACK_SMG1,               true },
	{ ACT_IDLE,                        ACT_IDLE_SMG1,                       true },
	{ ACT_IDLE_ANGRY,                  ACT_IDLE_ANGRY_SMG1,                 true },
	{ ACT_IDLE_RELAXED,                ACT_IDLE_SMG1_RELAXED,               false },
	{ ACT_IDLE_AGITATED,               ACT_IDLE_ANGRY_SMG1,                 false },
	{ ACT_RUN_RELAXED,                 ACT_RUN_RIFLE_RELAXED,               false },
	{ ACT_IDLE_AIM_RELAXED,            ACT_IDLE_SMG1_RELAXED,               false },
	{ ACT_IDLE_AIM_AGITATED,           ACT_IDLE_ANGRY_SMG1,                 false },
	{ ACT_WALK_AIM_RELAXED,            ACT_WALK_RIFLE_RELAXED,              false },
	{ ACT_RUN_AIM_RELAXED,             ACT_RUN_RIFLE_RELAXED,               false },
	{ ACT_WALK_CROUCH,                 ACT_WALK_CROUCH_RIFLE,               true },
	{ ACT_RUN,                         ACT_RUN_RIFLE,                       true },
	{ ACT_RUN_CROUCH,                  ACT_RUN_CROUCH_RIFLE,                true },
	{ ACT_MP_STAND_IDLE,               ACT_BMMP_IDLE_RPG,                   false },
	{ ACT_MP_RUN,                      ACT_BMMP_RUN_RPG,                    false },
	{ ACT_MP_CROUCH_IDLE,              ACT_BMMP_IDLE_CROUCH_RPG,            false },
	{ ACT_MP_CROUCHWALK,               ACT_BMMP_WALK_CROUCH_RPG,            false },
	{ ACT_MP_GESTURE_RANGE_ATTACK,     ACT_BMMP_GESTURE_RANGE_ATTACK_RPG,   false },
	{ ACT_MP_GESTURE_RELOAD,           ACT_BMMP_GESTURE_RELOAD_RPG,         false },
	{ ACT_MP_JUMP,                     ACT_BMMP_JUMP_RPG,                   false },
	{ ACT_MP_JUMP_START,               ACT_BMMP_JUMP_START_RPG,             false },
	{ ACT_MP_JUMP_FLOAT,               ACT_BMMP_JUMP_FLOAT_RPG,             false },
	{ ACT_MP_JUMP_LAND,                ACT_BMMP_JUMP_LAND,                  false },
	{ ACT_MP_SWIM,                     ACT_BMMP_SWIM_RPG,                   false },
};

IMPLEMENT_ACTTABLE( CWeapon_RPG );

BEGIN_DATADESC( CWeapon_RPG )
#ifndef CLIENT_DLL
	DEFINE_FIELD( m_hHomingGrenade, FIELD_EHANDLE ),
	DEFINE_FIELD( m_bLaserOn, FIELD_BOOLEAN ),
#endif
END_DATADESC()

BEGIN_NETWORK_TABLE( CWeapon_RPG, DT_Weapon_RPG )
#ifdef CLIENT_DLL
	RecvPropEHandle( RECVINFO( m_hHomingGrenade ) ),
	RecvPropBool( RECVINFO( m_bNeedReload ) ),
	RecvPropBool( RECVINFO( m_bLaserOn ) ),
#else
	SendPropEHandle( SENDINFO( m_hHomingGrenade ) ),
	SendPropBool( SENDINFO( m_bNeedReload ) ),
	SendPropBool( SENDINFO( m_bLaserOn ) ),
#endif
END_NETWORK_TABLE()

#ifdef CLIENT_DLL
BEGIN_PREDICTION_DATA( CWeapon_RPG )
	DEFINE_PRED_FIELD( m_bNeedReload, FIELD_BOOLEAN, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_bLaserOn, FIELD_BOOLEAN, FTYPEDESC_INSENDTABLE ),
END_PREDICTION_DATA()
#endif

LINK_ENTITY_TO_CLASS( weapon_rpg, CWeapon_RPG );

int CWeapon_RPG::GetWeaponID( void ) const
{
	return WEAPON_RPG;
}

#ifndef CLIENT_DLL
int CWeapon_RPG::CapabilitiesGet( void )
{
	return bits_CAP_WEAPON_RANGE_ATTACK1;
}
#endif
