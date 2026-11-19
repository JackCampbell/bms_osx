//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Tau cannon beam: temp entity plus the server-side beam simulation
//			(damage, reflection off shallow surfaces, wall penetration).
//
//=============================================================================//

#include "cbase.h"
#include "te_tau_beam.h"

#ifndef CLIENT_DLL
#include "basetempentity.h"
#include "bms_player.h"
#include "ilagcompensationmanager.h"
#include "shot_manipulator.h"
#include "baseviewmodel_shared.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifndef CLIENT_DLL

#define TAU_BEAM_MASK	( MASK_SHOT | CONTENTS_SLIME | CONTENTS_WATER )

extern ConVar sk_weapon_tau_beam_undercharged_dmg;
extern ConVar sk_weapon_tau_beam_charged_dmg;
extern ConVar sk_weapon_tau_beam_dmg_radius;
extern ConVar sk_weapon_tau_beam_penetration_depth;
extern ConVar sk_weapon_tau_beam_spread_min;
extern ConVar sk_weapon_tau_beam_spread_max;

class CTE_TauBeam : public CBaseTempEntity
{
public:
	DECLARE_CLASS( CTE_TauBeam, CBaseTempEntity );
	DECLARE_SERVERCLASS();

	CTE_TauBeam( const char *name ) : CBaseTempEntity( name )
	{
	}

	CNetworkVar( int, m_iPlayer );
	CNetworkVar( float, m_flIntialCharge );
	CNetworkVector( m_vecOrigin );
	CNetworkQAngle( m_vecAngles );
};

class CTraceFilterTauBeamExclude : public CTraceFilterSimple
{
public:
	CTraceFilterTauBeamExclude( const IHandleEntity *passentity, int collisionGroup )
		: CTraceFilterSimple( passentity, collisionGroup )
	{
	}

	virtual bool ShouldHitEntity( IHandleEntity *pHandleEntity, int contentsMask );
};

IMPLEMENT_SERVERCLASS_ST_NOBASE( CTE_TauBeam, DT_TE_TauBeam )
	SendPropInt( SENDINFO( m_iPlayer ), 6, SPROP_UNSIGNED ),
	SendPropFloat( SENDINFO( m_flIntialCharge ) ),
	SendPropVector( SENDINFO( m_vecOrigin ), -1, SPROP_COORD_MP ),
	SendPropAngle( SENDINFO_VECTORELEM( m_vecAngles, 0 ), 13 ),
	SendPropAngle( SENDINFO_VECTORELEM( m_vecAngles, 1 ), 13 ),
END_SEND_TABLE()

static CTE_TauBeam g_TE_TauBeam( "Tau Beam" );

void TE_TauBeam( int iPlayerIndex, const Vector &vecOrigin, const QAngle &angAngles, float flCharge )
{
	CPASFilter filter( vecOrigin );
	filter.UsePredictionRules();

	g_TE_TauBeam.m_iPlayer = iPlayerIndex - 1;
	g_TE_TauBeam.m_vecOrigin = vecOrigin;
	g_TE_TauBeam.m_vecAngles = angAngles;
	g_TE_TauBeam.m_flIntialCharge = flCharge;

	g_TE_TauBeam.Create( filter, 0.0f );
}

void CTauBeam::ApplyRadiusDamage( const Vector &vecOrigin, const Vector &vecDir, float flCharge )
{
	int iDamageType = ( flCharge < 0.45f ) ? ( DMG_ENERGYBEAM | DMG_SHOCK | DMG_NEVERGIB ) : ( DMG_ENERGYBEAM | DMG_SHOCK );

	float flDamage;
	if ( flCharge >= 0.2f )
		flDamage = RemapValClamped( flCharge, 0.2f, 1.0f, sk_weapon_tau_beam_undercharged_dmg.GetFloat(), sk_weapon_tau_beam_charged_dmg.GetFloat() );
	else
		flDamage = sk_weapon_tau_beam_undercharged_dmg.GetFloat() * 0.5f;

	CTakeDamageInfo info;
	info.SetDamage( flDamage );
	info.SetAttacker( m_pPlayer );
	info.SetInflictor( m_pWeapon );
	info.SetDamageType( iDamageType );
	Vector vecForce = vecDir * info.GetDamage() * 100.0f + Vector( 0, 0, RandomFloat( 200, 400 ) );
	info.SetDamageForce( vecForce );
	info.SetDamagePosition( vecOrigin );

	RadiusDamage( info, vecOrigin, sk_weapon_tau_beam_dmg_radius.GetFloat(), CLASS_NONE, m_pPlayer );
}

void CTauBeam::ApplyDamage( trace_t &tr, const Vector &vecDir, float flCharge )
{
	if ( !tr.m_pEnt )
		return;

	int iDamageType = ( flCharge < 0.45f ) ? ( DMG_ENERGYBEAM | DMG_SHOCK | DMG_NEVERGIB ) : ( DMG_ENERGYBEAM | DMG_SHOCK );

	float flDamage;
	if ( flCharge < 0.2f )
		flDamage = sk_weapon_tau_beam_undercharged_dmg.GetFloat() * 0.5f;
	else
		flDamage = RemapValClamped( flCharge, 0.2f, 1.0f, sk_weapon_tau_beam_undercharged_dmg.GetFloat(), sk_weapon_tau_beam_charged_dmg.GetFloat() );

	CTakeDamageInfo info;
	info.SetDamage( flDamage );
	info.SetAttacker( m_pPlayer );
	info.SetInflictor( m_pWeapon );
	info.SetDamageType( iDamageType );
	Vector vecForce = vecDir * info.GetDamage() * 100.0f + Vector( 0, 0, RandomFloat( 200, 400 ) );
	info.SetDamageForce( vecForce );
	info.SetDamagePosition( tr.endpos );

	UTIL_ImpactTrace( &tr, flCharge, iDamageType );

	ClearMultiDamage();
	tr.m_pEnt->DispatchTraceAttack( info, vecDir, &tr );
	ApplyMultiDamage();
}

void CTauBeam::ProgressBeam( trace_t &tr, const Vector &vecDir, float flCharge, bool bInitialBeam, bool bSplitBeam )
{
	if ( flCharge < 0.1f )
	{
		DevMsg( 2, "CTauBeam::ProgressBeam: Early out: No charge left..\n" );
		return;
	}

	if ( tr.fraction == 1.0f || !tr.DidHit() || !tr.m_pEnt )
	{
		DevMsg( 2, "CTauBeam::ProgressBeam: Early out: Hit nothing..\n" );
		return;
	}

	int iContents = enginetrace->GetPointContents( tr.endpos );
	unsigned short nSurfaceFlags = tr.surface.flags;

	if ( tr.DidHitNonWorldEntity() )
	{
		ApplyDamage( tr, vecDir, flCharge );
	}

	if ( bSplitBeam )
	{
		DevMsg( 2, "CTauBeam::ProgressBeam: Perform penetration and split tau beam..\n" );

		int iBeams = RandomInt( 1, 5 );
		float flSpreadMin = sk_weapon_tau_beam_spread_min.GetFloat();
		float flSpreadMax = sk_weapon_tau_beam_spread_max.GetFloat();

		CShotManipulator manipulator( vecDir );

		for ( int i = 0; i <= iBeams; i++ )
		{
			Vector vecSpread( rand() * ( flSpreadMax - flSpreadMin ) / VALVE_RAND_MAX + flSpreadMin,
							  rand() * ( flSpreadMax - flSpreadMin ) / VALVE_RAND_MAX + flSpreadMin,
							  rand() * ( flSpreadMax - flSpreadMin ) / VALVE_RAND_MAX + flSpreadMin );
			VectorNormalize( vecSpread );

			Vector vecSplitDir = manipulator.ApplySpread( vecSpread );
			Vector vecStart = tr.endpos + vecSplitDir * 20.0f;

			trace_t trSplit;
			CTraceFilterTauBeamExclude filter( tr.m_pEnt, COLLISION_GROUP_NONE );
			UTIL_TraceLine( vecStart, vecStart + vecSplitDir * 128.0f, TAU_BEAM_MASK, &filter, &trSplit );

			ApplyDamage( trSplit, vecSplitDir, flCharge );

			if ( developer.GetInt() > 1 )
			{
				QAngle angSplit;
				VectorAngles( vecSplitDir, angSplit );
			}
		}
		return;
	}

	if ( ( iContents & MASK_WATER ) || ( nSurfaceFlags & ( SURF_SKY | SURF_WARP | SURF_NODRAW | SURF_HINT | SURF_SKIP ) ) )
		return;

	if ( ShouldReflect( tr, vecDir, flCharge ) )
	{
		DevMsg( 2, "CTauBeam::ProgressBeam: Performed reflection..\n" );
	}
	else if ( !bInitialBeam )
	{
		DevMsg( 2, "CTauBeam::ProgressBeam: Skipping penetration as we're not initial..\n" );
	}
	else if ( ShouldPenetrate( tr, vecDir, flCharge, false ) )
	{
		DevMsg( 2, "CTauBeam::ProgressBeam: Performed penetration.\n" );
	}
	else
	{
		DevMsg( 2, "CTauBeam::ProgressBeam: Did not perform penetration.\n" );
	}
}

void CTauBeam::EmitBeam( void )
{
	TE_TauBeam( m_pPlayer->entindex(), m_vecOrigin, m_angAngles, m_flCharge );
	ToBlackMesaPlayer( m_pPlayer )->NoteWeaponFired();

	lagcompensation->StartLagCompensation( m_pPlayer, LAG_COMPENSATE_HITBOXES );

	Vector vecForward;
	AngleVectors( m_angAngles, &vecForward );

	trace_t tr;
	CTraceFilterTauBeamExclude filter( m_pPlayer, COLLISION_GROUP_NONE );
	UTIL_TraceLine( m_vecOrigin, m_vecOrigin + vecForward * MAX_TRACE_LENGTH, MASK_SHOT, &filter, &tr );

	ProgressBeam( tr, vecForward, m_flCharge, true, false );

	lagcompensation->FinishLagCompensation( m_pPlayer );
}

CTauBeam::CTauBeam( int iPlayerIndex, const Vector &vecOrigin, const QAngle &angAngles, float flCharge, CBaseCombatWeapon *pWeapon )
{
	CBasePlayer *pPlayer = ToBasePlayer( UTIL_PlayerByIndex( iPlayerIndex ) );
	if ( !pPlayer )
	{
		m_pPlayer = NULL;
		return;
	}

	m_pPlayer = pPlayer;
	m_vecOrigin = vecOrigin;
	m_angAngles = angAngles;
	m_flCharge = flCharge;
	m_pWeapon = pWeapon ? pWeapon : pPlayer->GetActiveWeapon();

	EmitBeam();
}

bool CTauBeam::ShouldReflect( const trace_t &tr, const Vector &vecDir, float flCharge )
{
	if ( !tr.DidHitWorld() && tr.m_pEnt->m_takedamage != DAMAGE_NO )
		return false;

	float flDot = -DotProduct( vecDir, tr.plane.normal );
	if ( flDot >= 0.5f )
		return false;

	Vector vecReflect = vecDir + tr.plane.normal * ( flDot * 2.0f );
	VectorNormalize( vecReflect );

	trace_t trReflect;
	UTIL_TraceLine( tr.endpos, tr.endpos + vecReflect * MAX_TRACE_LENGTH, TAU_BEAM_MASK, m_pPlayer, COLLISION_GROUP_NONE, &trReflect );

	ProgressBeam( trReflect, vecReflect, flCharge * 0.8f, false, false );
	return true;
}

bool CTauBeam::ShouldPenetrate( const trace_t &tr, const Vector &vecDir, float flCharge, bool bUnused )
{
	if ( developer.GetInt() > 1 )
	{
		debugoverlay->AddTextOverlay( tr.startpos, 5.0f, "Trace #1.." );
		debugoverlay->AddLineOverlay( tr.startpos, tr.endpos, 0, 255, 0, true, 5.0f );
	}

	if ( !tr.DidHit() || !tr.DidHitWorld() )
		return false;

	Vector vecStart = tr.endpos + vecDir * 2.0f;

	trace_t trExit;
	UTIL_TraceLine( vecStart, vecStart + vecDir * MAX_TRACE_LENGTH, TAU_BEAM_MASK, NULL, &trExit );

	if ( developer.GetInt() > 1 )
	{
		debugoverlay->AddTextOverlay( trExit.startpos, 5.0f, "Trace #2.." );
		debugoverlay->AddLineOverlay( trExit.startpos, trExit.endpos, 255, 255, 0, true, 5.0f );
	}

	float flMaxDepth = sk_weapon_tau_beam_penetration_depth.GetFloat();
	float flDepth = floorf( ( tr.endpos - trExit.startpos ).Length() );
	if ( flDepth > flMaxDepth )
		return false;

	ApplyRadiusDamage( tr.endpos, tr.plane.normal, flCharge );
	ApplyRadiusDamage( trExit.startpos, trExit.plane.normal, flCharge );

	trace_t trSplit;
	V_memcpy( &trSplit, &tr, sizeof( trace_t ) );
	ProgressBeam( trSplit, vecDir, flCharge, false, true );
	return true;
}

bool CTraceFilterTauBeamExclude::ShouldHitEntity( IHandleEntity *pHandleEntity, int contentsMask )
{
	CBaseEntity *pEntity = static_cast< IServerUnknown * >( pHandleEntity )->GetBaseEntity();
	if ( pEntity )
	{
		if ( pEntity->GetCollisionGroup() == COLLISION_GROUP_WEAPON )
			return false;

		if ( dynamic_cast< CBaseViewModel * >( pEntity ) )
			return false;
	}

	return CTraceFilterSimple::ShouldHitEntity( pHandleEntity, contentsMask );
}

#endif // !CLIENT_DLL
