//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Tripmine
//
//=============================================================================//

#include "cbase.h"
#include "bms_weapon_base_thrown.h"
#include "npcevent.h"
#include "bms_shareddefs.h"
#include "in_buttons.h"

#ifndef CLIENT_DLL
#include "bms_player.h"
#include "bms_basedetenator.h"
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
#define CWeapon_Tripmine C_Weapon_Tripmine
#endif

ConVar sk_weapon_tripmine_max_active( "sk_weapon_tripmine_max_active", "10", FCVAR_NOTIFY | FCVAR_REPLICATED );

class CWeapon_Tripmine : public CBlackMesaBaseWeaponThrown
	, public iDetonatorDeathNotice
{
public:
	DECLARE_CLASS( CWeapon_Tripmine, CBlackMesaBaseWeaponThrown );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();
	DECLARE_DATADESC();
	DECLARE_ACTTABLE();

	CWeapon_Tripmine()
	{
		m_bFiresUnderwater = true;
		m_bAltFiresUnderwater = true;
	}

	virtual int		GetWeaponID( void ) const;

#ifndef CLIENT_DLL
	virtual void	Precache( void )
	{
		UTIL_PrecacheOther( DetenatorIDToClassname( DETENATOR_TRIPMINE ) );

		BaseClass::Precache();
	}
#endif

	virtual void	OnRestore( void )
	{
		BaseClass::OnRestore();

		if ( m_iState == WEAPON_IS_ACTIVE )
		{
			Deploy();
		}
	}

#ifdef _MSC_VER
	bool			CanPlaceOnEntity( CBaseEntity *pEntity ) const
	{
#ifndef CLIENT_DLL
		if ( !pEntity )
			return false;

		if ( pEntity->GetCollisionGroup() == COLLISION_GROUP_WEAPON || pEntity->GetCollisionGroup() == COLLISION_GROUP_PROJECTILE )
			return false;
#else
		if ( !pEntity || pEntity->GetCollisionGroup() == COLLISION_GROUP_WEAPON || pEntity->GetCollisionGroup() == COLLISION_GROUP_PROJECTILE )
			return false;
#endif

		if ( pEntity->IsPlayer() || pEntity->IsNPC() )
			return false;

		if ( !V_strncmp( "prop_physics", pEntity->GetClassname(), 13 ) || !V_strncmp( "prop_physics_override", pEntity->GetClassname(), 22 ) )
			return false;

		return true;
	}

#ifndef CLIENT_DLL
	void			UpdatePlacement( void )
	{
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( pPlayer )
		{
			trace_t tr;
			tr.startpos = pPlayer->Weapon_ShootPosition();
			tr.endpos = tr.startpos + pPlayer->GetAutoaimVector( 1.0f ) * 64;
			UTIL_TraceLine( tr.startpos, tr.endpos, MASK_SHOT, pPlayer, COLLISION_GROUP_NONE, &tr );

			if ( !CanPlaceOnEntity( tr.m_pEnt ) )
			{
				Lower();
				pPlayer->m_nButtons &= ~IN_ATTACK;
			}
			else
			{
				Ready();
				m_vecPlacementOrigin = tr.endpos;
				VectorAngles( tr.plane.normal, m_vecPlacementAngles );
			}
#line 95
		}
	}
#endif
#endif

	virtual void	ItemPostFrame( void )
	{
#ifdef _MSC_VER
#ifdef CLIENT_DLL
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( pPlayer )
		{
			trace_t tr;
			tr.startpos = pPlayer->Weapon_ShootPosition();
			tr.endpos = tr.startpos + pPlayer->GetAutoaimVector( 1.0f ) * 64;
			UTIL_TraceLine( tr.startpos, tr.endpos, MASK_SHOT, pPlayer, COLLISION_GROUP_NONE, &tr );

			if ( CanPlaceOnEntity( tr.m_pEnt ) )
			{
				Ready();
				m_vecPlacementOrigin = tr.endpos;
				VectorAngles( tr.plane.normal, m_vecPlacementAngles );
				return;
			}
			else
			{
				Lower();
				pPlayer->m_nButtons &= ~IN_ATTACK;
				return;
			}
		}
#else
		UpdatePlacement();
		BaseClass::ItemPostFrame();
#endif
#else
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( pPlayer )
		{
			trace_t tr;
			tr.startpos = pPlayer->Weapon_ShootPosition();
			tr.endpos = tr.startpos + pPlayer->GetAutoaimVector( 1.0f ) * 64;
			UTIL_TraceLine( tr.startpos, tr.endpos, MASK_SHOT, pPlayer, COLLISION_GROUP_NONE, &tr );

			CBaseEntity *pEntity = tr.m_pEnt;
			if ( !pEntity || pEntity->GetCollisionGroup() == COLLISION_GROUP_WEAPON || pEntity->GetCollisionGroup() == COLLISION_GROUP_PROJECTILE )
			{
				Lower();
				pPlayer->m_nButtons &= ~IN_ATTACK;
			}
			else if ( pEntity->IsPlayer() || pEntity->IsNPC() )
			{
				Lower();
				pPlayer->m_nButtons &= ~IN_ATTACK;
			}
			else if ( !V_strncmp( "prop_physics", pEntity->GetClassname(), 13 ) || !V_strncmp( "prop_physics_override", pEntity->GetClassname(), 22 ) )
			{
				Lower();
				pPlayer->m_nButtons &= ~IN_ATTACK;
			}
			else
			{
				Ready();
				m_vecPlacementOrigin = tr.endpos;
				VectorAngles( tr.plane.normal, m_vecPlacementAngles );
			}
#line 95
		}

		BaseClass::ItemPostFrame();
#endif
	}

	virtual void	PrimaryAttack( void )
	{
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( !pPlayer )
			return;

		pPlayer->DoAnimationEvent( PLAYERANIMEVENT_ATTACK_PRIMARY );
#ifndef CLIENT_DLL
		pPlayer->m_PainSoundTimer.Invalidate();
#endif

		SendWeaponAnimResetAttack( ACT_VM_PRIMARYATTACK, 0.0f );
		SetNextReload( gpGlobals->curtime + SequenceDuration() );

#ifndef CLIENT_DLL
		pPlayer->OnMyWeaponFired( this );
#endif
	}

#ifndef CLIENT_DLL
	void			RemoveAllTripmines( void )
	{
		for ( int i = m_TripmineList.Count() - 1; i >= 0; i-- )
		{
			CBlackMesaBaseDetonator *pTripmine = m_TripmineList[i];
			if ( pTripmine )
			{
				pTripmine->RemoveNotifier( this );
				pTripmine->SetDetonateTimer( 0 );
			}

			m_TripmineList.FastRemove( i );
		}
	}

	virtual void	UpdateOnRemove( void )
	{
		RemoveAllTripmines();
		BaseClass::UpdateOnRemove();
	}

	void			RemoveTripmine( CBlackMesaBaseDetonator *pDetonator )
	{
		if ( !pDetonator )
			return;

		int iIndex = m_TripmineList.Find( pDetonator );
		if ( m_TripmineList.IsValidIndex( iIndex ) )
		{
			CBlackMesaBaseDetonator *pMine = m_TripmineList[0];
			if ( pMine )
			{
				pMine->RemoveNotifier( this );
			}

			m_TripmineList.FastRemove( iIndex );
		}
	}

	virtual void	DeathNotice( CBlackMesaBaseDetonator *pDetonator )
	{
		RemoveTripmine( pDetonator );
	}

	void			AddTripmine( CBlackMesaBaseDetonator *pTripmine )
	{
		if ( pTripmine )
		{
			int nMaxActive = clamp( sk_weapon_tripmine_max_active.GetInt(), 1, 10 );
			if ( m_TripmineList.Count() >= nMaxActive )
			{
				if ( m_TripmineList[0] )
				{
					m_TripmineList[0]->Detonate();
				}

				RemoveTripmine( m_TripmineList[0] );
			}

			CHandle< CBlackMesaBaseDetonator > hTripmine = pTripmine;
			hTripmine->AddNotifier( this );
			m_TripmineList.AddToTail( hTripmine );
		}
	}

	virtual void	Operator_HandleAnimEvent( animevent_t *pEvent, CBaseCombatCharacter *pOperator )
	{
		switch ( pEvent->Event() )
		{
		case EVENT_WEAPON_THROW:
			{
				if ( !pOperator )
					return;

				Vector vecVelocity( 0, 0, 0 );
				Vector vecAngVelocity( 0, 0, 0 );

				CBlackMesaBaseDetonator *pTripmine = CBlackMesaBaseDetonator::Create( DETENATOR_TRIPMINE, m_vecPlacementOrigin, m_vecPlacementAngles, vecVelocity, vecAngVelocity, pOperator );
				AddTripmine( pTripmine );

				pOperator->RemoveAmmo( 1, GetPrimaryAmmoType() );
			}
			break;

		default:
			BaseClass::Operator_HandleAnimEvent( pEvent, pOperator );
			break;
		}
	}
#else
	virtual void	DeathNotice( CBlackMesaBaseDetonator *pDetonator ) {}
#endif

private:
	Vector			m_vecPlacementOrigin;
	QAngle			m_vecPlacementAngles;
#ifndef CLIENT_DLL
	CUtlVector< CHandle< CBlackMesaBaseDetonator > > m_TripmineList;
#endif
};

IMPLEMENT_NETWORKCLASS_ALIASED( Weapon_Tripmine, DT_Weapon_Tripmine )

acttable_t	CWeapon_Tripmine::m_acttable[] = 
{
	{ ACT_MP_STAND_IDLE,               ACT_BMMP_IDLE_TRIPMINE,              false },
	{ ACT_MP_RUN,                      ACT_BMMP_RUN_TRIPMINE,               false },
	{ ACT_MP_CROUCH_IDLE,              ACT_BMMP_IDLE_CROUCH_TRIPMINE,       false },
	{ ACT_MP_CROUCHWALK,               ACT_BMMP_WALK_CROUCH_TRIPMINE,       false },
	{ ACT_MP_GESTURE_RANGE_ATTACK,     ACT_BMMP_GESTURE_RANGE_ATTACK_TRIPMINE, false },
	{ ACT_MP_JUMP,                     ACT_BMMP_JUMP_TRIPMINE,              false },
	{ ACT_MP_JUMP_START,               ACT_BMMP_JUMP_START_TRIPMINE,        false },
	{ ACT_MP_JUMP_FLOAT,               ACT_BMMP_JUMP_FLOAT_TRIPMINE,        false },
	{ ACT_MP_JUMP_LAND,                ACT_BMMP_JUMP_LAND,                  false },
	{ ACT_MP_SWIM,                     ACT_BMMP_SWIM_TRIPMINE,              false },
};

IMPLEMENT_ACTTABLE( CWeapon_Tripmine );

BEGIN_DATADESC( CWeapon_Tripmine )
#ifndef CLIENT_DLL
	DEFINE_FIELD( m_vecPlacementOrigin, FIELD_VECTOR ),
	DEFINE_FIELD( m_vecPlacementAngles, FIELD_VECTOR ),
	DEFINE_UTLVECTOR( m_TripmineList, FIELD_EHANDLE ),
#endif
END_DATADESC()

BEGIN_NETWORK_TABLE( CWeapon_Tripmine, DT_Weapon_Tripmine )
END_NETWORK_TABLE()

#ifdef CLIENT_DLL
BEGIN_PREDICTION_DATA( CWeapon_Tripmine )
END_PREDICTION_DATA()
#endif

LINK_ENTITY_TO_CLASS( weapon_tripmine, CWeapon_Tripmine );

int CWeapon_Tripmine::GetWeaponID( void ) const
{
	return WEAPON_TRIPMINE;
}
