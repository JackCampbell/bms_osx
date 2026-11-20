//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Weapon bullet temp entity and shared bullet firing
//
//=============================================================================//

#include "cbase.h"
#include "te_bullet.h"
#include "decals.h"
#include "gamevars_shared.h"
#include "bms_shareddefs.h"
#include "bm_params_weapons.h"
#include "bms_weapon_base.h"
#include "ammodef.h"
#include "takedamageinfo.h"
#include "effect_dispatch_data.h"
#include "ispatialpartition.h"
#include "engine/IStaticPropMgr.h"
#include "debugoverlay_shared.h"
#ifdef CLIENT_DLL
#include "c_basetempentity.h"
#include "c_te_effect_dispatch.h"
#include "fx_impact.h"
#include "prediction.h"
#include "engine/ivdebugoverlay.h"
#include "bms_codelights.h"
#include "c_bms_player.h"
#else
#include "basetempentity.h"
#include "bms_player.h"
#include "ilagcompensationmanager.h"
#include "soundent.h"
#include "waterbullet.h"
#include "te_effect_dispatch.h"
#endif
#line 35
// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sv_showimpacts( "sv_showimpacts", "0", FCVAR_REPLICATED, "Shows client (red) and server (blue) bullet impact point (1=both, 2=client-only, 3=server-only)" );
ConVar sv_showplayerhitboxes( "sv_showplayerhitboxes", "0", FCVAR_REPLICATED, "Show lag compensated hitboxes for the specified player index whenever a player fires." );
ConVar sv_showdamage( "sv_showdamage", "0", FCVAR_REPLICATED, "Shows base damage below what sv_showimpacts would show, and if a player was hit he'll show the damage he took above it (as healthdamage (armorabsorbed)).  1 = show hits.  2 = show hits and misses" );
ConVar sv_showdebugtracers( "sv_showdebugtracers", "0", FCVAR_REPLICATED, "1: Shows a line following bullet path. Blue on client, red on server. (They should always match.) 2:Show autoaim candidates." );
ConVar BulletFFThroughWalls( "bullet_ff_through_walls", "0", FCVAR_REPLICATED );

#define MAX_BULLET_TRACE_ENTITIES	128
#define MAX_BULLET_TRACES			15

//-----------------------------------------------------------------------------
// Purpose: Collects the entities along a bullet's path and their traces, sorted by fraction
//-----------------------------------------------------------------------------
class CTraceBulletEntityEnumerator : public IPartitionEnumerator
{
public:
	struct BulletTrace_t
	{
		BulletTrace_t() : pCollideable( NULL ) {}
		BulletTrace_t( const BulletTrace_t &src ) { *this = src; pCollideable = src.pCollideable; }

		trace_t			trace;
		EHANDLE			hEntity;
		ICollideable	*pCollideable;
	};

	CTraceBulletEntityEnumerator() : m_Traces( DefLessFunc( float ) )
	{
	}

	virtual IterationRetval_t EnumElement( IHandleEntity *pHandleEntity )
	{
		if ( m_Entities.Count() >= MAX_BULLET_TRACE_ENTITIES )
			return ITERATION_STOP;

		m_Entities.AddToTail( pHandleEntity );
		return ITERATION_CONTINUE;
	}

	BulletTrace_t m_WorldTrace;
	CUtlVectorFixed< IHandleEntity *, MAX_BULLET_TRACE_ENTITIES > m_Entities;
	CUtlMap< float, BulletTrace_t > m_Traces;
};

// What every shot of one FireWeaponBullets call shares
struct WeaponBulletInfo_t
{
	CBaseCombatCharacter	*pShooter;
	weaponParams_t			*pWeaponInfo;
	bulletParams_t			*pBullet;
	Vector					vecSrc;
	Vector					vecTracerSrc;
	int						nMask;
	int						iDamageType;
	float					flPenetrationPowerSqr;
	float					flPenetrationMaxDistanceSqr;
	float					flCharacterPenetrationMaxDistanceSqr;
	bool					bStartInWater;
	bool					bDoWaterCheck;
	bool					bSingleShot;
};

// One shot's progress through the world
struct WeaponBulletPath_t
{
	CTraceBulletEntityEnumerator::BulletTrace_t tr;
	Vector		vecDir;
	Vector		vecEnd;
	float		flDistance;
	cplane_t	waterPlane;
	int			waterContents;
	Vector		vecWaterPos;
	bool		bHitWater;
	bool		bFirstHit;
	bool		bInWater;
	bool		bHitCharacter;
};

static void GetMaterialParameters( int iMaterial, float &flPenetrationModifier )
{
	switch ( iMaterial )
	{
		case CHAR_TEX_METAL :
			flPenetrationModifier = 0.5;
			break;
		case CHAR_TEX_DIRT :
			flPenetrationModifier = 0.5;
			break;
		case CHAR_TEX_CONCRETE :
			flPenetrationModifier = 0.4;
			break;
		case CHAR_TEX_GRATE	:
			flPenetrationModifier = 1.0;
			break;
		case CHAR_TEX_VENT :
			flPenetrationModifier = 0.5;
			break;
		case CHAR_TEX_TILE :
			flPenetrationModifier = 0.65;
			break;
		case CHAR_TEX_COMPUTER :
			flPenetrationModifier = 0.4;
			break;
		case CHAR_TEX_WOOD :
			flPenetrationModifier = 1.0;
			break;
		default :
			flPenetrationModifier = 1.0;
			break;
	}
}

#ifdef CLIENT_DLL
ConVar cl_impacteffects( "cl_impacteffects", "1", 0 );
ConVar cl_tracers( "cl_tracers", "1", 0 );
ConVar cl_impacteffects_limit_general( "cl_impacteffects_limit_general", "10", 0, "Limits the number of impact effects per frame" );
ConVar cl_impacteffects_limit_exit( "cl_impacteffects_limit_exit", "3", 0, "Limits the number of exit impact effects per frame" );
ConVar cl_impacteffects_limit_water( "cl_impacteffects_limit_water", "2", 0, "Limits the number of water impact effects per frame" );

static float s_flLastImpactTime;
static float s_flLastExitImpactTime;
static int s_nImpacts;
static int s_nExitImpacts;

// Counts impact effects started within 0.07 seconds of each other against the limit cvar
FORCEINLINE bool ImpactEffectsUnderLimit( float &flLastTime, int &nCount, const ConVar &limit )
{
	int n;
	if ( fabs( gpGlobals->curtime - flLastTime ) > 0.07 )
	{
		flLastTime = gpGlobals->curtime;
		n = 1;
	}
	else
	{
		n = nCount + 1;
	}
	nCount = n;

	return n <= limit.GetInt();
}

class CGroupedSound
{
public:
	string_t m_SoundName;
	Vector m_vPos;
};

CUtlVector<CGroupedSound> g_GroupedSounds;

// Called by the ImpactSound function.
static void ShotgunImpactSoundGroup( const char *pSoundName, const Vector &vEndPos )
{
	if ( !cl_impacteffects.GetBool() )
		return;

	int i;
	// Don't play the sound if it's too close to another impact sound.
	for ( i=0; i < g_GroupedSounds.Count(); i++ )
	{
		CGroupedSound *pSound = &g_GroupedSounds[i];

		if ( vEndPos.DistToSqr( pSound->m_vPos ) < 300*300 )
		{
			if ( Q_stricmp( pSound->m_SoundName, pSoundName ) == 0 )
				return;
		}
	}

	// Ok, play the sound and add it to the list.
	CLocalPlayerFilter filter;
	C_BaseEntity::EmitSound( filter, NULL, pSoundName, &vEndPos );

	i = g_GroupedSounds.AddToTail();
	g_GroupedSounds[i].m_SoundName = pSoundName;
	g_GroupedSounds[i].m_vPos = vEndPos;
}

static void StartGroupingSounds()
{
	SetImpactSoundRoute( ShotgunImpactSoundGroup );
	g_GroupedSounds.Purge();
}

static void EndGroupingSounds()
{
	g_GroupedSounds.Purge();
	SetImpactSoundRoute( NULL );
}

class CGroupedSoundsScope
{
public:
	CGroupedSoundsScope() { StartGroupingSounds(); }
	~CGroupedSoundsScope() { EndGroupingSounds(); }
};

ConVar nr_dev_shoot_lights_enabled( "nr_dev_shoot_lights_enabled", "0", FCVAR_CLIENTDLL );

//-----------------------------------------------------------------------------
// Purpose: Replays a weapon's bullets on clients that didn't predict them
//-----------------------------------------------------------------------------
class C_TEWeaponBullets : public C_BaseTempEntity
{
public:
	DECLARE_CLASS( C_TEWeaponBullets, C_BaseTempEntity );
	DECLARE_CLIENTCLASS();

	virtual void	PostDataUpdate( DataUpdateType_t updateType );

public:
	CHandle< C_BaseEntity > m_hShooter;
	Vector		m_vecOrigin;
	QAngle		m_vecAngles;
	int			m_iWeaponID;
	int			m_iSeed;
	int			m_iMode;
};

IMPLEMENT_CLIENTCLASS_EVENT( C_TEWeaponBullets, DT_TEWeaponBullets, CTEWeaponBullets );

BEGIN_RECV_TABLE_NOBASE( C_TEWeaponBullets, DT_TEWeaponBullets )
	RecvPropEHandle( RECVINFO_NAME( m_hShooter, shooter ) ),
	RecvPropVector( RECVINFO_NAME( m_vecOrigin, origin ) ),
	RecvPropFloat( RECVINFO_NAME( m_vecAngles[0], angles[0] ) ),
	RecvPropFloat( RECVINFO_NAME( m_vecAngles[1], angles[1] ) ),
	RecvPropInt( RECVINFO_NAME( m_iWeaponID, weaponId ) ),
	RecvPropInt( RECVINFO_NAME( m_iSeed, seed ) ),
	RecvPropInt( RECVINFO_NAME( m_iMode, attackMode ) ),
END_RECV_TABLE()

void WeaponBulletImpactEffects( WeaponBulletInfo_t &info, WeaponBulletPath_t &path )
{
	if ( !cl_impacteffects.GetBool() )
		return;

	if ( !info.bSingleShot && !path.bFirstHit )
		return;

	if ( !ImpactEffectsUnderLimit( s_flLastImpactTime, s_nImpacts, cl_impacteffects_limit_general ) )
		return;

	trace_t &tr = path.tr.trace;

	// Don't decal nodraw surfaces, except windows
	if ( ( tr.surface.flags & SURF_NODRAW ) && !( tr.contents & CONTENTS_WINDOW ) )
		return;

	if ( tr.surface.flags & ( SURF_SKY | SURF_HINT | SURF_SKIP ) )
		return;

	if ( path.bHitWater && path.bInWater == info.bStartInWater &&
		 DotProduct( tr.endpos, path.waterPlane.normal ) < path.waterPlane.dist )
	{
		path.bInWater = !path.bInWater;
	}

	if ( !path.bInWater )
	{
		C_BaseEntity *pEntity = tr.m_pEnt;
		if ( !friendlyfire.GetBool() && pEntity )
		{
			int iTeam = info.pShooter->GetTeamNumber();
			if ( iTeam == pEntity->GetTeamNumber() && ( iTeam == FIRST_GAME_TEAM || iTeam == FIRST_GAME_TEAM + 1 ) )
				return;
		}

		UTIL_ImpactTrace( &tr, info.pBullet->m_flDamage, info.iDamageType );
	}
	else
	{
		CEffectData data;
		data.m_vStart = tr.startpos;
		data.m_vOrigin = tr.endpos;
		data.m_nDamageType = info.iDamageType;
		DispatchEffect( "RagdollImpact", data );
	}
}

void FireWeaponBullets( C_BaseCombatCharacter *pShooter, const Vector &vOrigin, const QAngle &vAngles, int iWeaponID, int iMode, int iSeed )
{
	if ( !pShooter )
		return;

	if ( !weaponParams_t::GetWeaponInfo( iWeaponID ) )
		return;

	CGroupedSoundsScope groupSounds;

	pShooter->FireWeaponBullets( vOrigin, vAngles, iWeaponID, iMode, iSeed );

	CBlackMesaBaseWeapon *pWeapon = dynamic_cast< CBlackMesaBaseWeapon * >( pShooter->GetActiveWeapon() );
	if ( ( !IsLocalPlayerEntity( ToBasePlayer( pShooter ) ) || pShooter->IsNPC() ) && pWeapon )
	{
		Vector vecOrigin = pWeapon->GetAbsOrigin();
		QAngle angAngles = pWeapon->GetAbsAngles();
		pWeapon->GetAttachment( "ejectbrass", vecOrigin, angAngles );

		const char *pszBrass = NULL;
		switch ( pWeapon->GetWeaponID() ) {
		case WEAPON_MP5: pszBrass = "mp5-primary-attack-thirdperson"; break;
		case WEAPON_SHOTGUN: pszBrass = "shotgun-primary-attack-thirdperson"; break;
		default: break; }
		if ( pszBrass ) pWeapon->EjectBrass( vecOrigin, angAngles, pszBrass );
		else pWeapon->EjectShell( vecOrigin, angAngles, 1 );
	}
}

void C_TEWeaponBullets::PostDataUpdate( DataUpdateType_t updateType )
{
	C_BaseEntity *pEntity = m_hShooter.Get();
	C_BaseCombatCharacter *pShooter = pEntity ? pEntity->MyCombatCharacterPointer() : NULL;
	if ( !pShooter )
		return;


	m_vecAngles.z = 0;

	CUserCmd cmd;
	cmd.random_seed = m_iSeed;
	C_BaseEntity::SetPredictionRandomSeed( &cmd );

	FireWeaponBullets( pShooter, m_vecOrigin, m_vecAngles, m_iWeaponID, m_iMode, m_iSeed );
}
#endif // CLIENT_DLL

#ifndef CLIENT_DLL
//-----------------------------------------------------------------------------
// Purpose: Tells clients to replay a weapon's bullets
//-----------------------------------------------------------------------------
class CTEWeaponBullets : public CBaseTempEntity
{
public:
	DECLARE_CLASS( CTEWeaponBullets, CBaseTempEntity );
	DECLARE_SERVERCLASS();

	CTEWeaponBullets( const char *name ) : CBaseTempEntity( name )
	{
	}

public:
	CNetworkHandle( CBaseCombatCharacter, shooter );
	CNetworkVector( origin );
	CNetworkQAngleXYZ( angles );
	CNetworkVar( int, weaponId );
	CNetworkVar( int, seed );
	CNetworkVar( int, attackMode );
};

IMPLEMENT_SERVERCLASS_ST_NOBASE( CTEWeaponBullets, DT_TEWeaponBullets )
	SendPropEHandle( SENDINFO( shooter ) ),
	SendPropVector( SENDINFO( origin ), -1, SPROP_COORD_MP_LOWPRECISION ),
	SendPropAngle( SENDINFO_VECTORELEM( angles, 0 ), 10 ),
	SendPropAngle( SENDINFO_VECTORELEM( angles, 1 ), 10 ),
	SendPropInt( SENDINFO( weaponId ), 5, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( seed ), 0, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( attackMode ), 2, SPROP_UNSIGNED ),
END_SEND_TABLE()

// Singleton
static CTEWeaponBullets g_TEWeaponBullets( "WeaponBullets" );

void TE_FireWeaponBullets( CBaseCombatCharacter *pShooter, const Vector &vOrigin, const QAngle &vAngles, int iWeaponID, int iMode, int iSeed )
{
	if ( !pShooter )
		return;

	CPASFilter filter( vOrigin );
	filter.UsePredictionRules();

	g_TEWeaponBullets.shooter = CHandle< CBaseCombatCharacter >( pShooter );
	g_TEWeaponBullets.origin = vOrigin;
	g_TEWeaponBullets.angles.Init( vAngles.x, vAngles.y, vAngles.z );
	g_TEWeaponBullets.weaponId = iWeaponID;
	g_TEWeaponBullets.seed = iSeed;
	g_TEWeaponBullets.attackMode = iMode;

	g_TEWeaponBullets.Create( filter, 0 );
}

void FireWeaponBullets( CBaseCombatCharacter *pShooter, const Vector &vOrigin, const QAngle &vAngles, int iWeaponID, int iMode, int iSeed )
{
	if ( !pShooter )
		return;

	if ( !weaponParams_t::GetWeaponInfo( iWeaponID ) )
		return;

	TE_FireWeaponBullets( pShooter, vOrigin, vAngles, iWeaponID, iMode, iSeed );

	if ( pShooter->IsPlayer() )
	{
		CBlackMesaPlayer *pPlayer = static_cast< CBlackMesaPlayer * >( pShooter );
		pPlayer->NoteWeaponFired();

		lagcompensation->StartLagCompensation( pPlayer, LAG_COMPENSATE_HITBOXES_ALONG_RAY );
		pShooter->FireWeaponBullets( vOrigin, vAngles, iWeaponID, iMode, iSeed );
		lagcompensation->FinishLagCompensation( pPlayer );
	}
	else
	{
		pShooter->FireWeaponBullets( vOrigin, vAngles, iWeaponID, iMode, iSeed );
	}
}
#endif // !CLIENT_DLL

//-----------------------------------------------------------------------------
// Purpose: Traces a weapon's bullets: spread, entity and world penetration,
//			damage on the server, impact effects and tracers on the client
//-----------------------------------------------------------------------------
void CBaseCombatCharacter::FireWeaponBullets( const Vector &vecOrigin, const QAngle &vecAngles, int iWeaponID, int iMode, int iSeed )
{
#ifdef CLIENT_DLL
	if ( prediction->InPrediction() && !prediction->IsFirstTimePredicted() )
		return;
#endif

	weaponParams_t *pWeaponInfo = weaponParams_t::GetWeaponInfo( iWeaponID );
	if ( !pWeaponInfo )
		return;

	if ( sv_showplayerhitboxes.GetInt() > 0 )
	{
		CBasePlayer *lagPlayer = UTIL_PlayerByIndex( sv_showplayerhitboxes.GetInt() );
		if ( lagPlayer )
		{
#ifdef CLIENT_DLL
			lagPlayer->DrawClientHitboxes( 4, true );
#else
			lagPlayer->DrawServerHitboxes( 4, true );
#endif
		}
	}

	CBasePlayer *pPlayer = ToBasePlayer( this );

	CTraceFilterSimpleList filterShooter( COLLISION_GROUP_NONE );
	filterShooter.AddEntityToIgnore( this );

	WeaponBulletInfo_t info;
	info.pShooter = this;
	info.pWeaponInfo = pWeaponInfo;
	if ( pPlayer )
		info.pBullet = &pWeaponInfo->m_Attacks[iMode].m_Bullet;
	else
		info.pBullet = &pWeaponInfo->m_NPCAttack.m_Bullet;

	bulletParams_t *pBullet = info.pBullet;

	int iDamageType = GetAmmoDef()->DamageType( pWeaponInfo->m_nPrimaryAmmoType );
	if ( iDamageType <= 0 )
		iDamageType = ( pWeaponInfo->m_nPrimaryAmmoType == 4 ) ? ( DMG_BULLET | DMG_NEVERGIB | DMG_BUCKSHOT ) : ( DMG_BULLET | DMG_NEVERGIB );

	// only the shotgun's secondary attack can gib
	if ( iWeaponID != WEAPON_SHOTGUN || iMode != 1 )
		iDamageType |= DMG_NEVERGIB;

	info.vecSrc = vecOrigin;
	info.nMask = MASK_SHOT;

	if ( pPlayer )
	{
		info.vecTracerSrc = pPlayer->Weapon_ShootPosition();
	}
	else
	{
		bool bHaveMuzzle = false;
		CBaseCombatWeapon *pWeapon = GetActiveWeapon();
		if ( pWeapon && pWeapon->IsBaseCombatWeapon() )
		{
			int iAttachment = static_cast< CBlackMesaBaseWeapon * >( pWeapon )->GetMuzzleAttachmentIndex();
			if ( iAttachment != -1 && pWeapon->GetAttachment( iAttachment, info.vecTracerSrc ) )
				bHaveMuzzle = true;
		}

		if ( !bHaveMuzzle )
			info.vecTracerSrc = vecOrigin;
	}

	info.pShooter = this;
	info.flPenetrationPowerSqr = pBullet->m_flPenetrationPower * pBullet->m_flPenetrationPower;
	info.flPenetrationMaxDistanceSqr = pBullet->m_flPenetrationMaxDistance * pBullet->m_flPenetrationMaxDistance;
	info.flCharacterPenetrationMaxDistanceSqr = pBullet->m_flCharacterPenetrationMaxDistance * pBullet->m_flCharacterPenetrationMaxDistance;
	info.iDamageType = iDamageType;

#ifdef CLIENT_DLL
	info.bDoWaterCheck = engine->DoesLevelContainWater();
	if ( info.bDoWaterCheck )
		info.bStartInWater = ( enginetrace->GetPointContents( info.vecTracerSrc, MASK_WATER ) & ( CONTENTS_WATER | CONTENTS_SLIME ) ) != 0;
	else
		info.bStartInWater = false;
#else
	info.bDoWaterCheck = false;
	info.bStartInWater = false;
#endif

	int nShots = pBullet->m_nShotCount;
	info.bSingleShot = ( nShots == 1 );

	Vector vecForward, vecRight, vecUp;
	AngleVectors( vecAngles, &vecForward, &vecRight, &vecUp );

	float flMoveScale = 1.0f;
#ifndef CLIENT_DLL
	CBaseCombatCharacter *pShooter = this;
	if ( !pPlayer && pShooter )
	{
		Vector vecVelocity;
		pShooter->GetVelocity( &vecVelocity, NULL );
		float flSpeed = MIN( vecVelocity.Length() * ( 1.0f / 120.0f ), 1.0f );
		flMoveScale = Lerp( flSpeed, 1.0f, pBullet->m_flNPCMovementInaccuracyPenaltyMultiplier );
	}
#endif

	ConVarRef skill( "skill" );
	float flSkillDelta = pBullet->m_flSkillInaccuracyPenaltyDelta;
	float flSkillPenalty = clamp( ( skill.GetFloat() - 2.0f ) * flSkillDelta, 0.0f, 1.0f );
	float flSpreadScale = ( 1.0f - flSkillPenalty ) * flMoveScale;

	for ( int iShot = 0; iShot < nShots; iShot++ )
	{
		RandomSeed( ++iSeed );

		float flAngle = RandomFloat( -M_PI_F, M_PI_F );
		float flRadius = sqrtf( RandomFloat( 0.0f, 1.0f ) );
		float flRadiusSqrt = sqrtf( flRadius );
		float flBias = IsPlayer() ? 1.0f : RandomFloat( 0.0f, 0.5f );

		float flSin = sinf( flAngle );
		float flCos = cosf( flAngle );

		float flScale = Lerp( flBias, flRadiusSqrt, flRadius );
		float x = pBullet->m_vecSpread.x * flSpreadScale * flCos * flScale;
		float y = flSpreadScale * pBullet->m_vecSpread.y * flSin * flScale;

		Vector vecDir = vecForward + x * vecRight + y * vecUp;
		VectorNormalizeFast( vecDir );

		CTraceFilterSimpleList filterEntities( COLLISION_GROUP_NONE );
		CTraceFilterChain filter( &filterShooter, &filterEntities );
		ITraceFilter *pFilter = &filter;

		float flRange = pBullet->m_flRangeMax;
		Vector vecEnd = info.vecSrc + vecDir * flRange;
		Vector vecStart = info.vecSrc;

		WeaponBulletPath_t path;
		path.flDistance = 0.0f;
		path.bInWater = info.bStartInWater;
		if ( info.bDoWaterCheck )
		{
			trace_t waterTrace;
			CTraceFilterHitAll waterFilter;
			UTIL_TraceLine( info.vecSrc, vecEnd, CONTENTS_WATER | CONTENTS_SLIME, &waterFilter, &waterTrace );
			path.bHitWater = ( waterTrace.fraction != 1.0f );
			path.waterPlane = waterTrace.plane;
			path.waterContents = waterTrace.contents;
			path.vecWaterPos = waterTrace.endpos;
		}
		else
		{
			path.bHitWater = false;
		}
		path.vecDir = vecDir;
		path.vecEnd = vecEnd;
		path.bFirstHit = true;
		path.bHitCharacter = false;

		trace_t trFirst;
		trFirst.startpos = vecStart;
		trFirst.endpos = vecEnd;
		trFirst.fraction = 1.0f;
		trFirst.allsolid = false;
		trFirst.startsolid = false;
		trFirst.fractionleftsolid = 0;
		trFirst.m_pEnt = NULL;
		trace_t trLast;
		trLast = trFirst;

		CTraceBulletEntityEnumerator enumerator;

		int nLayers = (int)MAX( 1.0f, pBullet->m_flPenetrationNumLayers );
#ifdef CLIENT_DLL
		ClientEntityList().SetDeferDeletion( true );
#endif
		if ( nLayers >= 1 )
		{
			for ( int iTrace = MAX_BULLET_TRACES; iTrace > 0; iTrace-- )
			{
				Ray_t ray;
				ray.Init( vecStart, vecEnd );

				enumerator.m_Entities.RemoveAll();
				enumerator.m_Traces.RemoveAll();

				CTraceBulletEntityEnumerator::BulletTrace_t trWorld;
				CTraceFilterWorldOnly worldFilter;
				enginetrace->TraceRay( ray, MASK_SOLID & ~CONTENTS_GRATE, &worldFilter, &trWorld.trace );
				if ( !trWorld.trace.startsolid )
				{
					trWorld.hEntity = trWorld.trace.m_pEnt;
					enumerator.m_WorldTrace = trWorld;

					Ray_t rayWorld;
					rayWorld.Init( trWorld.trace.startpos, trWorld.trace.endpos );
#ifdef CLIENT_DLL
					partition->EnumerateElementsAlongRay( PARTITION_CLIENT_SOLID_EDICTS | PARTITION_CLIENT_RESPONSIVE_EDICTS, rayWorld, false, &enumerator );
#else
					partition->EnumerateElementsAlongRay( PARTITION_ENGINE_SOLID_EDICTS, rayWorld, false, &enumerator );
#endif
					bool bAllSolid = false;
					for ( int i = 0; i < enumerator.m_Entities.Count(); i++ )
					{
						IHandleEntity *pHandleEntity = enumerator.m_Entities[i];
						if ( !pHandleEntity )
							continue;

						if ( !staticpropmgr->IsStaticProp( pHandleEntity ) && !pFilter->ShouldHitEntity( pHandleEntity, info.nMask ) )
							continue;

						trWorld.pCollideable = enginetrace->GetCollideable( pHandleEntity );
						if ( !trWorld.pCollideable )
							continue;

						enginetrace->ClipRayToCollideable( rayWorld, info.nMask, trWorld.pCollideable, &trWorld.trace );
						if ( trWorld.trace.allsolid )
						{
							bAllSolid = true;
							break;
						}

						if ( trWorld.trace.fraction < 1.0f )
						{
							trWorld.hEntity = trWorld.trace.m_pEnt;
							enumerator.m_Traces.Insert( trWorld.trace.fraction, trWorld );
						}
					}

					if ( !bAllSolid && enumerator.m_WorldTrace.trace.DidHit() )
					{
						enumerator.m_Traces.Insert( 1.0f, enumerator.m_WorldTrace );
					}
				}

				if ( enumerator.m_WorldTrace.trace.startsolid )
					break;

				int nTraces = enumerator.m_Traces.Count();
				for ( unsigned short i = enumerator.m_Traces.FirstInorder(); nTraces > 0 && i != enumerator.m_Traces.InvalidIndex(); i = enumerator.m_Traces.NextInorder( i ), nTraces-- )
				{
					path.tr = enumerator.m_Traces[i];

					bool bHitGrate;
					float flPenetrationModifier;
					int iEnterMaterial;
					bool bLastLayer;
					bool bHitCharacter;
					bool bCharacterPenetration;
					trace_t trExit;
					{
						if ( path.tr.trace.m_pEnt )
						{
							CBaseCombatCharacter *pBCC = path.tr.trace.m_pEnt->MyCombatCharacterPointer();
							if ( pBCC )
								filterEntities.AddEntityToIgnore( pBCC );

							CBaseEntity *pEntity = path.tr.trace.m_pEnt;
							if ( pEntity )
							{
								if ( path.tr.hEntity.Get() != pEntity )
								{
									DevWarning( "Multi-trace error: encountered a recycled entity %p (%s)!\n", pEntity, pEntity->GetClassname() );
									goto next;
								}

								if ( pEntity->IsPlayer() )
								{
									int iTeam = pEntity->GetTeamNumber();
									if ( iTeam == info.pShooter->GetTeamNumber() && ( iTeam == FIRST_GAME_TEAM || iTeam == FIRST_GAME_TEAM + 1 ) )
									{
										if ( ( !path.bFirstHit && !BulletFFThroughWalls.GetBool() ) || path.bHitCharacter )
											goto stop;
									}
								}
							}
						}

						/************* MATERIAL DETECTION ***********/
						surfacedata_t *pSurfaceData = physprops->GetSurfaceData( path.tr.trace.surface.surfaceProps );
						iEnterMaterial = pSurfaceData->game.material;

						// since some railings in de_inferno are CONTENTS_GRATE but CHAR_TEX_CONCRETE, we'll trust the
						// CONTENTS_GRATE and use a high damage modifier.
						if ( ( path.tr.trace.contents & CONTENTS_GRATE ) && iEnterMaterial == CHAR_TEX_GRATE )
						{
							bHitGrate = true;
							flPenetrationModifier = 1.0f;
						}
						else
						{
							bHitGrate = false;
							GetMaterialParameters( iEnterMaterial, flPenetrationModifier );
						}

#ifdef CLIENT_DLL
						if ( sv_showimpacts.GetInt() == 1 || sv_showimpacts.GetInt() == 2 )
						{
							// draw red client impact markers
							debugoverlay->AddBoxOverlay( path.tr.trace.endpos, Vector(-2,-2,-2), Vector(2,2,2), QAngle( 0, 0, 0), 255,0,0,127, 4 );

							if ( path.tr.trace.m_pEnt && path.tr.trace.m_pEnt->IsPlayer() )
							{
								C_BasePlayer *player = ToBasePlayer( path.tr.trace.m_pEnt );
								player->DrawClientHitboxes( 4, true );
							}
						}
#else
						if ( sv_showimpacts.GetInt() == 1 || sv_showimpacts.GetInt() == 3 )
						{
							// draw blue server impact markers
							NDebugOverlay::Box( path.tr.trace.endpos, Vector(-2,-2,-2), Vector(2,2,2), 0,0,255,127, 4 );

							if ( path.tr.trace.m_pEnt && path.tr.trace.m_pEnt->IsPlayer() )
							{
								CBasePlayer *player = ToBasePlayer( path.tr.trace.m_pEnt );
								player->DrawServerHitboxes( 4, true );
							}
						}
#endif

						bHitCharacter = path.tr.trace.m_pEnt && path.tr.trace.m_pEnt->MyCombatCharacterPointer();

#ifdef CLIENT_DLL
						WeaponBulletImpactEffects( info, path );
#else
						// This just keeps track of sounds for AIs (it doesn't play anything).
						Vector vecSoundOrigin = path.tr.trace.endpos;
						if ( path.tr.trace.fraction != 1.0f )
							vecSoundOrigin += path.tr.trace.plane.normal * 4.6f;
						CSoundEnt::InsertSound( SOUND_BULLET_IMPACT, vecSoundOrigin, 320, 0.5f, info.pShooter );
#endif

						float flDistanceSqr = ( path.tr.trace.endpos - info.vecSrc ).LengthSqr();

						bCharacterPenetration = false;
						if ( bHitCharacter )
						{
							path.bHitCharacter = true;
							if ( info.flCharacterPenetrationMaxDistanceSqr != 0.0f )
								bCharacterPenetration = ( flDistanceSqr <= info.flCharacterPenetrationMaxDistanceSqr );
						}

#ifndef CLIENT_DLL
						if ( path.tr.trace.m_pEnt )
						{
							ClearMultiDamage();

							float flDistance = sqrtf( flDistanceSqr );
							float flDamage = pBullet->m_flDamage;
							if ( flDistance != 0.0f )
							{
								float flRangeModifier = powf( pBullet->m_flRangeModifier, flDistance * 0.002f );
								if ( flDistance <= pBullet->m_flRangeMin || pBullet->m_flRangeMin <= 0.0f )
								{
									flDamage *= flRangeModifier;
								}
								else if ( flDistance <= pBullet->m_flRangeMax )
								{
									flDamage *= Gain( ( flDistance - pBullet->m_flRangeMin ) / ( pBullet->m_flRangeMin - pBullet->m_flRangeMax ) + 1.0f, 0.8f ) * flRangeModifier;
								}
								else
								{
									flDamage = 0.0f;
								}
							}

							CTakeDamageInfo dmgInfo( info.pShooter, info.pShooter, flDamage, info.iDamageType );
							if ( info.pShooter )
							{
								dmgInfo.SetWeapon( info.pShooter->GetActiveWeapon() );
								dmgInfo.SetInflictor( info.pShooter->GetActiveWeapon() );
							}
							CalculateBulletDamageForce( &dmgInfo, info.pWeaponInfo->m_nPrimaryAmmoType, path.vecDir, path.tr.trace.endpos, 0.4f );
							dmgInfo.SetAmmoType( info.pWeaponInfo->m_nPrimaryAmmoType );
							if ( !path.bFirstHit )
								dmgInfo.SetDamageCustom( 1 );

							if ( sv_showdamage.GetInt() == 2 || ( sv_showdamage.GetInt() == 1 && path.tr.trace.m_pEnt->IsPlayer() ) )
							{
								char szText[20];
								V_snprintf( szText, sizeof( szText ), "%f", dmgInfo.GetDamage() );
								Vector vecTextPos = path.tr.trace.endpos;
								vecTextPos.z -= 3.0f;
								NDebugOverlay::Text( vecTextPos, szText, false, 4.0f );
							}

							path.tr.trace.m_pEnt->DispatchTraceAttack( dmgInfo, path.vecDir, &path.tr.trace );
							ApplyMultiDamage();
						}
#endif

						bLastLayer = ( nLayers == 1 );
						if ( ( bLastLayer && !bHitGrate && !bCharacterPenetration ) ||
							 ( info.flPenetrationMaxDistanceSqr > 0.0f && info.flPenetrationMaxDistanceSqr < flDistanceSqr ) )
							goto stop;

						if ( !path.tr.pCollideable )
						{
							// step out of the world brush
							Vector vecStep = path.vecDir * 12.0f;
							trExit.startpos = path.tr.trace.endpos;
							int nSteps = 3;
							while ( true )
							{
								trExit.startpos += vecStep;
								if ( !( enginetrace->GetPointContents( trExit.startpos ) & MASK_SOLID ) )
									break;
								if ( --nSteps == 0 )
									goto stop;
							}

							Ray_t rayExit;
							rayExit.Init( trExit.startpos, path.tr.trace.endpos );
							CTraceFilterWorldOnly exitFilter;
							enginetrace->TraceRay( rayExit, MASK_SOLID, &exitFilter, &trExit );
							if ( trExit.startsolid )
								goto stop;
						}
						else
						{
							Ray_t rayExit;
							rayExit.Init( path.vecEnd, path.tr.trace.endpos );
							enginetrace->ClipRayToCollideable( rayExit, info.nMask, path.tr.pCollideable, &trExit );
							if ( !bHitCharacter && !bHitGrate )
							{
								if ( trExit.startsolid || ( trExit.endpos - path.tr.trace.endpos ).LengthSqr() >= 24.0f * 24.0f )
									goto stop;
							}
						}

						path.flDistance = ( trExit.endpos - info.vecSrc ).Length();
						vecStart = trExit.endpos;

						if ( bCharacterPenetration )
							goto next;

						// get material at exit point
						surfacedata_t *pExitSurfaceData = physprops->GetSurfaceData( trExit.surface.surfaceProps );
						int iExitMaterial = pExitSurfaceData->game.material;

						if ( ( trExit.contents & CONTENTS_WINDOW ) && iExitMaterial == CHAR_TEX_GLASS && bHitGrate )
							goto next;

						if ( bLastLayer )
							goto stop;

						// if enter & exit point is wood or metal we assume this is
						// a hollow crate or barrel and give a penetration bonus
						if ( iEnterMaterial == iExitMaterial )
						{
							if ( iExitMaterial == CHAR_TEX_METAL || iExitMaterial == CHAR_TEX_WOOD )
								flPenetrationModifier *= 2;
						}

						// check if bullet has enough power to penetrate this distance for this material
						if ( flPenetrationModifier * flPenetrationModifier * info.flPenetrationPowerSqr < ( trExit.endpos - path.tr.trace.endpos ).LengthSqr() )
							goto stop;

#ifdef CLIENT_DLL
						if ( ImpactEffectsUnderLimit( s_flLastExitImpactTime, s_nExitImpacts, cl_impacteffects_limit_exit ) )
						{
							// bullet did penetrate object, exit Decal
							trExit.startpos = trExit.endpos;
							UTIL_ImpactTrace( &trExit, pBullet->m_flDamage, info.iDamageType );
						}
#endif
						goto record;
					}

				stop:
					path.flDistance = FLT_MAX;
				record:
					trLast = path.tr.trace;
					if ( path.bFirstHit )
					{
						path.bFirstHit = false;
						trFirst = path.tr.trace;
					}

					if ( --nLayers == 0 )
						goto done;
				next:
					if ( path.flDistance >= flRange )
						goto done;
				}
			}
		}
	done:

#ifdef CLIENT_DLL
		ClientEntityList().SetDeferDeletion( false );

		if ( sv_showdebugtracers.GetBool() )
		{
			NDebugOverlay::HorzArrow( info.vecTracerSrc, trFirst.endpos, 0.2f, 0, 0, 255, 255, true, 5.0f );
		}

		if ( nr_dev_shoot_lights_enabled.GetBool() )
		{
			newCodeLight_Point_t *pLight = g_NewRenderer.CreateCodePointLight( 0 );
			if ( pLight )
			{
				CodeLightDieTime( pLight ) = -1.0f;
				pLight->m_bActive = true;
				CodeLightSetOrigin( pLight, info.vecTracerSrc + ( trFirst.endpos - info.vecTracerSrc ) * 0.99f );
				pLight->m_vecColor.x = random->RandomInt( 0, 255 );
				pLight->m_vecColor.y = random->RandomInt( 0, 255 );
				pLight->m_vecColor.z = random->RandomInt( 0, 255 );
				pLight->m_flMaxDist = 1.0f;
				CodeLightUnknown34( pLight ) = 1.0f;
				pLight->m_nUnknown34[1] = 2;
				pLight->m_flRange = random->RandomFloat( 250.0f, 500.0f );
				g_NewRenderer.AddCodeLight( pLight );
			}
		}

		if ( !info.bStartInWater || info.pShooter->GetWaterLevel() < WL_Eyes )
		{
			if ( cl_tracers.GetBool() )
			{
				info.pShooter->MakeTracer( info.vecTracerSrc, trFirst, GetAmmoDef()->TracerType( info.pWeaponInfo->m_nPrimaryAmmoType ) );
			}
		}

		if ( path.bHitWater )
		{
			int iMinSplash = GetAmmoDef()->MinSplashSize( info.pWeaponInfo->m_nPrimaryAmmoType );
			int iMaxSplash = GetAmmoDef()->MaxSplashSize( info.pWeaponInfo->m_nPrimaryAmmoType );

			CEffectData	data;
			data.m_vOrigin = path.vecWaterPos;
			data.m_vNormal = path.waterPlane.normal;
			data.m_flScale = random->RandomFloat( iMinSplash, iMaxSplash );
			if ( path.waterContents & CONTENTS_SLIME )
			{
				data.m_fFlags |= FX_WATER_IN_SLIME;
			}

			DispatchEffect( "gunshotsplash", data );
		}
#else
		ClearMultiDamage();
		CTakeDamageInfo triggerInfo( info.pShooter, info.pShooter, pBullet->m_flDamage, info.iDamageType );
		CalculateBulletDamageForce( &triggerInfo, info.pWeaponInfo->m_nPrimaryAmmoType, path.vecDir, trLast.endpos );
		triggerInfo.SetAmmoType( info.pWeaponInfo->m_nPrimaryAmmoType );
		info.pShooter->TraceAttackToTriggers( triggerInfo, info.vecSrc, trLast.endpos, path.vecDir );
		ApplyMultiDamage();

		if ( sv_showdebugtracers.GetBool() )
		{
			NDebugOverlay::VertArrow( info.vecTracerSrc, trFirst.endpos, 0.2f, 255, 0, 0, 255, true, 5.0f );
		}

		if ( info.bStartInWater && info.pShooter->GetWaterLevel() > WL_Waist && path.vecDir.z <= 0.0f )
		{
			CWaterBullet *pWaterBullet = ( CWaterBullet * )CreateEntityByName( "waterbullet" );
			if ( pWaterBullet )
			{
				pWaterBullet->Spawn( info.vecSrc, path.vecDir );

				CEffectData	data;
				data.m_vStart = info.vecSrc;
				data.m_vOrigin = info.vecSrc + path.vecDir * 400.0f;
				data.m_fFlags = TRACER_TYPE_WATERBULLET;
				DispatchEffect( "TracerSound", data );
			}
		}
#endif
	}
}
