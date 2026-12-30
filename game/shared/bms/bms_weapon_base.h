//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Base class of all Black Mesa weapons (attack modes from the weapon
//			params, lowering, fidgets, sprint animations, NPC firing).
//
//=============================================================================//

#ifndef BMS_WEAPON_BASE_H
#define BMS_WEAPON_BASE_H
#ifdef _WIN32
#pragma once
#endif

#include "basecombatweapon_shared.h"
#include "bm_params_weapons.h"

#ifdef CLIENT_DLL
#define CBlackMesaBaseWeapon C_BlackMesaBaseWeapon
#define CBlackMesaPlayer C_BlackMesaPlayer
#define CBlackMesaViewModel C_BlackMesaViewModel
#endif

class CBlackMesaPlayer;
class CBlackMesaViewModel;

class CBlackMesaBaseWeapon : public CBaseCombatWeapon
{
public:
	DECLARE_CLASS( CBlackMesaBaseWeapon, CBaseCombatWeapon );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();
	DECLARE_DATADESC();

	CBlackMesaBaseWeapon();

	// CBaseEntity
	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual void	MakeTracer( const Vector &vecTracerSrc, const trace_t &tr, int iTracerType );

	// CBaseCombatWeapon
	virtual bool	IsPredicted( void ) const;
	virtual int		GetSubType( void );
	virtual void	Equip( CBaseCombatCharacter *pOwner );
	virtual bool	Deploy( void );
	virtual bool	Holster( CBaseCombatWeapon *pSwitchingTo = NULL );
	virtual void	ItemPreFrame( void );
	virtual void	ItemPostFrame( void );
	virtual void	ItemBusyFrame( void );
	virtual void	WeaponIdle( void );
	virtual bool	Reload( void );
	virtual void	PrimaryAttack( void );
	virtual Activity GetDrawActivity( void ) const;
	virtual WeaponAttackMode_t GetCurrentAttackMode( void ) const;
	virtual const Vector &GetBulletSpread( WeaponAttackMode_t mode ) const;
	virtual float	GetFireRate( WeaponAttackMode_t mode ) const;
	virtual int		GetMinBurst( void ) const;
	virtual int		GetMaxBurst( void ) const;
	virtual float	GetMinRestTime( void ) const;
	virtual float	GetMaxRestTime( void ) const;
	virtual int		GetRandomBurst( void ) const;
	virtual void	WeaponSound( WeaponSound_t sound_type, float soundtime = 0.0f, bool bSkipPrediction = false );
#ifndef CLIENT_DLL
	virtual void	OnPickedUp( CBaseCombatCharacter *pNewOwner );
#endif
	virtual void	AddViewmodelBob( CBaseViewModel *viewmodel, Vector &origin, QAngle &angles );
	virtual float	CalcViewmodelBob( void );
	virtual bool	ForceWeaponSwitch( void ) const;
	virtual float	GetWeaponFov( void ) const;
#ifndef CLIENT_DLL
	virtual void	Operator_HandleAnimEvent( animevent_t *pEvent, CBaseCombatCharacter *pOperator );
	virtual void	Operator_ForceNPCFire( CBaseCombatCharacter *pOperator, bool bSecondary );
#endif
	virtual bool	CanLower( void );
	virtual bool	Ready( void );
	virtual bool	Lower( void );

	// Overridable by each weapon. Most numbers (damage, spread, fire rate...) are not in code at all; they
	// come from the weapon's .dmx file, see bm_params_weapons.h.

	// CBlackMesaBaseWeapon
	virtual bool	ShouldResetLower( void ) const;
	virtual void	FireBullet( WeaponAttackMode_t mode );	// fires, plays the animations, takes the ammo and kicks the view
	virtual void	AddViewKick( WeaponAttackMode_t mode, float flScale );
	virtual bool	Using3DScope( void ) const;
	virtual bool	Has3DScope( void ) const;
	virtual bool	InIronsights( void ) const;
	virtual bool	InIronsightsScopePostprocess( void ) const;
	virtual bool	InIronsightTransition( void ) const;
	virtual float	GetIronsightTransitionDuration( void ) const;
	virtual float	GetIronsightTransitionRemainingTime( void ) const;
	virtual float	GetMeleeDamage( WeaponAttackMode_t mode ) const;
	virtual float	GetMeleeRange( WeaponAttackMode_t mode ) const;
	virtual float	GetMeleeForce( WeaponAttackMode_t mode ) const;
#ifndef CLIENT_DLL
	virtual bool	CanPlayPickupAnimation( void ) const;	// true when the long first-time pickup animation should play
#endif
#ifdef CLIENT_DLL
	bool			CanPlayPickupAnimation( void ) const	{ return false; }
#endif
#ifndef CLIENT_DLL
	virtual void	PrimaryAttackNPC( void );
	virtual void	SecondaryAttackNPC( void );
	virtual float	GetShotSoundRadius( void );			// how far NPCs hear a shot; only the hivehand and RPG use it
	virtual float	GetImpactSoundRadius( void );		// nothing calls this
#endif
#ifdef CLIENT_DLL
	virtual void	OnDataChanged( DataUpdateType_t updateType );
	virtual CStudioHdr *OnNewModel( void );
	virtual ShadowType_t ShadowCastType( void );
	virtual bool	ShouldPredict( void );
	virtual void	ProcessMuzzleFlashEvent( void );
	virtual bool	OnFireEvent( C_BaseViewModel *pViewModel, const Vector &origin, const QAngle &angles, int event, const char *options );
	virtual void	DrawCrosshair( void );

	virtual void	DoViewModelMuzzleEffects( CBlackMesaViewModel *pViewModel );
	virtual void	DoWorldModelMuzzleEffects( void );
	virtual void	CreateMuzzleFlashLight( C_BaseAnimating *pEntity, int iAttachment );
	virtual void	EjectShell( const Vector &vecOrigin, const QAngle &angAngles, int nCount );
	virtual void	EjectBrass( const Vector &vecOrigin, const QAngle &angAngles, const char *pszEffect );
	virtual float	GetChargeLevel( void ) const	{ return 0.0f; }	// C_Weapon_Tau; read by the TauCharge material proxy
#endif
	virtual void	OnSprintEntered( void );
	virtual void	OnSprintLeaved( void );
	virtual bool	ShouldPlaySprintAnim( void ) const;
	virtual Activity GetIdleActivity( void ) const;
	virtual bool	ShouldFidget( void );
	virtual int		GetShellCasingSound( void );

	using CBaseCombatWeapon::AddViewKick;

	// Black Mesa's CBaseCombatWeapon::GetWpnData() returns the weapon's params instance
	const weaponParams_t &GetBlackMesaWpnData( void ) const	{ return reinterpret_cast< const weaponParams_t & >( GetWpnData() ); }

	CBlackMesaPlayer	*GetBlackMesaPlayer( void ) const;
	CBlackMesaViewModel	*GetBlackMesaViewModel( int iViewModel ) const;
	void			SetViewmodelVisible( int iViewModel, bool bVisible );	// hides the model only, not the weapon
	void			SetNextPrimaryAttack( float flTime, bool bResetBurst );
	void			SetNextSecondaryAttack( float flTime, bool bResetBurst );
	void			WeaponPerformShotTrace( trace_t &tr, int iMask, int iCollisionGroup );	// from the eyes along the real aim, recoil included
	void			WeaponPerformShotTraceHull( trace_t &tr, const Vector &vecMins, const Vector &vecMaxs, int iMask, int iCollisionGroup );
	bool			ToggleLowered( void );
	bool			IsLowered( void ) const;
	void			UpdateButtons( void );
	bool			IsActivityAvailable( Activity activity );
	int				GetMuzzleAttachmentIndex( void ) const;
#ifdef CLIENT_DLL
	FORCEINLINE int	GetMuzzleAttachmentIndexInline( void ) const;
#endif
	int				GetWorldMuzzleAttachment( void ) const { return m_iMuzzleAttachment; }
	void			SendWeaponAnimResetAttack( Activity activity, float flRate );
	void			ResetFidgetTime( void );
	void			SetHoldingAttackButton( WeaponAttackMode_t mode )
	{
		if ( mode == WEAPON_ATTACK_PRIMARY )
			m_bHoldingAttack1Button = true;
		else
			m_bHoldingAttack2Button = true;
	}

protected:
#ifdef CLIENT_DLL
	// muzzle flash light preset (CNewRenderer::GetLightPreset "WeaponFlash.*")
	Color			m_MuzzleLightColor;
	float			m_flMuzzleLightIntensity;
	int				m_nMuzzleLightStyle;
#endif
	CNetworkVar( bool, m_bReleasedAttack1Button );		// tracked, but no weapon reads it
	CNetworkVar( bool, m_bReleasedAttack2Button );
	CNetworkVar( bool, m_bHoldingAttack1Button );		// held down since it last fired
	CNetworkVar( bool, m_bHoldingAttack2Button );
	CNetworkVar( float, m_flNextFidget );
	CNetworkVar( bool, m_bIsLowered );					// gun held down out of the way, ACT_VM_IDLE_LOWERED
	int				m_iMuzzleAttachment;
#ifndef CLIENT_DLL
	bool			m_bFirstDeploy;						// this weapon entity has not been drawn yet
#endif
};

#endif // BMS_WEAPON_BASE_H
