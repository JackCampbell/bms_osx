//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Base class of the Black Mesa melee weapons.
//
//=============================================================================//

#include "cbase.h"
#include "bms_weapon_base_melee.h"
#include "in_buttons.h"

#ifdef CLIENT_DLL
#include "c_bms_player.h"
#else
#include "bms_player.h"
#include "ilagcompensationmanager.h"
#include "soundent.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_NETWORKCLASS_ALIASED( BlackMesaBaseWeaponMelee, DT_BlackMesaBaseWeaponMelee )

BEGIN_NETWORK_TABLE( CBlackMesaBaseWeaponMelee, DT_BlackMesaBaseWeaponMelee )
#ifndef CLIENT_DLL
	SendPropExclude( "DT_LocalWeaponData", "m_iClip1" ),
	SendPropExclude( "DT_LocalWeaponData", "m_iClip1" ),
	SendPropExclude( "DT_LocalWeaponData", "m_iPrimaryAmmoType" ),
	SendPropExclude( "DT_LocalWeaponData", "m_iSecondaryAmmoType" ),
#endif
END_NETWORK_TABLE()

#ifndef CLIENT_DLL
BEGIN_PREDICTION_DATA( CBlackMesaBaseWeaponMelee )
END_PREDICTION_DATA()
#endif
#line 35

bool CBlackMesaBaseWeaponMelee::IsMeleeWeapon( void ) const
{
	return true;
}

void CBlackMesaBaseWeaponMelee::PrimaryAttack( void )
{
	Swing( WEAPON_ATTACK_PRIMARY );
}

float CBlackMesaBaseWeaponMelee::GetMeleeDamage( WeaponAttackMode_t mode ) const
{
	return GetBlackMesaWpnData().m_Attacks[mode].m_Melee.m_flDamage;
}

float CBlackMesaBaseWeaponMelee::GetMeleeRange( WeaponAttackMode_t mode ) const
{
	return GetBlackMesaWpnData().m_Attacks[mode].m_Melee.m_flRange;
}

float CBlackMesaBaseWeaponMelee::GetMeleeForce( WeaponAttackMode_t mode ) const
{
	return GetBlackMesaWpnData().m_Attacks[mode].m_Melee.m_flForce;
}

float CBlackMesaBaseWeaponMelee::GetFireRate( WeaponAttackMode_t mode ) const
{
	if ( m_bMeleeHit )
		return GetBlackMesaWpnData().m_Attacks[mode].m_Melee.m_flCycleHit;

	return GetBlackMesaWpnData().m_Attacks[mode].m_Melee.m_flCycleMiss;
}

void CBlackMesaBaseWeaponMelee::ItemPostFrame( void )
{
	CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
	if ( pPlayer && ( pPlayer->m_nButtons & IN_ATTACK ) )
	{
		if ( gpGlobals->curtime >= m_flNextPrimaryAttack )
		{
			PrimaryAttack();
			return;
		}
	}
	WeaponIdle();
#line 80
}

CBlackMesaBaseWeaponMelee::CBlackMesaBaseWeaponMelee()
{
	m_bMeleeHit = false;
}

// After the swing's box touches the world, finds the exact point to put the decal on by tracing at its corners
void FindHullIntersection( const Vector &vecSrc, trace_t &tr, const Vector &mins, const Vector &maxs, CBaseEntity *pEntity )
{
	int			i, j, k;
	float		distance;
	Vector minmaxs[2] = {mins, maxs};
	trace_t tmpTrace;
	Vector		vecHullEnd = tr.endpos;
	Vector		vecEnd;

	distance = 1e6f;

	vecHullEnd = vecSrc + ((vecHullEnd - vecSrc)*2);
	UTIL_TraceLine( vecSrc, vecHullEnd, MASK_SOLID, pEntity, COLLISION_GROUP_NONE, &tmpTrace );
	if ( tmpTrace.fraction < 1.0 )
	{
		tr = tmpTrace;
		return;
	}

	for ( i = 0; i < 2; i++ )
	{
		for ( j = 0; j < 2; j++ )
		{
			for ( k = 0; k < 2; k++ )
			{
				vecEnd.x = vecHullEnd.x + minmaxs[i][0];
				vecEnd.y = vecHullEnd.y + minmaxs[j][1];
				vecEnd.z = vecHullEnd.z + minmaxs[k][2];

				UTIL_TraceLine( vecSrc, vecEnd, MASK_SOLID, pEntity, COLLISION_GROUP_NONE, &tmpTrace );
				if ( tmpTrace.fraction < 1.0 )
				{
					float thisDistance = (tmpTrace.endpos - vecSrc).Length();
					if ( thisDistance < distance )
					{
						tr = tmpTrace;
						distance = thisDistance;
					}
				}
			}
		}
	}
}

void CBlackMesaBaseWeaponMelee::Swing( WeaponAttackMode_t mode )
{
	CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
	if ( !pPlayer )
		return;

#ifndef CLIENT_DLL
	if ( IsPredicted() )
	{
		pPlayer->NoteWeaponFired();
		lagcompensation->StartLagCompensation( pPlayer, LAG_COMPENSATE_BOUNDS );
	}
#endif

	SetHoldingAttackButton( mode );

	m_bMeleeHit = false;

	// A thin line is tried first. If it misses, a 32-unit box makes near misses count.
	static Vector vecMeleeMins( -16, -16, -16 );
	static Vector vecMeleeMaxs( 16, 16, 16 );

	Vector vecForward;
	AngleVectors( pPlayer->EyeAngles(), &vecForward );
	Vector vecSrc = pPlayer->Weapon_ShootPosition();
	Vector vecEnd = vecSrc + vecForward * GetMeleeRange( mode );

	trace_t tr;
	UTIL_TraceLine( vecSrc, vecEnd, MASK_SOLID, pPlayer, COLLISION_GROUP_NONE, &tr );

	if ( tr.fraction >= 1.0 )
	{
		UTIL_TraceHull( vecSrc, vecEnd, vecMeleeMins, vecMeleeMaxs, MASK_SOLID, pPlayer, COLLISION_GROUP_NONE, &tr );
		if ( tr.fraction < 1.0 )
		{
			CBaseEntity *pHit = tr.m_pEnt;
			if ( !pHit || pHit->IsBSPModel() )
				FindHullIntersection( vecSrc, tr, vecMeleeMins, vecMeleeMaxs, pPlayer );
			vecEnd = tr.endpos;
		}
	}
	else
	{
		vecEnd = tr.endpos;
	}

	bool bHit = tr.fraction < 1.0 && tr.m_pEnt;
	if ( bHit )
	{
		SendWeaponAnim( ACT_VM_HITCENTER );
		WeaponSound( MELEE_HIT );

		float flDamage = GetMeleeDamage( mode );

#ifndef CLIENT_DLL
		if ( tr.m_pEnt->m_takedamage != DAMAGE_NO )
		{
			CTakeDamageInfo info( this, pPlayer, this, flDamage, DMG_CLUB );
			if ( fabs( flDamage ) >= 1.0f )
			{
				// Divided by the damage, so changing the damage doesn't change how far things fly
				CalculateMeleeDamageForce( &info, vecForward, vecEnd, GetMeleeForce( mode ) * ( 1.0f / flDamage ) );
			}
			else
			{
				info.SetDamageForce( vec3_origin );
			}

			tr.m_pEnt->DispatchTraceAttack( info, vecForward, &tr );
			ApplyMultiDamage();
			TraceAttackToTriggers( info, vecSrc, vecEnd, vecForward );
		}
#line 210

		if ( tr.DidHit() )
		{
			// NPCs within 128 units hear a hit. A miss makes no sound for them.
			CSoundEnt::InsertSound( SOUND_COMBAT, pPlayer->GetAbsOrigin(), 128, 0.1f, GetOwner() );
		}
#endif

		m_bMeleeHit = true;
		// Decal and particles. On the client this is also what damages corpses, see c_bms_clientragdoll.cpp.
		UTIL_ImpactTrace( &tr, flDamage, DMG_CLUB );
	}
	else
	{
		SendWeaponAnim( ACT_VM_MISSCENTER );
		WeaponSound( MELEE_MISS );
	}

	AddViewKick( mode, 1.0f );
	pPlayer->DoAnimationEvent( PLAYERANIMEVENT_ATTACK_PRIMARY );

	SetNextPrimaryAttack( gpGlobals->curtime + GetFireRate( mode ), false );
	SetWeaponIdleTime( m_flNextPrimaryAttack );

#ifndef CLIENT_DLL
	if ( IsPredicted() )
	{
		lagcompensation->FinishLagCompensation( pPlayer );
	}
#endif

#ifndef CLIENT_DLL
	pPlayer->OnMyWeaponFired( this );
#endif
}
