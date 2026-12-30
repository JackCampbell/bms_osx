//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Tau cannon beam. The server traces it for damage and sends one temp entity; the client runs the same
//			trace again for the effects. A beam reflects off surfaces hit at a shallow angle, and only the
//			first segment can go through a wall.
//			Splinter directions are random on both sides, so the drawn ones differ from the real ones.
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
#else
#include "c_basetempentity.h"
#include "iinput.h"
#include "fx_quad.h"
#include "particles_new.h"
#include "shot_manipulator.h"
#include "baseviewmodel_shared.h"
#include "engine/ivdebugoverlay.h"
#endif
#line 18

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
	int iDamageType = DMG_ENERGYBEAM | DMG_SHOCK;
	// Only shots above 45% charge can gib
	if ( flCharge < 0.45f ) iDamageType |= DMG_NEVERGIB;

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
	info.SetDamageForce( vecDir * info.GetDamage() * 100.0f + Vector( 0, 0, RandomFloat( 200, 400 ) ) );
	info.SetDamagePosition( vecOrigin );

	RadiusDamage( info, vecOrigin, sk_weapon_tau_beam_dmg_radius.GetFloat(), CLASS_NONE, m_pPlayer );
}

void CTauBeam::ApplyDamage( trace_t &tr, const Vector &vecDir, float flCharge )
{
	if ( !tr.m_pEnt )
		return;

	int iDamageType = DMG_ENERGYBEAM | DMG_SHOCK;
	if ( flCharge < 0.45f ) iDamageType |= DMG_NEVERGIB;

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
	info.SetDamageForce( vecDir * info.GetDamage() * 100.0f + Vector( 0, 0, RandomFloat( 200, 400 ) ) );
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

	bool bHitWater = ( enginetrace->GetPointContents( tr.endpos ) & MASK_WATER ) != 0;
	bool bHitSky = ( tr.surface.flags & ( SURF_SKY | SURF_WARP | SURF_NODRAW | SURF_HINT | SURF_SKIP ) ) != 0;

	if ( tr.DidHitNonWorldEntity() )
	{
		ApplyDamage( tr, vecDir, flCharge );
	}

	if ( bSplitBeam )
	{
		DevMsg( 2, "CTauBeam::ProgressBeam: Perform penetration and split tau beam..\n" );

		// Behind a wall the beam splits into 2 to 6 splinters (the loop uses <=) with full damage each. They reach 148
		// units from the FRONT of the wall, so less far behind a thick one.
		int iBeams = RandomInt( 1, 5 );
		float flSpreadMin = sk_weapon_tau_beam_spread_min.GetFloat();
		float flSpreadMax = sk_weapon_tau_beam_spread_max.GetFloat();

		CShotManipulator manipulator( vecDir );

		for ( int i = 0; i <= iBeams; i++ )
		{
			Vector vecSpread;
			vecSpread.x = ( (float)rand() / VALVE_RAND_MAX ) * ( flSpreadMax - flSpreadMin ) + flSpreadMin;
			vecSpread.y = ( (float)rand() / VALVE_RAND_MAX ) * ( flSpreadMax - flSpreadMin ) + flSpreadMin;
			vecSpread.z = ( (float)rand() / VALVE_RAND_MAX ) * ( flSpreadMax - flSpreadMin ) + flSpreadMin;

			Vector vecNormSpread = vecSpread.Normalized();
			Vector vecSplitDir = manipulator.ApplySpread( vecNormSpread );
			Vector vecStart = tr.endpos + vecSplitDir * 20.0f;
			Vector vecEnd = vecStart + vecSplitDir * 128.0f;

			trace_t trSplit;
			CTraceFilterTauBeamExclude filter( tr.m_pEnt, COLLISION_GROUP_NONE );
			UTIL_TraceLine( vecStart, vecEnd, TAU_BEAM_MASK, &filter, &trSplit );

			ApplyDamage( trSplit, vecSplitDir, flCharge );

			if ( developer.GetInt() >= 2 )
			{
				QAngle angSplit;
				VectorAngles( vecSplitDir, angSplit );
			}
		}
		return;
	}

	if ( bHitWater || bHitSky )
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
	m_pPlayer = ToBasePlayer( UTIL_PlayerByIndex( iPlayerIndex ) );
	if ( !m_pPlayer )
		return;

	m_vecOrigin = vecOrigin;
	m_angAngles = angAngles;
	m_flCharge = flCharge;
	m_pWeapon = pWeapon ? pWeapon : m_pPlayer->GetActiveWeapon();

	EmitBeam();
}

bool CTauBeam::ShouldReflect( const trace_t &tr, const Vector &vecDir, float flCharge )
{
	if ( tr.DidHitWorld() || tr.m_pEnt->m_takedamage == DAMAGE_NO )
	{
		// Below 0.5 = less than 30 degrees to the surface. Each reflection keeps 80% of the charge, and it ends below
		// 0.1: up to 10 bounces from a full charge, 3 from attack 1. Reflected beams cannot hit the shooter.
		float flDot = -DotProduct( tr.plane.normal, vecDir );
		if ( flDot < 0.5f )
		{
			Vector vecReflect = vecDir + tr.plane.normal * ( flDot * 2.0f );
			VectorNormalize( vecReflect );

			trace_t trReflect;
			UTIL_TraceLine( tr.endpos, tr.endpos + vecReflect * MAX_TRACE_LENGTH, TAU_BEAM_MASK, m_pPlayer, COLLISION_GROUP_NONE, &trReflect );

			ProgressBeam( trReflect, vecReflect, flCharge * 0.8f, false, false );
			return true;
		}
	}

	return false;
}

bool CTauBeam::ShouldPenetrate( const trace_t &tr, const Vector &vecDir, float flCharge, bool bUnused )
{
	if ( developer.GetInt() >= 2 )
	{
		debugoverlay->AddTextOverlay( tr.startpos, 5.0f, "Trace #1.." );
		debugoverlay->AddLineOverlay( tr.startpos, tr.endpos, 0, 255, 0, true, 5.0f );
	}

	if ( tr.DidHit() )
	{
		if ( tr.DidHitWorld() )
		{
			Vector vecStart = tr.endpos + vecDir * 2.0f;

			trace_t trExit;
			UTIL_TraceLine( vecStart, vecStart + vecDir * MAX_TRACE_LENGTH, TAU_BEAM_MASK, NULL, &trExit );

			if ( developer.GetInt() >= 2 )
			{
				debugoverlay->AddTextOverlay( trExit.startpos, 5.0f, "Trace #2.." );
				debugoverlay->AddLineOverlay( trExit.startpos, trExit.endpos, 255, 255, 0, true, 5.0f );
			}

			// Trace 2 starts inside the wall, and the engine then moves startpos to where the ray leaves it: the exit point.
			// So this really is the wall's thickness.
			float flMaxDepth = sk_weapon_tau_beam_penetration_depth.GetFloat();
#ifdef _MSC_VER
			const Vector &vecExit = trExit.startpos;
			float flDepth = floor( VectorLength( tr.endpos - vecExit ) );
#else
			float flDepth = floor( tr.endpos.DistTo( trExit.startpos ) );
#endif
			if ( flDepth <= flMaxDepth )
			{
				// tr.startpos is the gun end of the beam: this splash is around the shooter (who is immune), not the wall
				ApplyRadiusDamage( tr.startpos, tr.plane.normal, flCharge );
				ApplyRadiusDamage( trExit.startpos, trExit.plane.normal, flCharge );

				trace_t trSplit;
				memcpy( &trSplit, &tr, sizeof( trace_t ) );
				ProgressBeam( trSplit, vecDir, flCharge, false, true );
				return true;
			}
		}
	}

	return false;
#line 327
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

#ifdef CLIENT_DLL

#define TAU_BEAM_MASK	( MASK_SHOT | CONTENTS_SLIME | CONTENTS_WATER )

extern ConVar sk_weapon_tau_beam_undercharged_dmg;
extern ConVar sk_weapon_tau_beam_charged_dmg;
extern ConVar sk_weapon_tau_beam_penetration_depth;
extern ConVar sk_weapon_tau_beam_spread_min;
extern ConVar sk_weapon_tau_beam_spread_max;

class CTraceFilterTauBeamExclude : public CTraceFilterSimple
{
public:
	CTraceFilterTauBeamExclude( const IHandleEntity *passentity, int collisionGroup )
		: CTraceFilterSimple( passentity, collisionGroup )
	{
	}

	virtual bool ShouldHitEntity( IHandleEntity *pHandleEntity, int contentsMask )
	{
		CBaseEntity *pEntity = static_cast< IServerUnknown * >( pHandleEntity )->GetBaseEntity();
		if ( pEntity )
		{
			if ( pEntity->GetCollisionGroup() == COLLISION_GROUP_WEAPON )
				return false;

			if ( dynamic_cast< C_BaseViewModel * >( pEntity ) )
				return false;
		}

		return CTraceFilterSimple::ShouldHitEntity( pHandleEntity, contentsMask );
	}
};

class C_TE_TauBeam : public C_BaseTempEntity
{
public:
	DECLARE_CLASS( C_TE_TauBeam, C_BaseTempEntity );
	DECLARE_CLIENTCLASS();

	virtual void PostDataUpdate( DataUpdateType_t updateType )
	{
		m_vecAngles.z = 0.0f;
		CTauBeam beam( m_iPlayer + 1, m_vecOrigin, m_vecAngles, m_flIntialCharge, NULL );
	}

	int		m_iPlayer;
	float	m_flIntialCharge;
#if defined( BMS_WIN32 ) && defined( CLIENT_DLL ) && defined( _M_IX86 )
	CNetworkVector( m_vecOrigin );
#else
	Vector	m_vecOrigin;
#endif
	QAngle	m_vecAngles;
};

IMPLEMENT_CLIENTCLASS_EVENT( C_TE_TauBeam, DT_TE_TauBeam, CTE_TauBeam );

BEGIN_RECV_TABLE_NOBASE( C_TE_TauBeam, DT_TE_TauBeam )
	RecvPropInt( RECVINFO( m_iPlayer ) ),
	RecvPropFloat( RECVINFO( m_flIntialCharge ) ),
	RecvPropVector( RECVINFO( m_vecOrigin ) ),
	RecvPropFloat( RECVINFO( m_vecAngles[0] ) ),
	RecvPropFloat( RECVINFO( m_vecAngles[1] ) ),
END_RECV_TABLE()

void CTauBeam::ApplyDamage( trace_t &tr, const Vector &vecDir, float flCharge )
{
	if ( !tr.m_pEnt )
		return;

	int iDamageType = DMG_ENERGYBEAM | DMG_SHOCK;
	if ( flCharge < 0.45f )
		iDamageType |= DMG_NEVERGIB;

	float flDamage;
	if ( flCharge < 0.2f )
		flDamage = sk_weapon_tau_beam_undercharged_dmg.GetFloat() * 0.5f;
	else
		flDamage = RemapValClamped( flCharge, 0.2f, 1.0f, sk_weapon_tau_beam_undercharged_dmg.GetFloat(), sk_weapon_tau_beam_charged_dmg.GetFloat() );

	UTIL_ImpactTrace( &tr, flCharge, iDamageType );
}

void CTauBeam::DrawBeam( const trace_t &tr, const Vector &vecDir, float flCharge, bool bInitialBeam, bool bSplitBeam )
{
	Vector vecStart = tr.startpos;
	Vector vecEnd = tr.endpos;
	Vector vecForward, vecRight, vecUp;

	if ( bInitialBeam && !input->CAM_IsThirdPerson() && C_BasePlayer::IsLocalPlayer( m_pPlayer ) && m_pPlayer->GetViewModel( 0, true ) )
	{
		CNewParticleEffect *pEffect = m_pPlayer->GetViewModel( 0, true )->ParticleProp()->Create( "tau_beam_view", PATTACH_CUSTOMORIGIN, 0 );
		if ( pEffect )
		{
			C_BaseAnimating::AutoAllowBoneAccess boneaccess( true, true );

			QAngle angAngles;
			Vector vecOrigin;
			int iAttachment = m_pPlayer->GetViewModel( 0, true )->LookupAttachment( "Fire02" );
			m_pPlayer->GetViewModel( 0, true )->GetAttachment( iAttachment, vecOrigin, angAngles );

			AngleVectors( angAngles, &vecForward, &vecRight, &vecUp );

			pEffect->SetControlPoint( 0, vecOrigin );
			pEffect->SetControlPoint( 1, vecEnd );
			pEffect->SetControlPoint( 2, Vector( RemapValClamped( flCharge, 0.2f, 1.0f, 0.1f, 0.1f ), flCharge, flCharge ) );
			pEffect->SetControlPointOrientation( 0, vecForward, vecRight, vecUp );
		}
	}
	else if ( m_pPlayer->GetActiveWeapon() )
	{
		const char *pszEffect = bSplitBeam ? "tau_wave" : "tau_beam";
		CNewParticleEffect *pEffect = m_pPlayer->GetActiveWeapon()->ParticleProp()->Create( pszEffect, PATTACH_CUSTOMORIGIN, 0 );
		if ( pEffect )
		{
			vecForward = vecEnd - vecStart;
			VectorNormalize( vecForward );
			VectorVectors( vecForward, vecRight, vecUp );

			pEffect->SetControlPoint( 0, vecStart );
			pEffect->SetControlPoint( 1, vecEnd );
			pEffect->SetControlPoint( 2, Vector( RemapValClamped( flCharge, 0.2f, 1.0f, 0.1f, 0.1f ), flCharge, flCharge ) );
			pEffect->SetControlPointOrientation( 0, vecForward, vecRight, vecUp );
		}
	}
}

void CTauBeam::DrawImpact( const Vector &vecOrigin, const Vector &vecNormal, float flCharge )
{
	FXQuadData_t data;
	data.SetOrigin( vecOrigin );
	data.SetNormal( vecNormal );
	data.SetScale( RemapValClamped( flCharge, 0.2f, 1.0f, 20.0f, 64.0f ), 0.0f );
	data.SetAlpha( 0.75f, 0.0f );
	data.SetLifeTime( 5.0f );
	data.SetColor( 1.0f, 0.75f, 0.1f );
	data.SetAlphaBias( 1.0f );
	data.SetScaleBias( 1.0f );
	data.SetYaw( random->RandomInt( 0, 360 ), 0.5f );
	data.SetMaterial( "particle/fire" );
	FX_AddQuad( data );

	CNewParticleEffect *pEffect = m_pPlayer->ParticleProp()->Create( "tau_beam_glow", PATTACH_CUSTOMORIGIN, 0 );
	if ( pEffect )
	{
		Vector vecRight, vecUp;
		VectorVectors( vecNormal, vecRight, vecUp );

		pEffect->SetControlPoint( 0, vecOrigin );
		pEffect->SetControlPoint( 2, Vector( RemapValClamped( flCharge, 0.2f, 1.0f, 0.2f, 0.4f ), flCharge, flCharge ) );
		pEffect->SetControlPointOrientation( 0, vecNormal, vecRight, vecUp );
	}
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

	bool bHitWater = ( enginetrace->GetPointContents( tr.endpos ) & MASK_WATER ) != 0;
	bool bHitSky = ( tr.surface.flags & ( SURF_SKY | SURF_WARP | SURF_NODRAW | SURF_HINT | SURF_SKIP ) ) != 0;

	if ( tr.DidHitNonWorldEntity() )
	{
		ApplyDamage( tr, vecDir, flCharge );
	}

	DrawBeam( tr, vecDir, flCharge, bInitialBeam, false );

	if ( tr.DidHit() && !bHitWater && !bHitSky )
	{
		DrawImpact( tr.endpos, tr.plane.normal, flCharge );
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
			Vector vecSpread;
			vecSpread.x = ( (float)rand() / VALVE_RAND_MAX ) * ( flSpreadMax - flSpreadMin ) + flSpreadMin;
			vecSpread.y = ( (float)rand() / VALVE_RAND_MAX ) * ( flSpreadMax - flSpreadMin ) + flSpreadMin;
			vecSpread.z = ( (float)rand() / VALVE_RAND_MAX ) * ( flSpreadMax - flSpreadMin ) + flSpreadMin;

			Vector vecNormSpread = vecSpread.Normalized();
			Vector vecSplitDir = manipulator.ApplySpread( vecNormSpread );
			Vector vecStart = tr.endpos + vecSplitDir * 20.0f;
			Vector vecEnd = vecStart + vecSplitDir * 128.0f;

			trace_t trSplit;
			CTraceFilterTauBeamExclude filter( tr.m_pEnt, COLLISION_GROUP_NONE );
			UTIL_TraceLine( vecStart, vecEnd, TAU_BEAM_MASK, &filter, &trSplit );

			ApplyDamage( trSplit, vecSplitDir, flCharge );

			if ( developer.GetInt() >= 2 )
			{
				QAngle angSplit;
				VectorAngles( vecSplitDir, angSplit );
			}

			DrawBeam( trSplit, vecSplitDir, flCharge, false, true );

			if ( trSplit.DidHit() && !bHitWater && !bHitSky )
			{
				DrawImpact( trSplit.endpos, trSplit.plane.normal, flCharge );
			}
		}
		return;
	}

	if ( bHitWater || bHitSky )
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
	Vector vecForward;
	AngleVectors( m_angAngles, &vecForward );

	trace_t tr;
	CTraceFilterTauBeamExclude filter( m_pPlayer, COLLISION_GROUP_NONE );
	UTIL_TraceLine( m_vecOrigin, m_vecOrigin + vecForward * MAX_TRACE_LENGTH, MASK_SHOT, &filter, &tr );

	ProgressBeam( tr, vecForward, m_flCharge, true, false );
}

CTauBeam::CTauBeam( int iPlayerIndex, const Vector &vecOrigin, const QAngle &angAngles, float flCharge, CBaseCombatWeapon *pWeapon )
{
	m_pPlayer = ToBasePlayer( ClientEntityList().GetBaseEntity( iPlayerIndex ) );
	if ( !m_pPlayer )
		return;

	m_vecOrigin = vecOrigin;
	m_angAngles = angAngles;
	m_flCharge = flCharge;
	m_pWeapon = pWeapon ? pWeapon : m_pPlayer->GetActiveWeapon();

	EmitBeam();
}

bool CTauBeam::ShouldReflect( const trace_t &tr, const Vector &vecDir, float flCharge )
{
	if ( tr.DidHitWorld() || tr.m_pEnt->m_takedamage == DAMAGE_NO )
	{
		float flDot = -DotProduct( tr.plane.normal, vecDir );
		if ( flDot < 0.5f )
		{
			Vector vecReflect = vecDir + tr.plane.normal * ( flDot * 2.0f );
			VectorNormalize( vecReflect );

			trace_t trReflect;
			UTIL_TraceLine( tr.endpos, tr.endpos + vecReflect * MAX_TRACE_LENGTH, TAU_BEAM_MASK, m_pPlayer, COLLISION_GROUP_NONE, &trReflect );

			ProgressBeam( trReflect, vecReflect, flCharge * 0.8f, false, false );
			return true;
		}
	}

	return false;
}

bool CTauBeam::ShouldPenetrate( const trace_t &tr, const Vector &vecDir, float flCharge, bool bUnused )
{
	if ( developer.GetInt() >= 2 )
	{
		debugoverlay->AddTextOverlay( tr.startpos, 5.0f, "Trace #1.." );
		debugoverlay->AddLineOverlay( tr.startpos, tr.endpos, 0, 255, 0, true, 5.0f );
	}

	if ( tr.DidHit() )
	{
		if ( tr.DidHitWorld() )
		{
			Vector vecStart = tr.endpos + vecDir * 2.0f;
			Vector vecEnd = vecStart + vecDir * MAX_TRACE_LENGTH;

			trace_t trExit;
			UTIL_TraceLine( vecStart, vecEnd, TAU_BEAM_MASK, NULL, &trExit );

			if ( developer.GetInt() >= 2 )
			{
				debugoverlay->AddTextOverlay( trExit.startpos, 5.0f, "Trace #2.." );
				debugoverlay->AddLineOverlay( trExit.startpos, trExit.endpos, 255, 255, 0, true, 5.0f );
			}

			float flMaxDepth = sk_weapon_tau_beam_penetration_depth.GetFloat();
#ifdef _MSC_VER
			float flDepth = floor( VectorLength( tr.endpos - trExit.startpos ) );
#else
			float flDepth = floor( tr.endpos.DistTo( trExit.startpos ) );
#endif
			if ( flDepth <= flMaxDepth )
			{
				DrawImpact( trExit.startpos, trExit.plane.normal, flCharge );

				trace_t trSplit;
				memcpy( &trSplit, &tr, sizeof( trace_t ) );
				ProgressBeam( trSplit, vecDir, flCharge, false, true );
				return true;
			}
		}
	}

	return false;
}

#endif // CLIENT_DLL
