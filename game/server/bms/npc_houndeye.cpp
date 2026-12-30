//========= Copyright Valve Corporation, All rights reserved. ============//

// Purpose: Houndeyes. One class, three entities, told apart by m_eHoundeyeType:
//			npc_houndeye			sonic blast that damages and pushes
//			npc_houndeye_knockback	the big one: a far harder push, but its blast does no damage
//			npc_houndeye_suicide	explodes when it reaches an enemy or takes any damage at all
//
//			A blast starts within sk_houndeye_blast_radius (156 units shipped, skill.cfg) but hits enemies
//			within 1.5 times that, through walls, and at full damage out to the edge. At least 4 seconds between
//			blasts, which it spends running for cover if it sees its enemy, and at most two squad members
//			attack at once.
//			They hate the player, humans, machines and snarks.
//			All of them die if they stand in water deeper than their feet (CAI_DrowningBehavior).

#include "cbase.h"
#include "particle_parse.h"
#include "ai_behavior.h"
#include "ai_basenpc.h"
#include "ai_behavior_assault.h"
#include "ai_behavior_drown.h"
#include "ai_behavior_force_leap.h"
#include "ammodef.h"
#include "npcevent.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// The shipped values come from skill.cfg. The settings it doesn't have keep the default given here:
// sk_houndeye_knockback_blast_damage, sk_houndeye_blast_delay and sk_houndeye_suicide_dmg.
ConVar sk_houndeye_health( "sk_houndeye_health", "0", 0 );
ConVar sk_houndeye_health_knockback( "sk_houndeye_health_knockback", "0", 0 );	// 110 shipped; the other two have sk_houndeye_health, 50
ConVar sk_houndeye_blast_damage( "sk_houndeye_blast_dmg", "0", 0 );
ConVar sk_houndeye_knockback_blast_damage( "sk_houndeye_knockback_blast_damage", "0", 0 );	// does nothing, see Knockback()
ConVar sk_houndeye_blast_force( "sk_houndeye_blast_force", "0", 0 );	// push in units/s at point blank, 300 shipped; players only
ConVar sk_houndeye_blast_force_knockback_variant( "sk_houndeye_blast_force_knockback_variant", "2200", 0 );	// 1700 shipped
ConVar sk_houndeye_blast_punch_angle( "sk_houndeye_punch_angle", "0", 0 );	// view kick in degrees at point blank
ConVar sk_houndeye_blast_punch_angle_knockback_variant( "sk_houndeye_punch_angle_knockback_variant", "35", 0 );
ConVar sk_houndeye_blast_radius( "sk_houndeye_blast_radius", "0", 0 );
ConVar sk_houndeye_blast_delay( "sk_houndeye_blast_delay", "4", 0 );	// seconds between two blasts of one houndeye
// Multiply the damage it takes from each kind of hit; all 1 as shipped
ConVar sk_houndeye_bullet_dmg_scale( "sk_houndeye_bullet_dmg_scale", "0", 0 );
ConVar sk_houndeye_357_dmg_scale( "sk_houndeye_357_dmg_scale", "0", 0 );
ConVar sk_houndeye_buckshot_dmg_scale( "sk_houndeye_buckshot_dmg_scale", "0", 0 );
ConVar sk_houndeye_blunt_dmg_scale( "sk_houndeye_blunt_dmg_scale", "0", 0 );
ConVar sk_houndeye_suicide_radius( "sk_houndeye_suicide_radius", "150", 0 );	// 60 shipped
ConVar sk_houndeye_suicide_dmg( "sk_houndeye_suicide_dmg", "50", 0 );
ConVar bm_sv_houndeye_tinnitus( "sv_houndeye_tinnitus", "0", FCVAR_ARCHIVE );	// 1 = a blast also makes the player's ears ring
#include "props.h"
#include "world.h"
#include "hl2_shareddefs.h"

#define HOUNDEYE_SUICIDE	1
#define HOUNDEYE_KNOCKBACK	2

int ACT_HOUNDEYE_PORTAL_LEAP;							// not used: leaps out of an env_xen_portal play ACT_GLIDE
int AE_HOUND_PRE_RANGE_ATTACK1;							// start of the charge: sound only, but the suicide type explodes here already
int AE_HOUND_RANGE_ATTACK1;								// the blast itself

class CNPC_Houndeye : public CAI_BehaviorHost<CAI_BaseNPC>
{
public:
	DECLARE_CLASS( CNPC_Houndeye, CAI_BehaviorHost<CAI_BaseNPC> );
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void Precache();
	virtual Class_T Classify();
	virtual void Event_Killed( CTakeDamageInfo const& a0 );
	virtual void StartTouch( CBaseEntity* a0 );
	virtual void HandleAnimEvent( animevent_t* a0 );
	virtual int OnTakeDamage_Alive( CTakeDamageInfo const& a0 );
	virtual bool ShouldGib( CTakeDamageInfo const& a0 );
	virtual bool BecomeRagdoll( CTakeDamageInfo const& a0, Vector const& a1 );
	virtual void NPCThink();
	virtual int SelectSchedule();
	virtual int SelectFailSchedule( int a0, int a1, int a2 );
	virtual void StartTask( Task_t const* a0 );
	virtual void BuildScheduleTestBits();
	virtual bool OnBehaviorChangeStatus( CAI_BehaviorBase* a0, bool a1 );
	virtual void DeathSound( CTakeDamageInfo const& a0 );
	virtual void AlertSound();
	virtual void IdleSound();
	virtual void PainSound( CTakeDamageInfo const& a0 );
	virtual bool ShouldPlayIdleSound();
	virtual bool OnObstructionPreSteer( AILocalMoveGoal_t* a0, float a1, AIMoveResult_t* a2 );
	virtual int RangeAttack1Conditions( float a0, float a1 );
	virtual float InnateRange1MaxRange();
	virtual bool UseAttackSquadSlots();
	virtual bool CreateBehaviors();
	virtual bool OnInsufficientStopDist( AILocalMoveGoal_t* a0, float a1, AIMoveResult_t* a2 );
	void InputAssault( inputdata_t &inputdata );
	void InputEnableMemUpdatePerFrame( inputdata_t &inputdata );
	void InputDisableMemUpdatePerFrame( inputdata_t &inputdata );

	void DoSonicBlast( float flScale );
	void Explode();
	void Knockback();
	void HoundeyeSuicide();

	DEFINE_CUSTOM_AI;

private:
	CAI_DrowningBehavior	m_DrowningBehavior;	// 0xe58
	CAI_ForceLeapBehavior	m_ForceLeapBehavior;	// 0xe6c	// lets env_xen_portal throw it out of the portal
	CAI_AssaultBehavior	m_AssaultBehavior;	// 0xe90
	EHANDLE	m_hBlocker;	// 0xec4						// last physics prop that was in its way
	int	m_eHoundeyeType;	// 0xec8
	float	m_flNextIdleSound;	// 0xecc
	bool	m_bEnableMemoryUpdateEveryFrame = false;	// 0xed0
	char	m_pad_ed1[3];
	float	m_fLastBlastAttack = 0.0f;	// 0xed4
	// sizeof 3800 (0xed8)
};

inline void CNPC_Houndeye::Spawn()
{
	Precache();

	SetState( NPC_STATE_IDLE );

	BaseClass::Spawn();

	m_eHoundeyeType = 0;
	if ( FClassnameIs( this, "npc_houndeye_suicide" ) )
	{
		m_eHoundeyeType = HOUNDEYE_SUICIDE;
	}
	if ( FClassnameIs( this, "npc_houndeye_knockback" ) )
	{
		m_eHoundeyeType = HOUNDEYE_KNOCKBACK;
	}

	switch ( m_eHoundeyeType )
	{
	case 0:
		SetModel( "models/xenians/houndeye.mdl" );
		break;
	case HOUNDEYE_SUICIDE:
		SetModel( "models/xenians/houndeye_suicide.mdl" );
		break;
	case HOUNDEYE_KNOCKBACK:
		SetModel( "models/xenians/houndeye_knockback.mdl" );
		break;
	default:
		SetModel( "models/xenians/houndeye.mdl" );
		break;
	}

	SetMoveType( MOVETYPE_STEP );
	SetHullType( (Hull_t)10 );
	SetHullSizeNormal();

	SetSolid( SOLID_BBOX );
	AddSolidFlags( FSOLID_NOT_STANDABLE );

	CapabilitiesClear();
	CapabilitiesAdd( bits_CAP_MOVE_GROUND | bits_CAP_INNATE_RANGE_ATTACK1 | bits_CAP_SQUAD );

	CollisionProp()->SetSurroundingBoundsType( USE_HITBOXES );

	SetBloodColor( BLOOD_COLOR_GREEN );

	if ( m_eHoundeyeType == HOUNDEYE_KNOCKBACK )
	{
		SetHealth( sk_houndeye_health_knockback.GetInt() );
		SetMaxHealth( sk_houndeye_health_knockback.GetInt() );
	}
	else
	{
		SetHealth( sk_houndeye_health.GetInt() );
		SetMaxHealth( sk_houndeye_health.GetInt() );
	}

	m_flFieldOfView = 0.5f;

	NPCInit();

	m_flNextIdleSound = 0;
	m_bEnableMemoryUpdateEveryFrame = false;
}

inline void CNPC_Houndeye::Precache()
{
	PrecacheScriptSound( "npc_houndeye.Blast" );
	PrecacheScriptSound( "npc_houndeye.Charge" );
	PrecacheScriptSound( "npc_houndeye.Die" );
	PrecacheScriptSound( "npc_houndeye.Pain" );
	PrecacheScriptSound( "npc_houndeye.Alert" );
	PrecacheScriptSound( "npc_houndeye.Idle" );

	PrecacheParticleSystem( "houndeye_sonic_attack" );
	PrecacheParticleSystem( "houndeye_explosion" );
	PrecacheParticleSystem( "houndeye_knockback_attack" );

	PropBreakablePrecacheAll( MAKE_STRING( "models/xenians/houndeye.mdl" ) );
	PropBreakablePrecacheAll( MAKE_STRING( "models/xenians/houndeye_suicide.mdl" ) );
	PropBreakablePrecacheAll( MAKE_STRING( "models/xenians/houndeye_knockback.mdl" ) );

	BaseClass::Precache();
}

inline Class_T CNPC_Houndeye::Classify()
{
	return CLASS_HOUNDEYE;
}

inline void CNPC_Houndeye::Event_Killed( CTakeDamageInfo const& a0 )
{
	StopParticleEffects( this );

	// Killed by a head shot: switch to the burst eye
	if ( LastHitGroup() == HITGROUP_HEAD )
	{
		SetBodygroup( FindBodygroupByName( "eye" ), 1 );
	}

	BaseClass::Event_Killed( a0 );

	if ( m_eHoundeyeType == HOUNDEYE_SUICIDE )
	{
		Explode();
	}
}

inline void CNPC_Houndeye::StartTouch( CBaseEntity* a0 )
{
	BaseClass::StartTouch( a0 );

	// Touching anything it hates sets it off, no attack animation needed
	if ( m_eHoundeyeType == HOUNDEYE_SUICIDE && IRelationType( a0 ) == D_HT )
	{
		HoundeyeSuicide();
	}
}

void CNPC_Houndeye::HoundeyeSuicide()
{
	// It only kills itself here. The explosion comes from Event_Killed(), so shooting one sets it off just the same.
	CTakeDamageInfo info( GetWorldEntity(), GetWorldEntity(), Vector( 0, 0, 1024 ), GetAbsOrigin(), 8192.0f, DMG_ALWAYSGIB | DMG_SONIC | DMG_SHOCK | DMG_BLAST );
	TakeDamage( info );
}

inline void CNPC_Houndeye::HandleAnimEvent( animevent_t* a0 )
{
	int nEvent = a0->Event();
	if ( nEvent == AE_HOUND_PRE_RANGE_ATTACK1 )
	{
		switch ( m_eHoundeyeType )
		{
		case HOUNDEYE_SUICIDE:
			HoundeyeSuicide();
			break;
		case HOUNDEYE_KNOCKBACK:
			m_flNextIdleSound = gpGlobals->curtime + 0.4f;
			EmitSound( "npc_houndeye_knockback.Charge" );
			break;
		case 0:
			m_flNextIdleSound = gpGlobals->curtime + 0.4f;
			EmitSound( "npc_houndeye.Charge" );
			break;
		}
	}
	else if ( nEvent == AE_HOUND_RANGE_ATTACK1 )
	{
		switch ( m_eHoundeyeType )
		{
		case HOUNDEYE_SUICIDE:
			HoundeyeSuicide();
			break;
		case HOUNDEYE_KNOCKBACK:
			Knockback();
			break;
		case 0:
			DoSonicBlast( 1.0f );
			break;
		}
		m_fLastBlastAttack = gpGlobals->curtime;
	}
	else
	{
		BaseClass::HandleAnimEvent( a0 );
	}
}

inline int CNPC_Houndeye::OnTakeDamage_Alive( CTakeDamageInfo const& a0 )
{
	CTakeDamageInfo info = a0;

	if ( a0.GetDamageType() & DMG_BULLET )
	{
		if ( a0.GetAmmoType() != GetAmmoDef()->Index( "357" ) )
		{
			if ( a0.GetDamageType() & DMG_BUCKSHOT )
				info.ScaleDamage( sk_houndeye_buckshot_dmg_scale.GetFloat() );
			else
				info.ScaleDamage( sk_houndeye_bullet_dmg_scale.GetFloat() );
		}
		else
		{
			info.ScaleDamage( sk_houndeye_357_dmg_scale.GetFloat() );
		}
	}

	if ( a0.GetDamageType() & DMG_CLUB )
	{
		info.ScaleDamage( sk_houndeye_blunt_dmg_scale.GetFloat() );
	}

	if ( m_eHoundeyeType == HOUNDEYE_SUICIDE )
	{
		info.SetDamage( 8192.0f );
	}

	return BaseClass::OnTakeDamage_Alive( info );
}

inline bool CNPC_Houndeye::ShouldGib( CTakeDamageInfo const& a0 )
{
	if ( m_eHoundeyeType == HOUNDEYE_SUICIDE )
		return true;

	return CBaseCombatCharacter::ShouldGib( a0 );
}

inline bool CNPC_Houndeye::BecomeRagdoll( CTakeDamageInfo const& a0, Vector const& a1 )
{
	if ( m_eHoundeyeType == HOUNDEYE_SUICIDE )
	{
		RemoveDeferred();
		return false;
	}

	return BaseClass::BecomeRagdoll( a0, a1 );
}

inline void CNPC_Houndeye::NPCThink()
{
	// Always knows where its enemy is, seen or not. Without an enemy it picks the player.
	if ( m_bEnableMemoryUpdateEveryFrame )
	{
		if ( GetEnemy() )
		{
			UpdateEnemyMemory( GetEnemy(), GetEnemy()->GetAbsOrigin() );
		}
		else
		{
			SetEnemy( UTIL_GetLocalPlayer() );
			UpdateEnemyMemory( GetEnemy(), GetEnemy()->GetAbsOrigin() );
			DevMsg( " \n xxxxxxxxx MemoryUpdatePErFrame - ENEMY NOT FOUND xxxxxxxxxxxx \n " );
		}
	}

	BaseClass::NPCThink();
}

inline int CNPC_Houndeye::SelectSchedule()
{
	if ( BehaviorSelectSchedule() )
		return BaseClass::SelectSchedule();

	return BaseClass::SelectSchedule();
}

// Path blocked by a physics prop within half the blast radius: blast it out of the way
inline int CNPC_Houndeye::SelectFailSchedule( int a0, int a1, int a2 )
{
	if ( m_hBlocker && IsPathTaskFailure( (AI_TaskFailureCode_t)a2 ) )
	{
		if ( ( GetAbsOrigin() - m_hBlocker->GetAbsOrigin() ).Length() < InnateRange1MaxRange() * 0.5f )
			return SCHED_RANGE_ATTACK1;
	}

	return BaseClass::SelectFailSchedule( a0, a1, a2 );
}

inline void CNPC_Houndeye::StartTask( Task_t const* a0 )
{
	switch ( a0->iTask )
	{
	case TASK_SMALL_FLINCH:
		Remember( bits_MEMORY_FLINCHED );
		SetIdealActivity( GetFlinchActivity( false, false ) );
		m_flNextFlinchTime = gpGlobals->curtime + random->RandomFloat( 1.5f, 3.0f );
		break;

	case TASK_BIG_FLINCH:
		Remember( bits_MEMORY_FLINCHED );
		SetIdealActivity( GetFlinchActivity( true, false ) );
		m_flNextFlinchTime = gpGlobals->curtime + random->RandomFloat( 0.5f, 1.5f );
		break;
	}

	BaseClass::StartTask( a0 );
}

inline void CNPC_Houndeye::BuildScheduleTestBits()
{
	// Removes the schedule's interrupts, so a started attack is carried through
	if ( IsCurSchedule( SCHED_RANGE_ATTACK1 ) )
	{
		ClearCustomInterruptConditions();
	}

	BaseClass::BuildScheduleTestBits();
}

inline bool CNPC_Houndeye::OnBehaviorChangeStatus( CAI_BehaviorBase* a0, bool a1 )
{
	if ( dynamic_cast<CAI_DrowningBehavior *>( a0 ) )
		return true;
	return false;
}

inline void CNPC_Houndeye::DeathSound( CTakeDamageInfo const& a0 )
{
	EmitSound( "npc_houndeye.Die" );
}

inline void CNPC_Houndeye::AlertSound()
{
	EmitSound( "npc_houndeye.Alert" );
}

inline void CNPC_Houndeye::IdleSound()
{
	if ( m_NPCState == NPC_STATE_IDLE )
	{
		EmitSound( "npc_houndeye.Idle" );
	}
	else
	{
		AlertSound();
	}

	m_flNextIdleSound = gpGlobals->curtime + 0.2f;
}

inline void CNPC_Houndeye::PainSound( CTakeDamageInfo const& a0 )
{
	EmitSound( "npc_houndeye.Pain" );
}

inline bool CNPC_Houndeye::ShouldPlayIdleSound()
{
	if ( GetSpawnFlags() & SF_NPC_GAG )
		return false;

	if ( m_flNextIdleSound > gpGlobals->curtime )
		return false;

	return random->RandomInt( 0, 20 ) == 0;
}

inline bool CNPC_Houndeye::OnObstructionPreSteer( AILocalMoveGoal_t* a0, float a1, AIMoveResult_t* a2 )
{
	if ( a0->directTrace.pObstruction )
	{
		CPhysicsProp *pProp = dynamic_cast<CPhysicsProp *>( a0->directTrace.pObstruction );
		if ( pProp )
		{
			m_hBlocker = pProp->GetRefEHandle();
		}
	}

	return BaseClass::OnObstructionPreSteer( a0, a1, a2 );
}

inline int CNPC_Houndeye::RangeAttack1Conditions( float a0, float a1 )
{
	if ( m_fLastBlastAttack + sk_houndeye_blast_delay.GetFloat() > gpGlobals->curtime )
		return COND_NONE;

	if ( !GetEnemy() )
		return COND_NONE;

	float flMaxRange = InnateRange1MaxRange();
	// Must face the enemy within 60 degrees to start, or 90 for the suicide type. The blast itself goes all around.
	float flMinDot = ( m_eHoundeyeType == HOUNDEYE_SUICIDE ) ? 0.0f : m_flFieldOfView;
	if ( a1 > flMaxRange )
		return COND_TOO_FAR_TO_ATTACK;

	if ( a0 < flMinDot )
		return COND_NOT_FACING_ATTACK;

	return COND_CAN_RANGE_ATTACK1;
}

inline float CNPC_Houndeye::InnateRange1MaxRange()
{
	if ( m_eHoundeyeType == HOUNDEYE_SUICIDE )
		return 50.0f;

	return sk_houndeye_blast_radius.GetFloat();
}

// Only two squad members get to attack at a time, the rest turn to face the enemy
inline bool CNPC_Houndeye::UseAttackSquadSlots()
{
	return true;
}

inline bool CNPC_Houndeye::CreateBehaviors()
{
	AddBehavior( &m_ForceLeapBehavior );
	AddBehavior( &m_DrowningBehavior );
	AddBehavior( &m_AssaultBehavior );

	return true;
}

inline bool CNPC_Houndeye::OnInsufficientStopDist( AILocalMoveGoal_t* a0, float a1, AIMoveResult_t* a2 )
{
	if ( a0->directTrace.fStatus == AIMR_BLOCKED_ENTITY && a0->directTrace.pObstruction )
	{
		CPhysicsProp *pProp = dynamic_cast<CPhysicsProp *>( a0->directTrace.pObstruction );
		if ( pProp )
		{
			m_hBlocker = pProp->GetRefEHandle();
		}
	}

	return false;
}

inline void CNPC_Houndeye::InputAssault( inputdata_t &inputdata )
{
	m_AssaultBehavior.SetParameters( AllocPooledString( inputdata.value.String() ), CUE_DONT_WAIT, RALLY_POINT_SELECT_DEFAULT );
}

// Damage doesn't fall off with distance and isn't blocked by walls. The push and view kick do fall off, and
// are weakest for a player at the houndeye's side. Other NPCs are only hit if the houndeye hates them.
inline void CNPC_Houndeye::DoSonicBlast( float flScale )
{
	CTakeDamageInfo info;
	info.SetAttacker( this );
	info.SetInflictor( this );
	info.SetDamageType( DMG_SONIC );

	CBaseEntity *pEntity = NULL;
	for ( CEntitySphereQuery sphere( GetAbsOrigin(), sk_houndeye_blast_radius.GetFloat() * 1.5f ); ( pEntity = sphere.GetCurrentEntity() ) != NULL; sphere.NextEntity() )
	{
		if ( pEntity->MyNPCPointer() && IRelationType( pEntity ) != D_HT )
			continue;

		info.SetDamage( sk_houndeye_blast_damage.GetFloat() );

		Vector vecDir = pEntity->GetAbsOrigin() - GetAbsOrigin();
		float flDist = vecDir.NormalizeInPlace();

		CalculateExplosiveDamageForce( &info, vecDir, GetAbsOrigin(), 2.5f );
		info.ScaleDamage( flScale );

		CBasePlayer *pPlayer = dynamic_cast<CBasePlayer *>( pEntity );
		if ( pPlayer )
		{
			Vector vecForward;
			AngleVectors( GetAbsAngles(), &vecForward );

			float flFalloff = 1.0f - flDist / ( sk_houndeye_blast_radius.GetFloat() * 2 );
			float flForce = sk_houndeye_blast_force.GetFloat() * flFalloff;
			flForce *= fabs( DotProduct( vecForward, vecDir ) );

			pPlayer->RemoveFlag( FL_ONGROUND );
			pPlayer->SetGroundEntity( NULL );

			if ( flForce > 0 && flFalloff > 0 )
			{
				if ( sk_houndeye_blast_punch_angle.GetFloat() > 0 )
				{
					QAngle angPunch;
					VectorAngles( -vecDir, angPunch );

					float flPunch = flFalloff * sk_houndeye_blast_punch_angle.GetFloat();
#ifdef _MSC_VER
					pPlayer->ViewPunch( QAngle( -flPunch, 0, clamp( TransformAnglesToLocalSpace( angPunch, pEntity->EntityToWorldTransform() ).y, -flPunch, flPunch ) ) );
#else
					QAngle angLocal;
					angLocal = TransformAnglesToLocalSpace( angPunch, pEntity->EntityToWorldTransform() );
					pPlayer->ViewPunch( QAngle( -flPunch, 0, clamp( angLocal.y, -flPunch, flPunch ) ) );
#endif
				}

				pPlayer->ApplyAbsVelocityImpulse( vecDir * flForce );

				if ( bm_sv_houndeye_tinnitus.GetBool() )
					pPlayer->OnDamagedByExplosion( info );
			}
		}

		pEntity->TakeDamage( info );
	}

	EmitSound( "npc_houndeye.Blast" );
	DispatchParticleEffect( "houndeye_sonic_attack", PATTACH_ABSORIGIN, this );
}

// Unlike the blast this hurts everything around it, friends too, less with distance, and walls block it
inline void CNPC_Houndeye::Explode()
{
	EmitSound( "npc_houndeye.Blast" );

	trace_t tr;
#ifdef BMS_WIN32_SERVER
	UTIL_TraceLine( GetAbsOrigin() + Vector( 0, 0, 48 ), GetAbsOrigin() - Vector( 0, 0, -64 ), MASK_VISIBLE_AND_NPCS, this, COLLISION_GROUP_NONE, &tr );
#else
	UTIL_TraceLine( GetAbsOrigin() + Vector( 0, 0, 48 ), GetAbsOrigin() + Vector( 0, 0, 64 ), MASK_VISIBLE_AND_NPCS, this, COLLISION_GROUP_NONE, &tr );
#endif

	CTakeDamageInfo info( this, this, sk_houndeye_suicide_dmg.GetFloat(), DMG_BLAST | DMG_SHOCK | DMG_SONIC | DMG_ALWAYSGIB );
	g_pGameRules->RadiusDamage( info, tr.endpos + Vector( 0, 0, 16 ), sk_houndeye_suicide_radius.GetFloat(), CLASS_NONE, NULL );

	DispatchParticleEffect( "houndeye_explosion", tr.endpos, GetAbsAngles() );
}

// Only throws players: the damage is filled in, but nothing ever calls TakeDamage() with it.
// The 30 unit lift gets the player off the ground so friction can't stop the push.
inline void CNPC_Houndeye::Knockback()
{
	CTakeDamageInfo info;
	info.SetAttacker( this );
	info.SetInflictor( this );
	info.SetDamageType( DMG_SONIC );

	CBaseEntity *pEntity = NULL;
	for ( CEntitySphereQuery sphere( GetAbsOrigin(), sk_houndeye_blast_radius.GetFloat() * 1.5f ); ( pEntity = sphere.GetCurrentEntity() ) != NULL; sphere.NextEntity() )
	{
		if ( pEntity->MyNPCPointer() && IRelationType( pEntity ) != D_HT )
			continue;

		info.SetDamage( sk_houndeye_knockback_blast_damage.GetFloat() );

		Vector vecDir = pEntity->GetAbsOrigin() - GetAbsOrigin();
		float flDist = vecDir.NormalizeInPlace();

		CalculateExplosiveDamageForce( &info, vecDir, GetAbsOrigin(), 2.5f );

		CBasePlayer *pPlayer = dynamic_cast<CBasePlayer *>( pEntity );
		if ( pPlayer )
		{
			Vector vecForward;
			AngleVectors( GetAbsAngles(), &vecForward );

			float flFalloff = 1.0f - flDist / ( sk_houndeye_blast_radius.GetFloat() * 2 );
			float flForce = sk_houndeye_blast_force_knockback_variant.GetFloat() * flFalloff;
			flForce *= fabs( DotProduct( vecForward, vecDir ) );

			pPlayer->RemoveFlag( FL_ONGROUND );
			pPlayer->SetGroundEntity( NULL );
			pPlayer->SetAbsOrigin( pPlayer->GetAbsOrigin() + Vector( 0, 0, 30 ) );

			if ( flForce > 0 && flFalloff > 0 )
			{
				if ( sk_houndeye_blast_punch_angle_knockback_variant.GetFloat() > 0 )
				{
					QAngle angPunch;
					VectorAngles( -vecDir, angPunch );

					float flPunch = flFalloff * sk_houndeye_blast_punch_angle_knockback_variant.GetFloat();
#ifdef _MSC_VER
					pPlayer->ViewPunch( QAngle( -flPunch, 0, clamp( TransformAnglesToLocalSpace( angPunch, pEntity->EntityToWorldTransform() ).y, -flPunch, flPunch ) ) );
#else
					QAngle angLocal;
					angLocal = TransformAnglesToLocalSpace( angPunch, pEntity->EntityToWorldTransform() );
					pPlayer->ViewPunch( QAngle( -flPunch, 0, clamp( angLocal.y, -flPunch, flPunch ) ) );
#endif
				}

				pPlayer->ApplyAbsVelocityImpulse( vecDir * flForce );

				if ( bm_sv_houndeye_tinnitus.GetBool() )
					pPlayer->OnDamagedByExplosion( info );
			}
		}
	}

	EmitSound( "npc_houndeye.Blast" );
	DispatchParticleEffect( "houndeye_knockback_attack", PATTACH_ABSORIGIN, this );
}

inline void CNPC_Houndeye::InputEnableMemUpdatePerFrame( inputdata_t &inputdata )
{
	m_bEnableMemoryUpdateEveryFrame = true;
}

inline void CNPC_Houndeye::InputDisableMemUpdatePerFrame( inputdata_t &inputdata )
{
	m_bEnableMemoryUpdateEveryFrame = false;
}

AI_BEGIN_CUSTOM_NPC( npc_cnpc_houndeye, CNPC_Houndeye )
	DECLARE_ACTIVITY( ACT_HOUNDEYE_PORTAL_LEAP )
	DECLARE_ANIMEVENT( AE_HOUND_PRE_RANGE_ATTACK1 )
	DECLARE_ANIMEVENT( AE_HOUND_RANGE_ATTACK1 )
AI_END_CUSTOM_NPC()

// Generated from server_srv.so's datatables.
// Items are in retail construction order.

BEGIN_DATADESC( CNPC_Houndeye )	// base CAI_BaseNPC
	DEFINE_FIELD( m_flNextIdleSound, FIELD_TIME ),	// +0xecc
	DEFINE_FIELD( m_fLastBlastAttack, FIELD_TIME ),	// +0xed4
	DEFINE_FIELD( m_hBlocker, FIELD_EHANDLE ),	// +0xec4
	DEFINE_FIELD( m_eHoundeyeType, FIELD_INTEGER ),	// +0xec8
	DEFINE_KEYFIELD( m_bEnableMemoryUpdateEveryFrame, FIELD_BOOLEAN, "m_bEnableMemoryUpdateEveryFrame" ),	// +0xed0
	// Assault takes the name of an assault_rallypoint. The other two inputs really do have "Input" in their names.
	DEFINE_INPUTFUNC( FIELD_STRING, "Assault", InputAssault ),
	DEFINE_INPUTFUNC( FIELD_VOID, "InputEnableMemUpdatePerFrame", InputEnableMemUpdatePerFrame ),
	DEFINE_INPUTFUNC( FIELD_VOID, "InputDisableMemUpdatePerFrame", InputDisableMemUpdatePerFrame ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_houndeye, CNPC_Houndeye );	// sizeof 3800

LINK_ENTITY_TO_CLASS( npc_houndeye_suicide, CNPC_Houndeye );	// sizeof 3800

LINK_ENTITY_TO_CLASS( npc_houndeye_knockback, CNPC_Houndeye );	// sizeof 3800


