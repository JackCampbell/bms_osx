//========= Copyright Valve Corporation, All rights reserved. ============//

// Purpose: npc_apache, the attack helicopter (flying and crashing: ai_basehelicopter.cpp). Minigun on the player and
//			the props around, rockets on its target.
//
// Damage never kills it. At 0 health it gets its health back and fires "OnWishToDie"; the map then has to use the
// "SelfDestruct" input. Its schedule is always SCHED_IDLE_STAND, the weapons run from RunAI, 10 times a second.
//
// Spawnflags: 262144 is not pushed around by explosions, 524288 does not take its smoke (damage level) along to the
// next map, 1048576 boss: health comes in stages. That last bit is also "no rotor sound" in ai_basehelicopter.cpp.
#include "cbase.h"
#include "util_shared.h"
#include "ai_basehelicopter.h"
#include "particleemitterhelper.h"
#include "props.h"
#include "ai_hint.h"
#include "ai_memory.h"
#include "particle_parse.h"
#include "soundenvelope.h"
#include "Sprite.h"
#include "soundent.h"
#include "ammodef.h"
#include "bms_shareddefs.h"
#include "bms_basedetenator.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// skill.cfg overrides most of these: health 400, cone 100, rest and charge 3 s, burst 20 to 30, hits 1 to 4, rocket
// barrage 6, rocket speed 500, bullet damage 4. It also sets sk_apache_fire_cone_sta, which does not exist.
ConVar sk_apache_health( "sk_apache_health", "200", 0 );
ConVar sk_apache_fire_cone( "sk_apache_fire_cone", "20", 0 );	// degrees, the full angle
ConVar sk_apache_fire_cone_nerfed( "sk_apache_fire_cone_nerfed", "40", 0 );	// used instead with key bNerfedFireCone; not in skill.cfg
ConVar sk_apache_resttime( "sk_apache_resttime", "2", 0 );
ConVar sk_apache_chargetime( "sk_apache_chargetime", "2", 0 );
ConVar sk_apache_burst_count_max( "sk_apache_burst_count_max", "40", 0 );	// rounds per burst, 10 rounds a second
ConVar sk_apache_burst_count_min( "sk_apache_burst_count_min", "30", 0 );
ConVar sk_apache_burst_hit_max( "sk_apache_burst_hit_max", "5", 0 );	// extra bullets at the player, see ShootAtPlayer
ConVar sk_apache_burst_hit_min( "sk_apache_burst_hit_min", "1", 0 );
ConVar sk_apache_burst_interval( "sk_apache_burst_interval", "5", 0 );	// not a time: bullets per round
ConVar sk_apache_rocket_resttime( "sk_apache_rocket_resttime", "16", 0 );
ConVar sk_apache_rocket_resttime_nominigun( "sk_apache_rocket_resttime_nominigun", "8", 0 );	// instead of the above while the minigun is off
ConVar sk_apache_rocket_barrage_count( "sk_apache_rocket_barrage_count", "8", 0 );
ConVar sk_apache_rocket_barrage_resttime( "sk_apache_rocket_barrage_resttime", "4", 0 );
ConVar sk_apache_rocket_barrage_bursttime( "sk_apache_rocket_barrage_bursttime", "0.1", 0 );
ConVar sk_apache_rocket_min_rocket_distance( "sk_apache_rocket_min_rocket_distance", "2000", 0 );	// nothing reads this
ConVar sk_apache_rocket_min_rocket_dot( "sk_apache_rocket_min_rocket_dot", "0.8", 0 );	// see CanFireRocketsAtTarget
ConVar sk_apache_boss_stage_0_health( "sk_apache_boss_stage_0_health", "25", 0 );
ConVar sk_apache_boss_stage_1_health( "sk_apache_boss_stage_1_health", "35", 0 );
ConVar sk_apache_boss_stage_2_health( "sk_apache_boss_stage_2_health", "35", 0 );
ConVar sk_apache_boss_stage_3_health( "sk_apache_boss_stage_3_health", "35", 0 );
ConVar sk_apache_boss_max_stages( "sk_apache_boss_max_stages", "3", 0 );	// 3: stages 0, 1 and 2. OnWishToDie fires as the last one begins.
ConVar sk_apache_rpg_speed( "sk_apache_rpg_speed", "250", 0 );
ConVar sk_apache_50cal_dmg( "sk_apache_50cal_dmg", "7", 0 );	// minigun damage to players; the ammo is really 9mm

enum
{
	GUN_STATE_IDLE = 0,
	GUN_STATE_CHARGING,
	GUN_STATE_FIRING,
};

// Sight ignores things that can be shot away: func_breakable, func_physbox and prop_physics.
class CTraceFilterChopper : public CTraceFilterSimple
{
	DECLARE_CLASS( CTraceFilterChopper, CTraceFilterSimple );

public:
	CTraceFilterChopper( const IHandleEntity *passentity, int collisionGroup );
	virtual bool ShouldHitEntity( IHandleEntity *pServerEntity, int contentsMask );
};

class CNPC_Apache : public CAI_BaseHelicopter
{
public:
	CNPC_Apache() :
		CAI_BaseHelicopter( "NPC_Apache.HoverLoop" ),
		m_iDamageLevel( 0 ),
		m_MuzzleParticle( "npc_apache_muzzleflash" )
	{
		m_pGunFiringSound = NULL;
		m_pDangerCrashSound = NULL;
		m_bNerfedFireCone = false;
	}

	DECLARE_CLASS( CNPC_Apache, CAI_BaseHelicopter );
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void Precache();
	virtual void Activate();
	virtual void OnRestore();
	virtual Class_T Classify();
	virtual float GetAutoAimRadius();
	virtual void Event_Killed( CTakeDamageInfo const& a0 );
	virtual void StopLoopingSounds();
	virtual void MakeTracer( Vector const& a0, CGameTrace const& a1, int a2 );
	virtual bool FVisible( CBaseEntity *pEntity, int traceMask = MASK_BLOCKLOS, CBaseEntity **ppBlocker = NULL );
	virtual void PopulatePoseParameters();
	virtual int OnTakeDamage_Alive( CTakeDamageInfo const& a0 );
	virtual Vector GetAttackSpread( CBaseCombatWeapon* a0, CBaseEntity* a1 );
	virtual void RunAI();
	virtual int SelectSchedule();
	virtual CBaseEntity * BestEnemy();
	virtual bool IsValidEnemy( CBaseEntity* a0 );
	virtual bool ShouldChooseNewEnemy();
	virtual bool IsCurTaskContinuousMove();
	virtual bool FValidateHintType( CAI_Hint* a0 );
	virtual Vector GetActualShootPosition( Vector const& a0 );
	virtual CBaseEntity * FindTrackBlocker( Vector const& a0, Vector const& a1 );
	virtual bool ShouldUseFixedPatrolLogic();
	virtual void ComputeLinearAcceleration( Vector& a0 );
	virtual void GetAngleLimits( float& a0, float& a1, float& a2 );
	virtual float GetMaxSpeed();
	virtual Vector GetLinearAccel();
	virtual Vector2D GetThetaPitchLimit();
	virtual Vector2D GetThetaRollLimit();
	virtual Vector2D GetVelYawLimit();
	virtual Vector GetMaxAngularAccel();
	virtual void IntializeBoneController();
	void InputSetRocketTarget( inputdata_t &inputdata );
	void InputEnableRockets( inputdata_t &inputdata );
	void InputDisableRockets( inputdata_t &inputdata );
	void InputEnableMiniGun( inputdata_t &inputdata );
	void InputDisableMiniGun( inputdata_t &inputdata );
	void InputEnableRocketBarrage( inputdata_t &inputdata );
	void InputDisableRocketBarrage( inputdata_t &inputdata );
	void InputForceIncrementDamageEffectLevel( inputdata_t &inputdata );
	void InputOmniscientOn( inputdata_t &inputdata );
	void InputOmniscientOff( inputdata_t &inputdata );
	void InputBlindfireOn( inputdata_t &inputdata );
	void InputBlindfireOff( inputdata_t &inputdata );
	void CreateWarningLight( int iLight, const char *pszAttachment );
	void UpdateWarningLights( int iLevel );
	inline void IncrementDamageLevel();
#ifdef _MSC_VER
	__declspec(noinline)
#endif
	void UpdateDamageParticles();
	inline CAI_Hint *FindRocketHint();
	inline int BuildMissTargetList( int nCount, CBaseEntity **ppMissCandidates );
	void ShootAtPlayer( const Vector &vBasePos, const Vector &vGunDir );
#ifndef _MSC_VER
	inline
#endif
	void ShootAtEnemy( const Vector &vBasePos, const Vector &vGunDir, bool bHitEnemy );
	void AttemptToFire9mm();
#ifndef _MSC_VER
	inline
#endif
	bool CanFire9mm();
#ifndef _MSC_VER
	inline
#endif
	void AimGun9mm( const Vector &vTargetDir );
#ifndef _MSC_VER
	inline
#endif
	bool DoGunCharging();
#ifndef _MSC_VER
	inline
#endif
	bool DoGunFiring( const Vector &vTipPos, const Vector &vGunDir, const Vector &vTargetPos );
#ifndef _MSC_VER
	inline
#endif
	void DoGunIdle( const Vector &vGunDir, const Vector &vTargetDir );
#ifndef _MSC_VER
	inline
#endif
	void AttemptToFireRockets();
#ifndef _MSC_VER
	inline
#endif
	bool CanFireRocketsAtTarget();
#ifndef _MSC_VER
	inline
#endif
	void SetRocketState( int nState );
#ifndef _MSC_VER
	inline
#endif
	void PlayDangerCrashSound();
#ifndef _MSC_VER
	inline
#endif
	bool CanTrackEnemy();
#ifndef _MSC_VER
	inline
#endif
	void UpdateTargetPosition();
#ifndef _MSC_VER
	inline
#endif
	void UpdateFacingDirection();

private:
	int	m_iAttachmentRocketPodLeft;	// 0xfb4
	int	m_iAttachmentRocketPodRight;	// 0xfb8
	int	m_iAttachmentMuzzle;	// 0xfbc
	int	m_iAttachmentGun;	// 0xfc0
	int	m_nRocketState;	// 0xfc4						// 0 waiting, 1 charging, 2 firing
	float	m_flNextRpgAttack;	// 0xfc8
	float	m_flGoalRollDmg;	// 0xfcc				// roll from an explosion, wears off
	EHANDLE	m_hForcedRocketTarget;	// 0xfd0			// from SetRocketTarget, for one salvo
	int	m_nGunState;	// 0xfd4
	float	m_flChargeTime;	// 0xfd8
	Vector	m_vecTargetPosition;	// 0xfdc
	Vector	m_angGun;	// 0xfe8
	int	m_nRemainingBursts;	// 0xff4
	int	m_nMaxBurstHits;	// 0xff8
	int	m_nBurstHits;	// 0xffc						// always 0, hits are never counted
	int	m_iDamageLevel;	// 0x1000						// 0 fine, 1 body smoke, 2 tail smoke too
	int	m_nBossStage;	// 0x1004
	// Fires at every stage change. Stage1 to Stage3 never fire. The names in Hammer start with "m_On" too.
	COutputEvent	m_OnBossStage0;	// 0x1008
	COutputEvent	m_OnBossStage1;	// 0x1020
	COutputEvent	m_OnBossStage2;	// 0x1038
	COutputEvent	m_OnBossStage3;	// 0x1050
	Vector	m_vLinearAcceleration;	// 0x1068
	Vector	m_vTargetPosition;	// 0x1074
	Vector	m_vFacingDirection;	// 0x1080
	CParticleEmitterHelper	m_MuzzleParticle;	// 0x108c
	COutputEvent	m_OnWishToDie;	// 0x1094
	CSoundPatch	*m_pGunFiringSound;	// 0x10ac
	CSoundPatch	*m_pDangerCrashSound;	// 0x10b0
	bool	m_bAllowMiniGun;	// 0x10b4
	bool	m_bAllowRockets;	// 0x10b5
	bool	m_bAllowRocketBarrage;	// 0x10b6
	char	m_pad_10b7[1];
	int	m_iRocketBarrageShots;	// 0x10b8
	bool	m_bRightRocket;	// 0x10bc
	char	m_pad_10bd[3];
	CHandle< CSprite >	m_hRocketWarningLight[2];	// 0x10c0
	bool	m_bBlindfire;	// 0x10c8
	bool	m_bOmniscient;	// 0x10c9
	bool	m_bNerfedFireCone;	// 0x10ca
	char	m_pad_10cb[1];
	// sizeof 4300 (0x10cc)

	// Damage level taken to the next map. One value for all apaches.
	static int m_sDamageTransition;
};

int CNPC_Apache::m_sDamageTransition;

static const char *pFollowerBoneNames[] =
{
	"AH64.Fuselage",
};

CTraceFilterChopper::CTraceFilterChopper( const IHandleEntity *passentity, int collisionGroup ) :
	CTraceFilterSimple( passentity, collisionGroup )
{
}

inline bool CTraceFilterChopper::ShouldHitEntity( IHandleEntity *pServerEntity, int contentsMask )
{
	CBaseEntity *pEnt = static_cast<IServerUnknown*>(pServerEntity)->GetBaseEntity();
	if ( pEnt )
	{
		if ( FClassnameIs( pEnt, "func_breakable" ) || 
			 FClassnameIs( pEnt, "func_physbox" ) || 
			 FClassnameIs( pEnt, "prop_physics" ) || 
			 FClassnameIs( pEnt, "physics_prop" ) )
		{
			return false;
		}
	}

	if ( pEnt->IsPlayer() == true )
		return true;

	return BaseClass::ShouldHitEntity( pServerEntity, contentsMask );
}

inline void CNPC_Apache::Spawn()
{
	Precache();
	SetModel( "models/props_vehicles/apache.mdl" );

	BaseClass::Spawn();

	SetDistLook( 8000 );
	SetFarthestPathDist( 8000 );

	if ( HasSpawnFlags( 1 << 20 ) )
		m_iHealth = sk_apache_boss_stage_0_health.GetFloat();
	else
		m_iHealth = sk_apache_health.GetFloat();

	InitPathingData( 128, 128, 800 );
	NPCInit();

	m_MuzzleParticle.AttachTo( this, "muzzle" );
	GetShotRegulator()->SetBurstInterval( 0.025f, 0.035f );

	if ( !HasSpawnFlags( 1 << 19 ) && gpGlobals->eLoadType == MapLoad_Transition && m_sDamageTransition > m_iDamageLevel )
	{
		m_iDamageLevel = m_sDamageTransition;
	}

	if ( !m_pGunFiringSound )
	{
		CPASAttenuationFilter filter( this, 0.8f );
		m_pGunFiringSound = CSoundEnvelopeController::GetController().SoundCreate( filter, entindex(), "NPC_Apache.FireGun" );
		CSoundEnvelopeController::GetController().Play( m_pGunFiringSound, 0.0f, 100 );
	}

	m_nBossStage = 0;
	m_nGunState = 0;
	if ( m_nRocketState != 0 )
	{
		m_nRocketState = 0;
		UpdateWarningLights( m_nRocketState );
	}
	m_bAllowMiniGun = true;
	m_bAllowRockets = true;
	m_bAllowRocketBarrage = false;
	m_iRocketBarrageShots = 0;
	m_bRightRocket = true;
	m_bBlindfire = true;
	m_bOmniscient = true;

	CreateWarningLight( 0, "lightpodl" );
	CreateWarningLight( 1, "lightpodr" );
}

inline void CNPC_Apache::Precache()
{
	// 5 = DETENATOR_APACHE_RPG
	UTIL_PrecacheOther( DetenatorIDToClassname( 5 ) );

	PrecacheParticleSystem( "apache_tail_smoke" );
	PrecacheParticleSystem( "apache_main_smoke" );

	PrecacheScriptSound( "NPC_Apache.ChargeGun" );
	PrecacheScriptSound( "NPC_Apache.FireGun" );
	PrecacheScriptSound( "NPC_Apache.BadlyDamagedAlert" );
	PrecacheScriptSound( "NPC_Apache.ChargeRockets" );
	PrecacheScriptSound( "NPC_Apache.ChargeRockets_Barrage" );
	PrecacheScriptSound( "NPC_Apache.FireRockets" );

	PropBreakablePrecacheAll( MAKE_STRING( "models/props_vehicles/apache.mdl" ) );

	m_MuzzleParticle.Precache();

	BaseClass::Precache();
}

inline void CNPC_Apache::Activate()
{
	if ( m_iDamageLevel >= 1 )
	{
		DispatchParticleEffect( "apache_main_smoke", PATTACH_POINT_FOLLOW, this, "Damage0" );

		if ( m_iDamageLevel >= 2 )
		{
			DispatchParticleEffect( "apache_tail_smoke", PATTACH_POINT_FOLLOW, this, "Damage1" );
		}
	}

	BaseClass::Activate();
}

inline void CNPC_Apache::OnRestore()
{
	if ( gpGlobals->eLoadType == MapLoad_LoadGame )
	{
		m_sDamageTransition = m_iDamageLevel;
	}

	BaseClass::OnRestore();
}

Class_T CNPC_Apache::Classify()
{
	return CLASS_MACHINE;
}

float CNPC_Apache::GetAutoAimRadius()
{
	return 128.0f;
}

#ifndef _MSC_VER
inline
#endif
void CNPC_Apache::PlayDangerCrashSound()
{
	if ( !m_pDangerCrashSound )
	{
		CPASAttenuationFilter filter( this, 0.8f );
		CSoundEnvelopeController &controller = CSoundEnvelopeController::GetController();
		m_pDangerCrashSound = controller.SoundCreate( filter, entindex(), "NPC_Apache.BadlyDamagedAlert" );
		controller.Play( m_pDangerCrashSound, 1.0f, 100 );
	}
}

inline void CNPC_Apache::Event_Killed( const CTakeDamageInfo &info )
{
	if ( m_pGunFiringSound )
	{
		CSoundEnvelopeController::GetController().SoundDestroy( m_pGunFiringSound );
		m_pGunFiringSound = NULL;
	}

	PlayDangerCrashSound();

	UTIL_Remove( m_hRocketWarningLight[0] );
	UTIL_Remove( m_hRocketWarningLight[1] );

	BaseClass::Event_Killed( info );
}

inline void CNPC_Apache::StopLoopingSounds()
{
	if ( m_pGunFiringSound )
	{
		CSoundEnvelopeController::GetController().SoundDestroy( m_pGunFiringSound );
		m_pGunFiringSound = NULL;
	}

	if ( m_pDangerCrashSound )
	{
		CSoundEnvelopeController::GetController().SoundDestroy( m_pDangerCrashSound );
		m_pDangerCrashSound = NULL;
	}

	UTIL_Remove( m_hRocketWarningLight[0] );
	UTIL_Remove( m_hRocketWarningLight[1] );
}

inline void CNPC_Apache::MakeTracer( Vector const& a0, CGameTrace const& a1, int a2 )
{
	CBaseEntity::MakeTracer( a0, a1, a2 );
}

inline bool CNPC_Apache::FVisible( CBaseEntity *pEntity, int traceMask, CBaseEntity **ppBlocker )
{
	bool bVisible = false;
	if ( !( pEntity->GetFlags() & FL_NOTARGET ) )
	{
		CTraceFilterChopper chopperFilter( this, COLLISION_GROUP_NONE );

		trace_t tr;
#ifdef _MSC_VER
		UTIL_TraceLine( GetAbsOrigin(), pEntity->EyePosition(), traceMask, &chopperFilter, &tr );
#else
		Vector vecEnd = pEntity->EyePosition();
		UTIL_TraceLine( GetAbsOrigin(), vecEnd, traceMask, &chopperFilter, &tr );
#endif
		bVisible = true;
		if ( tr.fraction != 1.0f && tr.m_pEnt != pEntity )
		{
			if ( ppBlocker )
			{
				*ppBlocker = tr.m_pEnt;
			}
			bVisible = false;
		}
	}

	// The default: it sees everything. The condition still tells whether the view is really free.
	if ( m_bOmniscient )
	{
		if ( !bVisible )
			SetCondition( COND_ENEMY_OCCLUDED );
		else
			ClearCondition( COND_ENEMY_OCCLUDED );
		return true;
	}

	if ( bVisible )
		ClearCondition( COND_ENEMY_OCCLUDED );
	else
		SetCondition( COND_ENEMY_OCCLUDED );

	return bVisible;
}

inline void CNPC_Apache::PopulatePoseParameters()
{
	m_iAttachmentRocketPodLeft = LookupAttachment( "rocketpodl" );
	m_iAttachmentRocketPodRight = LookupAttachment( "rocketpodr" );
	m_iAttachmentMuzzle = LookupAttachment( "muzzle" );
	m_iAttachmentGun = LookupAttachment( "gun" );

	BaseClass::PopulatePoseParameters();
}

inline int CNPC_Apache::OnTakeDamage_Alive( const CTakeDamageInfo &info )
{
	CTakeDamageInfo dmgInfo = info;

	// Only a blast or a "deadly" hit gets past the first check. Both push the helicopter at 500 units/s.
	bool bKilled = ( m_iHealth - dmgInfo.GetDamage() <= 0 );
	if ( !( dmgInfo.GetDamageType() & DMG_BLAST ) && !bKilled )
		return BaseClass::OnTakeDamage_Alive( dmgInfo );

	if ( !HasSpawnFlags( 1 << 18 ) )
	{
		Vector damageDir = dmgInfo.GetDamageForce();
		VectorNormalize( damageDir );
		ApplyAbsVelocityImpulse( damageDir * 500.0f );

		Vector vecRight;
		GetVectors( NULL, &vecRight, NULL );

		Vector vecForce = dmgInfo.GetDamageForce().Normalized();
		m_flGoalRollDmg = random->RandomFloat( 10, 30 );
	}

	if ( bKilled )
	// "Dead": back to full health, or the next boss stage, and the hit itself does nothing. At the last boss stage
	// OnWishToDie fires again every time the health runs out. DMG_PHYSGUN is the SelfDestruct input.
	if ( !( dmgInfo.GetDamageType() & DMG_PHYSGUN ) )
	{
		IncrementDamageLevel();

		if ( HasSpawnFlags( 1 << 20 ) )
		{
			int nMaxStage = clamp( sk_apache_boss_max_stages.GetInt() - 1, 0, 3 );
			m_nBossStage = clamp( m_nBossStage + 1, 0, nMaxStage );

			switch ( m_nBossStage )
			{
			case 1:
				m_OnBossStage0.FireOutput( dmgInfo.GetAttacker(), this );
				SetHealth( sk_apache_boss_stage_1_health.GetFloat() );
				break;
			case 2:
				m_OnBossStage0.FireOutput( dmgInfo.GetAttacker(), this );
				SetHealth( sk_apache_boss_stage_2_health.GetFloat() );
				break;
			case 3:
				m_OnBossStage0.FireOutput( dmgInfo.GetAttacker(), this );
				SetHealth( sk_apache_boss_stage_3_health.GetFloat() );
				break;
			default:
				m_OnBossStage0.FireOutput( dmgInfo.GetAttacker(), this );
				SetHealth( sk_apache_boss_stage_0_health.GetFloat() );
				break;
			}

			if ( m_nBossStage == nMaxStage )
			{
				PlayDangerCrashSound();

				m_OnWishToDie.FireOutput( dmgInfo.GetAttacker(), this );
			}
		}
		else
		{
			m_iHealth = sk_apache_health.GetFloat();

			PlayDangerCrashSound();

			m_nRemainingBursts = 0;
			m_OnWishToDie.FireOutput( dmgInfo.GetAttacker(), this );
		}

		dmgInfo.SetDamage( 0 );
	}

	return BaseClass::OnTakeDamage_Alive( dmgInfo );
}

inline Vector CNPC_Apache::GetAttackSpread( CBaseCombatWeapon *pWeapon, CBaseEntity *pTarget )
{
	if ( pTarget && pTarget->GetWaterLevel() == WL_Eyes )
		return VECTOR_CONE_15DEGREES;

	return VECTOR_CONE_6DEGREES;
}

inline void CNPC_Apache::RunAI()
{
	BaseClass::RunAI();

	if ( m_flGoalRollDmg != 0.0f )
	{
#ifdef _MSC_VER
		float flGoalRollDmg = m_flGoalRollDmg;
		m_flGoalRollDmg = Approach( 0.0f, flGoalRollDmg, 2.0f );
#else
		m_flGoalRollDmg = Approach( 0.0f, m_flGoalRollDmg, 2.0f );
#endif
#line 562
	}

	AttemptToFire9mm();
	AttemptToFireRockets();
}

void CNPC_Apache::SetRocketState( int nState )
{
	if ( m_nRocketState != nState )
	{
		m_nRocketState = nState;
		UpdateWarningLights( nState );
	}
}

// vecToTarget is not normalized, so the dot cvar is compared with units: the target only has to be in front.
bool CNPC_Apache::CanFireRocketsAtTarget()
{
	if ( !GetTarget() )
		return false;

	Vector vecToTarget = m_vTargetPosition - GetAbsOrigin();
	Vector vecForward;
	GetVectors( &vecForward, NULL, NULL );
	if ( DotProduct( vecToTarget, vecForward ) <= sk_apache_rocket_min_rocket_dot.GetFloat() )
		return false;

	return !HasCondition( COND_ENEMY_OCCLUDED ) || m_bBlindfire;
}

void CNPC_Apache::AttemptToFireRockets()
{
	if ( !IsAlive() || !m_bAllowRockets )
	{
		SetRocketState( 0 );
		return;
	}

	// Target: the one from SetRocketTarget, else a hint node near the player, else the enemy. No rockets at a player
	// whose head is under water.
	if ( gpGlobals->curtime >= m_flNextRpgAttack && m_nRocketState != 2 )
	{
		CBaseEntity *pTarget = NULL;
		if ( m_hForcedRocketTarget != NULL )
		{
			pTarget = m_hForcedRocketTarget;
		}
		else
		{
			CAI_Hint *pHint = FindRocketHint();
			if ( pHint )
			{
				pTarget = pHint;
			}
			else if ( GetEnemy() )
			{
				pTarget = GetEnemy();
			}
		}

		SetTarget( pTarget );

		if ( !GetTarget() || ( GetTarget()->IsPlayer() && GetTarget()->GetWaterLevel() >= WL_Eyes ) )
		{
			SetRocketState( 0 );
			m_flNextRpgAttack = gpGlobals->curtime + 1.0f;
			return;
		}
	}

	if ( m_nRocketState == 0 )
	{
		if ( gpGlobals->curtime < m_flNextRpgAttack )
			return;

		if ( m_bAllowRocketBarrage )
			EmitSound( "NPC_Apache.ChargeRockets_Barrage" );
		else
			EmitSound( "NPC_Apache.ChargeRockets" );

		SetRocketState( 1 );
		m_iRocketBarrageShots = 0;
		m_flNextRpgAttack = gpGlobals->curtime + 1.0f;
	}
	else if ( m_nRocketState == 1 )
	{
		if ( gpGlobals->curtime >= m_flNextRpgAttack && CanFireRocketsAtTarget() )
		{
			SetRocketState( 2 );
		}
	}
	else if ( m_nRocketState == 2 )
	{
		if ( !GetTarget() )
		{
			SetRocketState( 0 );
			m_flNextRpgAttack = gpGlobals->curtime + 1.0f;
			return;
		}

		if ( !CanFireRocketsAtTarget() )
			return;

		if ( gpGlobals->curtime < m_flNextRpgAttack )
			return;

		m_iRocketBarrageShots++;

		// A normal salvo is two rockets at once, a barrage is one every sk_apache_rocket_barrage_bursttime seconds.
		int nRockets = m_bAllowRocketBarrage ? 1 : 2;
		for ( int i = nRockets; i > 0; i-- )
		{
			QAngle angles;
			Vector vecSrc;
			GetAttachment( m_bRightRocket ? m_iAttachmentRocketPodLeft : m_iAttachmentRocketPodRight, vecSrc, angles );
			m_bRightRocket = !m_bRightRocket;

			// Not used: rockets fly to where the target is now.
			Vector vecPredicted;
			UTIL_PredictedPosition( GetTarget(), clamp( ( GetTarget()->GetAbsOrigin().Length() / 1500.0f ) * 2.0f, 0.0f, 1.0f ), &vecPredicted );

			Vector vecDir = GetTarget()->GetAbsOrigin() - vecSrc;
			VectorNormalize( vecDir );
			if ( vecDir.IsZero() )
			{
				AngleVectors( angles, &vecDir );
			}

			vecDir *= sk_apache_rpg_speed.GetFloat();
			VectorAngles( vecDir, angles );

			CBlackMesaBaseDetonator::Create( DETENATOR_APACHE_RPG, vecSrc, angles, vecDir, Vector( 0, 0, 0 ), this );
		}

		EmitSound( "NPC_Apache.FireRockets" );

		if ( m_bAllowRocketBarrage )
		{
			if ( m_iRocketBarrageShots >= sk_apache_rocket_barrage_count.GetInt() )
			{
				m_flNextRpgAttack = gpGlobals->curtime + sk_apache_rocket_barrage_resttime.GetFloat();
			}
			else
			{
				m_flNextRpgAttack = gpGlobals->curtime + sk_apache_rocket_barrage_bursttime.GetFloat();
				return;
			}
		}
		else
		{
			if ( m_bAllowMiniGun )
				m_flNextRpgAttack = gpGlobals->curtime + sk_apache_rocket_resttime.GetFloat();
			else
				m_flNextRpgAttack = gpGlobals->curtime + sk_apache_rocket_resttime_nominigun.GetFloat();
		}

		if ( m_hForcedRocketTarget == GetTarget() )
		{
			m_hForcedRocketTarget = NULL;
		}

		SetTarget( NULL );

		SetRocketState( 0 );
	}
}

int CNPC_Apache::SelectSchedule()
{
	return SCHED_IDLE_STAND;
}

inline CBaseEntity *CNPC_Apache::BestEnemy()
{
	if ( m_hForcedRocketTarget )
		return m_hForcedRocketTarget;

	return BaseClass::BestEnemy();
}

inline bool CNPC_Apache::IsValidEnemy( CBaseEntity *pEnemy )
{
	// While Blindfire is on (the default) every enemy except the current one is refused here.
	if ( !GetEnemy() || GetEnemy() != pEnemy )
	{
		if ( m_bBlindfire || ( IRelationType( GetEnemy() ) == D_HT && ( gpGlobals->curtime - GetEnemyLastTimeSeen() ) <= 1.0f ) )
			return false;
	}

	return BaseClass::IsValidEnemy( pEnemy );
}

inline bool CNPC_Apache::ShouldChooseNewEnemy()
{
	if ( m_hForcedRocketTarget )
		return GetEnemy() != m_hForcedRocketTarget;

	return BaseClass::ShouldChooseNewEnemy();
}

bool CNPC_Apache::IsCurTaskContinuousMove()
{
	return true;
}

inline bool CNPC_Apache::FValidateHintType( CAI_Hint *pHint )
{
	return ( !pHint->IsDisabled() && pHint->HintType() == 1200 ) | BaseClass::FValidateHintType( pHint );
}

// Rockets prefer an enabled hint of type 1200 within 512 units of the player over the player. Lets a map aim them at
// something worth breaking.
inline CAI_Hint *CNPC_Apache::FindRocketHint()
{
	CAI_Hint *pHint = dynamic_cast< CAI_Hint * >( GetTarget() );
	if ( pHint && pHint->IsDisabled() )
		pHint = NULL;

	CBaseEntity *pEnemy = GetEnemy();
	if ( !pHint )
	{
		if ( pEnemy && pEnemy->IsPlayer() )
		{
			CHintCriteria hintCriteria;
			hintCriteria.SetGroup( GetHintGroup() );
			hintCriteria.SetHintType( 1200 );
			hintCriteria.SetFlag( bits_HINT_NODE_NEAREST );
			hintCriteria.AddIncludePosition( GetEnemy()->GetAbsOrigin(), 512 );
			pHint = CAI_HintManager::FindHint( NULL, GetEnemy()->GetAbsOrigin(), hintCriteria );
		}
	}

	if ( !pHint )
		return NULL;

	if ( pEnemy && UTIL_DistApprox2D( pEnemy->GetAbsOrigin(), pHint->GetAbsOrigin() ) > 512 )
		return NULL;

	return pHint;
}

inline Vector CNPC_Apache::GetActualShootPosition( const Vector &shootOrigin )
{
	if ( GetEnemy() && ( !HasCondition( COND_SEE_ENEMY ) || HasCondition( COND_ENEMY_OCCLUDED ) || !FVisible( GetEnemy() ) ) )
	{
		if ( GetTarget() && GetTarget()->IsPlayer() )
		{
			FindRocketHint();
			if ( !GetTarget()->IsPlayer() )
				return GetTarget()->GetAbsOrigin();
		}

		return GetEnemyLKP();
	}

	return BaseClass::GetActualShootPosition( shootOrigin );
}

inline CBaseEntity *CNPC_Apache::FindTrackBlocker( const Vector &vecViewPoint, const Vector &vecTargetPos )
{
	CTraceFilterChopper chopperFilter( this, COLLISION_GROUP_NONE );

	trace_t	tr;
	UTIL_TraceHull( vecViewPoint, vecTargetPos, -Vector(4,4,4), Vector(4,4,4), MASK_SHOT, &chopperFilter, &tr );

	return ( tr.fraction != 1.0f ) ? tr.m_pEnt : NULL;
}

bool CNPC_Apache::ShouldUseFixedPatrolLogic()
{
	return true;
}

inline void CNPC_Apache::ComputeLinearAcceleration( Vector &vecAccel )
{
	BaseClass::ComputeLinearAcceleration( vecAccel );
	m_vLinearAcceleration = vecAccel;
}

bool CNPC_Apache::CanTrackEnemy()
{
#ifdef _MSC_VER
	if ( m_bBlindfire )
		return true;

	return IRelationType( GetEnemy() ) == D_HT && ( gpGlobals->curtime - GetEnemyLastTimeSeen() ) <= 1.0f;
#else
	return m_bBlindfire || ( IRelationType( GetEnemy() ) == D_HT && ( gpGlobals->curtime - GetEnemyLastTimeSeen() ) <= 1.0f );
#endif
}

// Where the nose points: rocket target, else enemy, else the next point of the path.
void CNPC_Apache::UpdateTargetPosition()
{
	if ( GetTarget() )
	{
		m_vTargetPosition = GetTarget()->GetAbsOrigin();
	}
	else if ( !IsCrashing() && GetEnemy() && CanTrackEnemy() )
	{
		m_vTargetPosition = FVisible( GetEnemy() ) ? GetEnemy()->EyePosition() : GetEnemies()->LastKnownPosition( GetEnemy() );
	}
	else
	{
		m_vTargetPosition = GetDesiredPosition();
	}
}

void CNPC_Apache::UpdateFacingDirection()
{
	Vector vecVelDir = GetAbsVelocity();
	vecVelDir.NormalizeInPlace();
	if ( GetDestPathTarget() || GetEnemy() || GetTarget() )
	{
		Vector vecDir = m_vTargetPosition - GetAbsOrigin();
		vecDir.NormalizeInPlace();
		m_vFacingDirection = vecDir;
	}
	else
	{
		m_vFacingDirection = vecVelDir;
	}
}

inline void CNPC_Apache::GetAngleLimits( float &flPitch, float &flYaw, float &flRoll )
{
	Vector vecForward, vecRight, vecUp;

	UpdateTargetPosition();
	UpdateFacingDirection();

	GetVectors( &vecForward, &vecRight, &vecUp );

	Vector vecAccelDir = m_vLinearAcceleration;
#ifdef _MSC_VER
	VectorNormalize( vecAccelDir );
#else
	vecAccelDir.NormalizeInPlace();
#endif

	bool bAttacking = ( m_nRocketState != 0 || m_nGunState != 0 );
	flPitch = RAD2DEG( asin( DotProduct( bAttacking ? -m_vFacingDirection : vecAccelDir, vecUp ) ) ) * 0.75f;
	flYaw = UTIL_VecToYaw( m_vFacingDirection );

	// The 10 to 30 of m_flGoalRollDmg are added as radians, so a blast rolls it to one of the limits below.
	flRoll = RAD2DEG( asin( DotProduct( bAttacking ? vecAccelDir : m_vFacingDirection, vecRight ) ) + m_flGoalRollDmg );

#ifdef _MSC_VER
	if ( !GetTarget() )
	{
		float flMaxPitch = GetThetaPitchLimit().y;
		float flMinPitch = GetThetaPitchLimit().x;
		flPitch = clamp( flPitch, flMinPitch, flMaxPitch );
	}
	float flMaxRoll = GetThetaRollLimit().y;
	float flMinRoll = GetThetaRollLimit().x;
	flRoll = clamp( flRoll, flMinRoll, flMaxRoll );
#else
	if ( !GetTarget() )
	{
		flPitch = clamp( flPitch, GetThetaPitchLimit().x, GetThetaPitchLimit().y );
	}
	flRoll = clamp( flRoll, GetThetaRollLimit().x, GetThetaRollLimit().y );
#endif
}

float CNPC_Apache::GetMaxSpeed()
{
	return 1200.0f;
}

Vector CNPC_Apache::GetLinearAccel()
{
	return Vector( 756, 756, 756 );
}

Vector2D CNPC_Apache::GetThetaPitchLimit()
{
	return Vector2D( -15, 22 );
}

Vector2D CNPC_Apache::GetThetaRollLimit()
{
	return Vector2D( -15, 25 );
}

Vector2D CNPC_Apache::GetVelYawLimit()
{
	return Vector2D( -120, 120 );
}

Vector CNPC_Apache::GetMaxAngularAccel()
{
	return Vector( 300, 128, 300 );
}

inline void CNPC_Apache::IntializeBoneController()
{
	m_BoneFollowerManager.InitBoneFollowers( this, ARRAYSIZE( pFollowerBoneNames ), pFollowerBoneNames );
}

inline void CNPC_Apache::CreateWarningLight( int iLight, const char *pszAttachment )
{
	if ( m_hRocketWarningLight[iLight] || !pszAttachment || iLight < 0 || iLight > 1 )
		return;

	int iAttachment = LookupAttachment( pszAttachment );
	if ( iAttachment <= -1 )
		return;

	m_hRocketWarningLight[iLight] = CSprite::SpriteCreate( "sprites/glow1.vmt", vec3_origin, false );
	if ( m_hRocketWarningLight[iLight] != NULL )
	{
		m_hRocketWarningLight[iLight]->SetScale( 1.0f );
		m_hRocketWarningLight[iLight]->SetRenderMode( kRenderTransAdd );
		m_hRocketWarningLight[iLight]->SetColor( 255, 32, 0 );
		m_hRocketWarningLight[iLight]->SetBrightness( 255 );
		m_hRocketWarningLight[iLight]->m_nRenderFX = kRenderFxNoDissipation;
		m_hRocketWarningLight[iLight]->SetAttachment( this, iAttachment );
		m_hRocketWarningLight[iLight]->SetGlowProxySize( 16.0f );
	}
}

inline void CNPC_Apache::UpdateWarningLights( int iLevel )
{
	// One per rocket state: green waiting, amber charging, red firing.
	static Color colorState[] =
	{
		Color( 16, 255, 16, 200 ),
		Color( 255, 179, 0, 200 ),
		Color( 255, 32, 0, 200 ),
	};

	Color &clr = colorState[ (int)clamp( (float)iLevel, 0.0f, 3.0f ) ];
	for ( int i = 0; i < 2; i++ )
	{
		if ( m_hRocketWarningLight[i] )
			m_hRocketWarningLight[i]->SetColor( clr.r(), clr.g(), clr.b() );
	}
}

inline void CNPC_Apache::ShootAtPlayer( const Vector &vBasePos, const Vector &vGunDir )
{
	// Fire one shots per round right at the player, using usual rules
	FireBulletsInfo_t info;
	info.m_vecSrc = vBasePos;
	info.m_vecSpread = VECTOR_CONE_PRECALCULATED;
	info.m_flDistance = MAX_COORD_RANGE;
	info.m_iAmmoType = GetAmmoDef()->Index( "9mm" );
	info.m_iTracerFreq = 1;
	info.m_vecDirShooting = GetActualShootTrajectory( vBasePos );
	info.m_nFlags = FIRE_BULLETS_TEMPORARY_DANGER_SOUND;
	info.m_iPlayerDamage = sk_apache_50cal_dmg.GetFloat();

	QAngle	vGunAng;
	VectorAngles( vGunDir, vGunAng );
	
	FireBullets( info );

	// Fire the rest of the bullets at objects around the player
	CBaseEntity *ppNearbyTargets[16];
	int nActualTargets = BuildMissTargetList( 16, ppNearbyTargets );

	// Randomly sort it...
	int i;
	for ( i = 0; i < nActualTargets; ++i )
	{
		int nSwap = random->RandomInt( 0, nActualTargets - 1 ); 
		V_swap( ppNearbyTargets[i], ppNearbyTargets[nSwap] );
	}

	// Just shoot where we're facing
	float flConeDegrees = m_bNerfedFireCone ? sk_apache_fire_cone_nerfed.GetFloat() : sk_apache_fire_cone.GetFloat();
	int nBurstCount = sk_apache_burst_interval.GetInt();
	float flSinConeDegrees = sinf( flConeDegrees * 0.5f * (3.14f / 180.0f) );
	Vector vecSpread( flSinConeDegrees, flSinConeDegrees, flSinConeDegrees );

	// Every round: one bullet at the player (above), the others at props within 150 units to make them fly. Only with
	// fewer props than bullets the player can get more. m_nBurstHits stays 0, so that is one extra bullet a round, in
	// the last rounds of a burst.
	// How many times should we hit the player this time?
	int nDesiredHitCount = (int)(((float)( m_nMaxBurstHits - m_nBurstHits ) / (float)m_nRemainingBursts) + 0.5f);
	int nNearbyTargetCount = 0;
	int nPlayerShotCount = 0;
	for ( i = nBurstCount - 1; --i >= 0; )
	{
		// Find something interesting around the enemy to shoot instead of just missing.
		if ( nActualTargets > nNearbyTargetCount )
		{
			ppNearbyTargets[nNearbyTargetCount]->CollisionProp()->RandomPointInBounds( Vector(.25, .25, .25), Vector(.75, .75, .75), &info.m_vecDirShooting );
			info.m_vecDirShooting -= vBasePos;
			VectorNormalize( info.m_vecDirShooting );
			info.m_vecSpread = VECTOR_CONE_PRECALCULATED;
			info.m_flDistance = MAX_COORD_RANGE;
			info.m_nFlags = FIRE_BULLETS_TEMPORARY_DANGER_SOUND;
			
			FireBullets( info );

			++nNearbyTargetCount;
			continue;
		}

		if ( GetEnemy() && GetEnemy()->GetWaterLevel() < WL_Eyes && ( nPlayerShotCount < nDesiredHitCount ))
		{
			GetEnemy()->CollisionProp()->RandomPointInBounds( Vector(0, 0, 0), Vector(1, 1, 1), &info.m_vecDirShooting );
			info.m_vecDirShooting -= vBasePos;
			VectorNormalize( info.m_vecDirShooting );
			info.m_vecSpread = VECTOR_CONE_PRECALCULATED;
			info.m_flDistance = MAX_COORD_RANGE;
			info.m_nFlags = FIRE_BULLETS_TEMPORARY_DANGER_SOUND;
			FireBullets( info );
			++nPlayerShotCount;
			continue;
		}

		// Nothing nearby; just fire randomly...
		info.m_vecDirShooting = vGunDir;
		info.m_vecSpread = vecSpread;
		info.m_flDistance = 8192;
		info.m_nFlags = FIRE_BULLETS_TEMPORARY_DANGER_SOUND;

		FireBullets( info );
	}
}

bool CNPC_Apache::CanFire9mm()
{
	if ( m_bBlindfire )
		return true;

	return IRelationType( GetEnemy() ) == D_HT && ( gpGlobals->curtime - GetEnemyLastTimeSeen() ) <= 1.0f;
}

// Only turns the model of the gun, 10 degrees to each side at most.
void CNPC_Apache::AimGun9mm( const Vector &vTargetDir )
{
	Vector vecOut;
	VectorIRotate( vTargetDir, EntityToWorldTransform(), vecOut );

	QAngle angles;
	VectorAngles( vecOut, angles );

	if ( angles.y > 180 )
	{
		angles.y = angles.y - 360;
	}
	else if ( angles.y < -180 )
	{
		angles.y = angles.y + 360;
	}
	if ( angles.x > 180 )
	{
		angles.x = angles.x - 360;
	}
	else if ( angles.x < -180 )
	{
		angles.x = angles.x + 360;
	}

	angles.x = clamp( angles.x, -10.0f, 10.0f );
	angles.y = clamp( angles.y, -10.0f, 10.0f );

	if ( angles.x > m_angGun.x )
	{
		m_angGun.x = std::min( angles.x, m_angGun.x + 12 );
	}
	if ( angles.x < m_angGun.x )
	{
		m_angGun.x = std::max( angles.x, m_angGun.x - 12 );
	}
	if ( angles.y > m_angGun.y )
	{
		m_angGun.y = std::min( angles.y, m_angGun.y + 12 );
	}
	if ( angles.y < m_angGun.y )
	{
		m_angGun.y = std::max( angles.y, m_angGun.y - 12 );
	}

	SetPoseParameter( "weapon_pitch", -m_angGun.x );
	SetPoseParameter( "weapon_yaw", m_angGun.y );
}

bool CNPC_Apache::DoGunCharging()
{
	if ( m_flChargeTime > gpGlobals->curtime )
		return false;

	m_nGunState = GUN_STATE_FIRING;
	m_nRemainingBursts = random->RandomInt( sk_apache_burst_count_min.GetInt(), sk_apache_burst_count_max.GetInt() );
	m_nMaxBurstHits = random->RandomInt( sk_apache_burst_hit_min.GetInt(), sk_apache_burst_hit_max.GetInt() );
	m_nBurstHits = 0;
	m_MuzzleParticle.TurnOn();
	SetPauseState( PAUSE_AT_NEXT_LOS_POSITION );
	return true;
}

// For enemies other than the player. The only caller passes bHitEnemy false, so nothing is aimed
// exactly. The bullets do no damage either: 9mm has none of its own (bms_ammodef.cpp) and this sets none.
void CNPC_Apache::ShootAtEnemy( const Vector &vBasePos, const Vector &vGunDir, bool bHitEnemy )
{
	float flConeDegrees = m_bNerfedFireCone ? sk_apache_fire_cone_nerfed.GetFloat() : sk_apache_fire_cone.GetFloat();
	int nShots = sk_apache_burst_interval.GetInt();
	float flSinConeDegrees = sinf( flConeDegrees * 0.5f * (3.14f / 180.0f) );
	Vector vecSpread( flSinConeDegrees, flSinConeDegrees, flSinConeDegrees );

	if ( bHitEnemy && GetEnemy() )
	{
		if ( GetEnemy() )
		{
			const Vector &vecEnemyPos = GetEnemy()->WorldSpaceCenter();
			Vector vecLineEnd;
			VectorMA( vBasePos, 1024.0f, vGunDir, vecLineEnd );
			Vector vecClosest;
			float flT;
			CalcClosestPointOnLine( vecEnemyPos, vBasePos, vecLineEnd, vecClosest, &flT );
			if ( flT > 0.0f )
			{
				Vector vecDir = vecEnemyPos - vBasePos;
				float flDist = VectorNormalize( vecDir );
				if ( ( vecEnemyPos - vecClosest ).Length() / flDist <= flSinConeDegrees )
				{
					FireBulletsInfo_t info( 1, vBasePos, vecDir, vec3_origin, 8192, GetAmmoDef()->Index( "9mm" ) );
					info.m_iTracerFreq = 1;
					FireBullets( info );
					nShots--;
				}
			}
		}
	}

	if ( GetEnemy() )
	{
		CSoundEnt::InsertSound( SOUND_DANGER, GetEnemy()->WorldSpaceCenter(), 180, 0.5f, this, SOUNDENT_CHANNEL_REPEATED_DANGER );
	}

	FireBulletsInfo_t info( nShots, vBasePos, vGunDir, vecSpread, 8192, GetAmmoDef()->Index( "9mm" ) );
	info.m_iTracerFreq = 1;
	FireBullets( info );
}

bool CNPC_Apache::DoGunFiring( const Vector &vTipPos, const Vector &vGunDir, const Vector &vTargetPos )
{
	if ( m_pGunFiringSound )
	{
		if ( CSoundEnvelopeController::GetController().SoundGetVolume( m_pGunFiringSound ) != 1.0f )
		{
			CSoundEnvelopeController::GetController().SoundChangeVolume( m_pGunFiringSound, 1.0f, 0.01f );
		}
	}

	if ( GetEnemy() && GetEnemy()->IsPlayer() )
	{
		ShootAtPlayer( vTipPos, vGunDir );
	}
	else
	{
		ShootAtEnemy( vTipPos, vGunDir, false );
	}

	if ( --m_nRemainingBursts > 0 )
		return false;

	if ( m_pGunFiringSound )
	{
		CSoundEnvelopeController::GetController().SoundChangeVolume( m_pGunFiringSound, 0.0f, 0.01f );
	}

	float flRestTime = sk_apache_resttime.GetFloat();
	float flVariance = flRestTime * 0.1f;
	m_flNextAttack = gpGlobals->curtime + random->RandomFloat( flRestTime - flVariance, flRestTime + flVariance );
	m_nGunState = GUN_STATE_IDLE;
	SetPauseState( PAUSE_NO_PAUSE );
	m_MuzzleParticle.TurnOff( 0 );
	return true;
}

void CNPC_Apache::DoGunIdle( const Vector &vGunDir, const Vector &vTargetDir )
{
	// Can't continually fire....
	if ( m_flNextAttack > gpGlobals->curtime )
		return;

	// Don't fire if we're too far away, or if the enemy isn't in front of us
	if ( !GetEnemy() )
		return;

	float flDistSqr = WorldSpaceCenter().DistToSqr( GetEnemy()->WorldSpaceCenter() );
	if ( flDistSqr > 16000.0f * 16000.0f )
		return;

	// Half the fire cone, but at least 15 degrees.
	// If he's mostly within the cone, shoot away!
	float flChargeCone = ( m_bNerfedFireCone ? sk_apache_fire_cone_nerfed.GetFloat() : sk_apache_fire_cone.GetFloat() ) * 0.5f;
	if ( flChargeCone < 15.0f )
	{
		flChargeCone = 15.0f;
	}

	float flCosConeDegrees = cosf( flChargeCone * (3.14f / 180.0f) );
	float fDotPr = DotProduct( vGunDir, vTargetDir );
	if ( fDotPr < flCosConeDegrees )
		return;

	EmitSound( "NPC_Apache.ChargeGun" );
	float flChargeTime = sk_apache_chargetime.GetFloat();
	float flVariance = flChargeTime * 0.1f;
	m_flChargeTime = gpGlobals->curtime + random->RandomFloat( flChargeTime - flVariance, flChargeTime + flVariance );
	m_nGunState = GUN_STATE_CHARGING;
}

inline void CNPC_Apache::AttemptToFire9mm()
{
	if ( !IsAlive() || !m_bAllowMiniGun )
	{
		if ( m_nGunState != GUN_STATE_IDLE )
		{
			m_nGunState = GUN_STATE_IDLE;
			SetPauseState( PAUSE_NO_PAUSE );
			m_MuzzleParticle.TurnOff( 0 );

			if ( m_pGunFiringSound && CSoundEnvelopeController::GetController().SoundGetVolume( m_pGunFiringSound ) != 1.0f )
			{
				CSoundEnvelopeController::GetController().SoundChangeVolume( m_pGunFiringSound, 0.0f, 0.0f );
			}
		}
		return;
	}

#ifdef _MSC_VER
	if ( m_nGunState == GUN_STATE_IDLE && !CanFire9mm() )
		return;
#else
	if ( m_nGunState == GUN_STATE_IDLE )
	{
		bool bCanFire = m_bBlindfire || ( IRelationType( GetEnemy() ) == D_HT && ( gpGlobals->curtime - GetEnemyLastTimeSeen() ) <= 1.0f );
		if ( !bCanFire )
			return;
	}
#endif

	// Get gun attachment points
	Vector vBasePos;
	GetAttachment( m_iAttachmentGun, vBasePos );

	if ( GetEnemy() && GetEnemy()->IsAlive() )
	{
		m_vecTargetPosition = GetEnemy()->WorldSpaceCenter();
	}

	Vector vTargetDir = m_vecTargetPosition - vBasePos;
	VectorNormalize( vTargetDir );

	// Makes the model of the gun point to where we're aiming.
	AimGun9mm( vTargetDir );

	// Are we charging?
	if ( m_nGunState == GUN_STATE_CHARGING )
	{
		if ( !DoGunCharging() )
			return;
	}

	Vector vTipPos;
	GetAttachment( m_iAttachmentMuzzle, vTipPos );

	Vector vGunDir = vTipPos - vBasePos;
	VectorNormalize( vGunDir );

	if ( m_nGunState == GUN_STATE_FIRING )
	{
		DoGunFiring( vTipPos, vGunDir, m_vecTargetPosition );
		return;
	}

	DoGunIdle( vGunDir, vTargetDir );
}

// Fires at once (after 1 s of charging) and also makes the target the enemy.
inline void CNPC_Apache::InputSetRocketTarget( inputdata_t &inputdata )
{
	SetTarget( gEntList.FindEntityByName( NULL, inputdata.value.String(), this, inputdata.pActivator, inputdata.pCaller ) );
	m_hForcedRocketTarget = GetTarget();

	if ( !GetTarget() )
		return;

	m_flNextRpgAttack = 0;
	if ( m_nRocketState != 0 )
	{
		m_nRocketState = 0;
		UpdateWarningLights( m_nRocketState );
	}

	SetEnemy( GetTarget(), true );
	GetEnemies()->UpdateMemory( NULL, GetTarget(), GetTarget()->GetAbsOrigin(), 0.1f, true );
}

void CNPC_Apache::InputEnableRockets( inputdata_t &inputdata )
{
	m_bAllowRockets = true;
}

void CNPC_Apache::InputDisableRockets( inputdata_t &inputdata )
{
	m_bAllowRockets = false;
}

void CNPC_Apache::InputEnableMiniGun( inputdata_t &inputdata )
{
	m_bAllowMiniGun = true;
}

void CNPC_Apache::InputDisableMiniGun( inputdata_t &inputdata )
{
	m_bAllowMiniGun = false;
}

void CNPC_Apache::InputEnableRocketBarrage( inputdata_t &inputdata )
{
	m_bAllowRocketBarrage = true;
}

void CNPC_Apache::InputDisableRocketBarrage( inputdata_t &inputdata )
{
	m_bAllowRocketBarrage = false;
}

// Smoke only, no damage. 0 goes one level up, any other number goes straight to the worst.
inline void CNPC_Apache::InputForceIncrementDamageEffectLevel( inputdata_t &inputdata )
{
	if ( inputdata.value.Int() )
	{
		m_iDamageLevel = 2;

		PlayDangerCrashSound();
	}
	else
	{
		m_iDamageLevel = clamp( m_iDamageLevel + 1, 0, 2 );
	}

	if ( m_iDamageLevel >= 1 )
	{
		DispatchParticleEffect( "apache_main_smoke", PATTACH_POINT_FOLLOW, this, "Damage0" );

		if ( m_iDamageLevel >= 2 )
		{
			DispatchParticleEffect( "apache_tail_smoke", PATTACH_POINT_FOLLOW, this, "Damage1" );
		}
	}

	if ( !HasSpawnFlags( 0x80000 ) )
	{
		m_sDamageTransition = m_iDamageLevel;
	}
}

void CNPC_Apache::InputOmniscientOn( inputdata_t &inputdata )
{
	m_bOmniscient = true;
}

void CNPC_Apache::InputOmniscientOff( inputdata_t &inputdata )
{
	m_bOmniscient = false;
}

void CNPC_Apache::InputBlindfireOn( inputdata_t &inputdata )
{
	m_bBlindfire = true;
}

void CNPC_Apache::InputBlindfireOff( inputdata_t &inputdata )
{
	m_bBlindfire = false;
}

// Generated from server_srv.so's datatables.
// Items are in retail construction order.

BEGIN_DATADESC( CNPC_Apache )	// base CAI_BaseHelicopter
	DEFINE_FIELD( m_vecTargetPosition, FIELD_VECTOR ),	// +0xfdc
	DEFINE_FIELD( m_angGun, FIELD_VECTOR ),	// +0xfe8
	DEFINE_FIELD( m_nRemainingBursts, FIELD_INTEGER ),	// +0xff4
	DEFINE_FIELD( m_nMaxBurstHits, FIELD_INTEGER ),	// +0xff8
	DEFINE_FIELD( m_nBurstHits, FIELD_INTEGER ),	// +0xffc
	DEFINE_FIELD( m_flChargeTime, FIELD_TIME ),	// +0xfd8
	DEFINE_FIELD( m_nGunState, FIELD_INTEGER ),	// +0xfd4
	DEFINE_FIELD( m_nBossStage, FIELD_INTEGER ),	// +0x1004
	DEFINE_FIELD( m_nRocketState, FIELD_INTEGER ),	// +0xfc4
	DEFINE_FIELD( m_vLinearAcceleration, FIELD_VECTOR ),	// +0x1068
	DEFINE_FIELD( m_vTargetPosition, FIELD_VECTOR ),	// +0x1074
	DEFINE_FIELD( m_vFacingDirection, FIELD_VECTOR ),	// +0x1080
	DEFINE_FIELD( m_flNextRpgAttack, FIELD_TIME ),	// +0xfc8
	DEFINE_FIELD( m_flGoalRollDmg, FIELD_FLOAT ),	// +0xfcc
	DEFINE_FIELD( m_hForcedRocketTarget, FIELD_EHANDLE ),	// +0xfd0
	DEFINE_FIELD( m_iDamageLevel, FIELD_INTEGER ),	// +0x1000
	DEFINE_EMBEDDED( m_MuzzleParticle ),	// +0x108c td=CParticleEmitterHelper
	DEFINE_INPUTFUNC( FIELD_STRING, "SetRocketTarget", InputSetRocketTarget ),
	DEFINE_INPUTFUNC( FIELD_VOID, "EnableRockets", InputEnableRockets ),
	DEFINE_INPUTFUNC( FIELD_VOID, "DisableRockets", InputDisableRockets ),
	DEFINE_INPUTFUNC( FIELD_VOID, "EnableMiniGun", InputEnableMiniGun ),
	DEFINE_INPUTFUNC( FIELD_VOID, "DisableMiniGun", InputDisableMiniGun ),
	DEFINE_INPUTFUNC( FIELD_VOID, "EnableRocketBarrage", InputEnableRocketBarrage ),
	DEFINE_INPUTFUNC( FIELD_VOID, "DisableRocketBarrage", InputDisableRocketBarrage ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "ForceIncrementDamageEffectLevel", InputForceIncrementDamageEffectLevel ),
	DEFINE_INPUTFUNC( FIELD_VOID, "OmniscientOn", InputOmniscientOn ),
	DEFINE_INPUTFUNC( FIELD_VOID, "OmniscientOff", InputOmniscientOff ),
	DEFINE_INPUTFUNC( FIELD_VOID, "BlindfireOn", InputBlindfireOn ),
	DEFINE_INPUTFUNC( FIELD_VOID, "BlindfireOff", InputBlindfireOff ),
	DEFINE_OUTPUT( m_OnWishToDie, "OnWishToDie" ),	// +0x1094
	DEFINE_OUTPUT( m_OnBossStage0, "m_OnBossStage0" ),	// +0x1008
	DEFINE_OUTPUT( m_OnBossStage1, "m_OnBossStage1" ),	// +0x1020
	DEFINE_OUTPUT( m_OnBossStage2, "m_OnBossStage2" ),	// +0x1038
	DEFINE_OUTPUT( m_OnBossStage3, "m_OnBossStage3" ),	// +0x1050
	DEFINE_SOUNDPATCH( m_pGunFiringSound ),	// +0x10ac
	DEFINE_SOUNDPATCH( m_pDangerCrashSound ),	// +0x10b0
	DEFINE_FIELD( m_bAllowMiniGun, FIELD_BOOLEAN ),	// +0x10b4
	DEFINE_FIELD( m_bAllowRockets, FIELD_BOOLEAN ),	// +0x10b5
	DEFINE_FIELD( m_bAllowRocketBarrage, FIELD_BOOLEAN ),	// +0x10b6
	DEFINE_FIELD( m_iRocketBarrageShots, FIELD_INTEGER ),	// +0x10b8
	DEFINE_FIELD( m_bRightRocket, FIELD_BOOLEAN ),	// +0x10bc
	DEFINE_FIELD( m_hRocketWarningLight[0], FIELD_EHANDLE ),	// +0x10c0
	DEFINE_FIELD( m_hRocketWarningLight[1], FIELD_EHANDLE ),	// +0x10c4
	DEFINE_FIELD( m_bBlindfire, FIELD_BOOLEAN ),	// +0x10c8
	DEFINE_FIELD( m_bOmniscient, FIELD_BOOLEAN ),	// +0x10c9
	DEFINE_KEYFIELD( m_bNerfedFireCone, FIELD_BOOLEAN, "bNerfedFireCone" ),	// +0x10ca
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_apache, CNPC_Apache );	// sizeof 4300

inline int CNPC_Apache::BuildMissTargetList( int nCount, CBaseEntity **ppMissCandidates )
{
	int numMissCandidates = 0;

	CBaseEntity *pEnts[256];
	Vector radius( 150, 150, 150 );
	const Vector &vecSource = GetEnemy()->WorldSpaceCenter();

	int numEnts = UTIL_EntitiesInBox( pEnts, 256, vecSource - radius, vecSource+radius, 0 );

	for ( int i = 0; i < numEnts; i++ )
	{
		if ( pEnts[i] == NULL )
			continue;

		if ( numMissCandidates >= nCount )
			break;

		if ( pEnts[i] == GetEnemy() )
			continue;

		// See if it's a good target candidate
		if ( FClassnameIs( pEnts[i], "prop_dynamic" ) || 
			 FClassnameIs( pEnts[i], "prop_physics" ) || 
			 FClassnameIs( pEnts[i], "physics_prop" ) )
		{
			ppMissCandidates[numMissCandidates++] = pEnts[i];
		}
	}

	return numMissCandidates;
}

#ifndef _MSC_VER
inline
#endif
void CNPC_Apache::UpdateDamageParticles()
{
	if ( m_iDamageLevel >= 1 )
	{
		DispatchParticleEffect( "apache_main_smoke", PATTACH_POINT_FOLLOW, this, "Damage0" );

		if ( m_iDamageLevel >= 2 )
		{
			DispatchParticleEffect( "apache_tail_smoke", PATTACH_POINT_FOLLOW, this, "Damage1" );
		}
	}
}

FORCEINLINE void CNPC_Apache::IncrementDamageLevel()
{
	m_iDamageLevel = clamp( m_iDamageLevel + 1, 0, 2 );

	if ( !HasSpawnFlags( 0x80000 ) )
	{
		m_sDamageTransition = m_iDamageLevel;
	}

	UpdateDamageParticles();
}

