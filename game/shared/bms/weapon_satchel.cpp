//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Satchel charge and its radio detonator. The radio is a second view model (index 1) shown together
//			with the charge. Attack 1 throws, attack 2 blows up every charge this weapon has thrown.
//			Removing the weapon also blows them up.
//
//=============================================================================//

#include "cbase.h"
#include "bms_weapon_base_thrown.h"
#include "npcevent.h"
#include "bms_shareddefs.h"

#ifndef CLIENT_DLL
#include "bms_player.h"
#include "bms_basedetenator.h"
#include "bms_viewmodel.h"
#include "soundent.h"
#include "saverestore_utlvector.h"
#endif
#ifdef CLIENT_DLL
#include "c_bms_player.h"
#include "bms_viewmodel.h"
#include "bms_basedetenator.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifdef CLIENT_DLL
#define CWeapon_Satchel C_Weapon_Satchel
#endif

#define SATCHEL_RADIO_VIEWMODEL		"models/weapons/v_satchel_radio.mdl"

// Sound context bit that soundent.h does not name: a thrown or launched explosive. Tentacles ignore such sounds.
#define SOUND_CONTEXT_BM_THROWN		0x40000000

// Charges one player can have out. Throwing one more detonates the oldest.
ConVar sk_weapon_satchel_max_active( "sk_weapon_satchel_max_active", "10", FCVAR_NOTIFY | FCVAR_REPLICATED );

#ifndef CLIENT_DLL
extern ConVar sk_detenator_satchel_airspeed;
#endif

class CWeapon_Satchel : public CBlackMesaBaseWeaponThrown
	, public iDetonatorDeathNotice
{
public:
	DECLARE_CLASS( CWeapon_Satchel, CBlackMesaBaseWeaponThrown );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();
	DECLARE_DATADESC();
	DECLARE_ACTTABLE();

	CWeapon_Satchel();
	virtual ~CWeapon_Satchel();

	virtual int		GetWeaponID( void ) const;
	virtual const char *GetViewModel( int viewmodelindex = 0 ) const;
	virtual int		GetWeaponFlags( void ) const;

	virtual void	Precache( void );
	virtual void	ItemBusyFrame( void );
	virtual void	SetViewModel( void );
	virtual bool	Deploy( void );
	virtual bool	Holster( CBaseCombatWeapon *pSwitchingTo = NULL );
	virtual void	OnRestore( void );
	virtual bool	HasAnyAmmo( void );
	virtual bool	Reload( void );
	virtual void	PrimaryAttack( void );
	virtual void	ItemPostFrame( void );
	virtual void	SecondaryAttack( void );

	void			SetNextRadioDeployTime( const float &flTime );
	float			GetNextRadioDeployTime( void ) const;
	void			CheckRadioDeploy( void );
	float			GetNextRadioIdleTime( void ) const;
	void			SetNextRadioIdleTime( const float &flTime );
	void			CheckRadioIdleAnim( void );

#ifndef CLIENT_DLL
	void			RemoveSatchel( CBlackMesaBaseDetonator *pSatchel );
	virtual void	DeathNotice( CBlackMesaBaseDetonator *pDetonator );
	bool			HasActiveSatchels( void );
	void			DetonateAllSatchels( void );
	void			AddSatchel( CBlackMesaBaseDetonator *pSatchel );

	virtual void	Operator_HandleAnimEvent( animevent_t *pEvent, CBaseCombatCharacter *pOperator );
#else
	virtual void	DeathNotice( CBlackMesaBaseDetonator *pDetonator ) {}
#endif

private:
	CNetworkVar( bool, m_bRadio );						// a charge is out and the radio is in hand
	CNetworkVar( float, m_flNextTurnKey );				// when the radio is drawn; FLT_MAX = not waiting
	CNetworkVar( float, m_flTimeRadioIdle );
#ifndef CLIENT_DLL
	CUtlVector< CHandle< CBlackMesaBaseDetonator > > m_SatchelList;
#endif
};

int CWeapon_Satchel::GetWeaponID( void ) const
{
	return WEAPON_SATCHEL;
}

IMPLEMENT_NETWORKCLASS_ALIASED( Weapon_Satchel, DT_Weapon_Satchel )

acttable_t	CWeapon_Satchel::m_acttable[] = 
{
	{ ACT_MP_STAND_IDLE,               ACT_BMMP_IDLE_SATCHEL,               false },
	{ ACT_MP_RUN,                      ACT_BMMP_RUN_SATCHEL,                false },
	{ ACT_MP_CROUCH_IDLE,              ACT_BMMP_IDLE_CROUCH_SATCHEL,        false },
	{ ACT_MP_CROUCHWALK,               ACT_BMMP_WALK_CROUCH_SATCHEL,        false },
	{ ACT_MP_GESTURE_RANGE_ATTACK,     ACT_BMMP_GESTURE_RANGE_ATTACK_SATCHEL, false },
	{ ACT_MP_JUMP,                     ACT_BMMP_JUMP_SATCHEL,               false },
	{ ACT_MP_JUMP_START,               ACT_BMMP_JUMP_START_SATCHEL,         false },
	{ ACT_MP_JUMP_FLOAT,               ACT_BMMP_JUMP_FLOAT_SATCHEL,         false },
	{ ACT_MP_JUMP_LAND,                ACT_BMMP_JUMP_LAND,                  false },
	{ ACT_MP_SWIM,                     ACT_BMMP_SWIM_SATCHEL,               false },
};

IMPLEMENT_ACTTABLE( CWeapon_Satchel );

BEGIN_DATADESC( CWeapon_Satchel )
#ifndef CLIENT_DLL
	DEFINE_FIELD( m_bRadio, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flNextTurnKey, FIELD_FLOAT ),
	DEFINE_FIELD( m_flTimeRadioIdle, FIELD_FLOAT ),
	DEFINE_UTLVECTOR( m_SatchelList, FIELD_EHANDLE ),
#endif
END_DATADESC()

BEGIN_NETWORK_TABLE( CWeapon_Satchel, DT_Weapon_Satchel )
#ifndef CLIENT_DLL
	SendPropBool( SENDINFO( m_bRadio ) ),
	SendPropFloat( SENDINFO( m_flNextTurnKey ) ),
	SendPropFloat( SENDINFO( m_flTimeRadioIdle ) ),
#else
	RecvPropBool( RECVINFO( m_bRadio ) ),
	RecvPropFloat( RECVINFO( m_flNextTurnKey ) ),
	RecvPropFloat( RECVINFO( m_flTimeRadioIdle ) ),
#endif
END_NETWORK_TABLE()

#ifdef CLIENT_DLL
BEGIN_PREDICTION_DATA( CWeapon_Satchel )
	DEFINE_PRED_FIELD( m_bRadio, FIELD_BOOLEAN, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_flNextTurnKey, FIELD_FLOAT, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_flTimeRadioIdle, FIELD_FLOAT, FTYPEDESC_INSENDTABLE ),
END_PREDICTION_DATA()
#endif

LINK_ENTITY_TO_CLASS( weapon_satchel, CWeapon_Satchel );

CWeapon_Satchel::~CWeapon_Satchel()
{
#ifndef CLIENT_DLL
	if ( HasActiveSatchels() )
		DetonateAllSatchels();
#endif
}

const char *CWeapon_Satchel::GetViewModel( int viewmodelindex ) const
{
	if ( viewmodelindex == 1 )
		return SATCHEL_RADIO_VIEWMODEL;

	return BaseClass::GetViewModel( viewmodelindex );
}

int CWeapon_Satchel::GetWeaponFlags( void ) const
{
	// With charges out the weapon can still be selected without ammo, or they could not be set off
	return BaseClass::GetWeaponFlags() | ( m_bRadio ? ITEM_FLAG_SELECTONEMPTY : 0 );
}

void CWeapon_Satchel::Precache( void )
{
	PrecacheModel( GetViewModel( 1 ) );
#ifndef CLIENT_DLL
	UTIL_PrecacheOther( DetenatorIDToClassname( DETENATOR_SATCHEL ) );
#endif

	BaseClass::Precache();
}

void CWeapon_Satchel::ItemBusyFrame( void )
{
	BaseClass::ItemBusyFrame();

	if ( HasPrimaryAmmo() )
		return;

	CBlackMesaViewModel *pViewModel = GetBlackMesaViewModel( 0 );
	if ( pViewModel && !pViewModel->IsEffectActive( EF_NODRAW ) )
	{
		SetViewmodelVisible( 0, false );
	}
}

void CWeapon_Satchel::SetViewModel( void )
{
	BaseClass::SetViewModel();

	CBlackMesaViewModel *pViewModel = GetBlackMesaViewModel( 1 );
	if ( pViewModel )
	{
		pViewModel->SetWeaponModel( GetViewModel( 1 ), this );
	}
}

bool CWeapon_Satchel::Deploy( void )
{
	SetViewmodelVisible( 1, m_bRadio );

	return BaseClass::Deploy();
}

bool CWeapon_Satchel::Holster( CBaseCombatWeapon *pSwitchingTo )
{
	SetViewmodelVisible( 1, false );

	return BaseClass::Holster( pSwitchingTo );
}

void CWeapon_Satchel::OnRestore( void )
{
	BaseClass::OnRestore();

	if ( m_iState == WEAPON_IS_ACTIVE )
	{
		Deploy();
	}
}

bool CWeapon_Satchel::HasAnyAmmo( void )
{
	return m_bRadio || BaseClass::HasAnyAmmo();
}

bool CWeapon_Satchel::Reload( void )
{
	if ( BaseClass::Reload() )
	{
		SetViewmodelVisible( 0, true );
		SetViewmodelVisible( 1, m_bRadio );
		return true;
	}

	return false;
}

void CWeapon_Satchel::PrimaryAttack( void )
{
	CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
	if ( !pPlayer )
		return;

	pPlayer->DoAnimationEvent( PLAYERANIMEVENT_ATTACK_PRIMARY );
#ifndef CLIENT_DLL
	pPlayer->m_PainSoundTimer.Invalidate();
#endif

	SendWeaponAnimResetAttack( ACT_VM_PRIMARYATTACK, 0.0f );
	SetNextSecondaryAttack( 0.0f, false );
	SetNextReload( m_flNextPrimaryAttack );

	if ( !m_bRadio )
	{
		m_bRadio = true;
		SetNextRadioDeployTime( gpGlobals->curtime + SequenceDuration() );
	}

#ifndef CLIENT_DLL
	pPlayer->OnMyWeaponFired( this );
#endif
}

void CWeapon_Satchel::ItemPostFrame( void )
{
	BaseClass::ItemPostFrame();

	CheckRadioDeploy();
	CheckRadioIdleAnim();
}

void CWeapon_Satchel::SecondaryAttack( void )
{
	if ( !m_bRadio )
		return;

	CBlackMesaViewModel *pViewModel = GetBlackMesaViewModel( 1 );
	if ( !pViewModel )
		return;

	int iSequence = pViewModel->SelectWeightedSequence( ACT_VM_SECONDARYATTACK );
	float flDuration = pViewModel->SequenceDuration( iSequence );

	if ( pViewModel->IsEffectActive( EF_NODRAW ) )
	{
		SetNextRadioDeployTime( FLT_MAX );
	}

	pViewModel->SendViewModelMatchingSequence( iSequence );

	SetNextPrimaryAttack( gpGlobals->curtime, false );
	SetNextSecondaryAttack( FLT_MAX, false );
	SetNextRadioIdleTime( gpGlobals->curtime + flDuration );

#ifndef CLIENT_DLL
	DetonateAllSatchels();
#endif

	WeaponSound( WPN_DOUBLE );

	m_bRadio = false;

	if ( !HasPrimaryAmmo() )
	{
		SetNextReload( gpGlobals->curtime + 0.2f );
	}
}

CWeapon_Satchel::CWeapon_Satchel()
{
	m_bFiresUnderwater = true;
	m_bAltFiresUnderwater = true;

	m_bRadio = false;
	m_flNextTurnKey = FLT_MAX;
	m_flTimeRadioIdle = FLT_MAX;
}

void CWeapon_Satchel::SetNextRadioDeployTime( const float &flTime )
{
	m_flNextTurnKey = flTime;
}

float CWeapon_Satchel::GetNextRadioDeployTime( void ) const
{
	return m_flNextTurnKey;
}

void CWeapon_Satchel::CheckRadioDeploy( void )
{
	if ( gpGlobals->curtime >= GetNextRadioDeployTime() )
	{
		CBlackMesaViewModel *pViewModel = GetBlackMesaViewModel( 1 );
		if ( !pViewModel )
			return;

		SetViewmodelVisible( 1, true );
		int iSequence = pViewModel->SelectWeightedSequence( ACT_VM_DRAW );
		pViewModel->SendViewModelMatchingSequence( iSequence );

		SetNextRadioDeployTime( FLT_MAX );
		SetNextRadioIdleTime( gpGlobals->curtime + pViewModel->SequenceDuration() );
	}
}

float CWeapon_Satchel::GetNextRadioIdleTime( void ) const
{
	return m_flTimeRadioIdle;
}

void CWeapon_Satchel::SetNextRadioIdleTime( const float &flTime )
{
	m_flTimeRadioIdle = flTime;
}

void CWeapon_Satchel::CheckRadioIdleAnim( void )
{
	if ( GetNextRadioIdleTime() <= gpGlobals->curtime )
	{
		CBlackMesaViewModel *pViewModel = GetBlackMesaViewModel( 1 );
		if ( !pViewModel )
			return;

		if ( m_bRadio )
		{
			int iSequence = pViewModel->SelectWeightedSequence( ACT_VM_IDLE );
			pViewModel->SendViewModelMatchingSequence( iSequence );
			SetNextRadioIdleTime( gpGlobals->curtime + pViewModel->SequenceDuration() );
		}
		else
		{
			SetViewmodelVisible( 1, false );
			SetNextRadioIdleTime( FLT_MAX );
		}
	}
}

#ifndef CLIENT_DLL
void CWeapon_Satchel::RemoveSatchel( CBlackMesaBaseDetonator *pSatchel )
{
	if ( !pSatchel )
		return;

	pSatchel->RemoveNotifier( this );
	m_SatchelList.FindAndRemove( pSatchel );
}

void CWeapon_Satchel::DeathNotice( CBlackMesaBaseDetonator *pDetonator )
{
	if ( pDetonator )
	{
		RemoveSatchel( pDetonator );
	}
}

bool CWeapon_Satchel::HasActiveSatchels( void )
{
	return m_SatchelList.Count() > 0;
}

void CWeapon_Satchel::DetonateAllSatchels( void )
{
	for ( int i = 0; i < m_SatchelList.Count(); i++ )
	{
		CHandle< CBlackMesaBaseDetonator > hSatchel = m_SatchelList[i];
		if ( hSatchel.IsValid() )
		{
			hSatchel->RemoveNotifier( this );
			hSatchel->Detonate();
		}
	}

	m_SatchelList.RemoveAll();
}
#endif

#ifndef CLIENT_DLL
void CWeapon_Satchel::AddSatchel( CBlackMesaBaseDetonator *pSatchel )
{
	if ( pSatchel )
	{
		int nMaxActive = sk_weapon_satchel_max_active.GetInt();
		while ( m_SatchelList.Count() >= nMaxActive )
		{
			CBlackMesaBaseDetonator *pOld = m_SatchelList[0];
			if ( pOld )
			{
				pOld->Detonate();
			}

			RemoveSatchel( m_SatchelList[0] );
		}

		CHandle< CBlackMesaBaseDetonator > hSatchel = pSatchel;
		hSatchel->AddNotifier( this );
		m_SatchelList.AddToTail( hSatchel );
	}
}

void CWeapon_Satchel::Operator_HandleAnimEvent( animevent_t *pEvent, CBaseCombatCharacter *pOperator )
{
	if ( pEvent && pOperator )
	{
		switch ( pEvent->Event() )
		{
		// Event 3005 in the throw animation: only now is the charge created and the ammo taken
		case EVENT_WEAPON_THROW:
			{
				float flSpeed = sk_detenator_satchel_airspeed.GetFloat();

				QAngle angAim;
				pOperator->GetAimAngles( angAim );

				Vector vecForward, vecUp;
				AngleVectors( angAim, &vecForward, NULL, &vecUp );

				Vector vecVelocity = vecForward * flSpeed;
				Vector vecAngVelocity( 750, RandomFloat( -750, 750 ), 0 );

				CSoundEnt::InsertSound( SOUND_COMBAT | SOUND_CONTEXT_BM_THROWN, pOperator->GetAbsOrigin(), (int)flSpeed, 0.0625f, pOperator, SOUNDENT_CHANNEL_WEAPON );

				CBlackMesaBaseDetonator *pSatchel = CBlackMesaBaseDetonator::Create( DETENATOR_SATCHEL, vecVelocity, vecAngVelocity, pOperator, NULL, CBlackMesaBaseDetonator::DETONATOR_THROW_ORIGIN_EYES );

				WeaponSound( SINGLE, 0.0f, true );

				AddSatchel( pSatchel );

				pOperator->RemoveAmmo( 1, GetPrimaryAmmoType() );
			}
			return;
		}
	}

	BaseClass::Operator_HandleAnimEvent( pEvent, pOperator );
}
#endif
