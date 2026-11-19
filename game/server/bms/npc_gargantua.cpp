//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "eventqueue.h"
#include "dopplereffecthelper.h"
#include "particleemitterhelper.h"
#include "particle_parse.h"
#include "props.h"
#include "ai_baseactor.h"
#include "ai_behavior_actbusy.h"
#include "ai_behavior_assault.h"
#include "ai_behavior_chase.h"
#include "ai_behavior_taunt.h"
#include "physics_bone_follower.h"
#include "triggers.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_gargantua_melee_dmg( "sk_gargantua_melee_dmg", "0", 0 );
ConVar sk_gargantua_viewpunch_melee_left( "sk_gargantua_viewpunch_melee_left", "0", 0 );
ConVar sk_gargantua_viewpunch_melee_right( "sk_gargantua_viewpunch_melee_right", "0", 0 );
ConVar sk_gargantua_trig_push( "sk_gargantua_trig_push", "100", 0 );
ConVar sk_gargantua_trig_push_z( "sk_gargantua_trig_push_z", "30", 0 );
ConVar sk_gargantua_debug_allow_death( "sk_gargantua_debug_allow_death", "0", 0 );
ConVar sk_gargantua_flame_length( "sk_gargantua_flame_length", "450", 0 );
ConVar sk_gargantua_crush_distance( "sk_gargantua_crush_distance", "128", 0 );

static int ACT_ROAR;
static int AE_GARG_PUSH_TRIGGER;
static int AE_SCREEN_SHAKE;
static int AE_GARG_FLAME_LEFT;
static int AE_GARG_FLAME_RIGHT;
static int AE_GARG_SCREENSHAKE;
static int AE_GARG_REMOVE;
static int AE_MELEE_ATTACK_LEFT;
static int AE_MELEE_ATTACK_RIGHT;

enum
{
	SCHED_GARGANTUA_ROAR = LAST_SHARED_SCHEDULE,
	SCHED_GARGANTUA_PATROL,
};

class CNPC_Gargantua : public CAI_BaseActor
{
public:
	CNPC_Gargantua() :
		m_EyeParticle( "gargantua_eye" ),
		m_BreathSound( "npc_sounds_gargantua.Breath", 1.0f, 100.0f, 8016.0f )
	{
	}

	DECLARE_CLASS( CNPC_Gargantua, CAI_BaseActor );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void Precache();
	virtual Class_T Classify();
	virtual bool PassesDamageFilter( CTakeDamageInfo const& a0 );
	virtual void TraceAttack( CTakeDamageInfo const& a0, Vector const& a1, trace_t * a2, CDmgAccumulator* a3 );
	virtual void UpdateOnRemove();
	virtual bool CreateVPhysics();
	virtual float GetIdealSpeed() const;
	virtual void HandleAnimEvent( animevent_t* a0 );
	virtual int OnTakeDamage_Alive( CTakeDamageInfo const& a0 );
	virtual bool ShouldGib( CTakeDamageInfo const& a0 );
	virtual void RunAI();
	virtual void OnScheduleChange();
	virtual int SelectSchedule();
	virtual int SelectFailSchedule( int a0, int a1, int a2 );
	virtual int TranslateSchedule( int a0 );
	virtual void BuildScheduleTestBits();
	virtual bool CanFlinch();
	virtual void DeathSound( CTakeDamageInfo const& a0 );
	virtual void AlertSound();
	virtual void IdleSound();
	virtual void PainSound( CTakeDamageInfo const& a0 );
	virtual bool ShouldPlayIdleSound();
	virtual float MaxYawSpeed();
	virtual float StepHeight() const;
	virtual Vector FacingPosition();
	virtual int RangeAttack1Conditions( float a0, float a1 );
	virtual int MeleeAttack1Conditions( float a0, float a1 );
	virtual float InnateRange1MinRange();
	virtual float InnateRange1MaxRange();
	virtual bool ShouldProbeCollideAgainstEntity( CBaseEntity* a0 );
	virtual bool CreateBehaviors();
	CBaseEntity *CreateFlameEntity( const char *pszAttachment );
	void InputChasePlayer( inputdata_t &inputdata );
	void InputEndChase( inputdata_t &inputdata );
	void InputFindTriggers( inputdata_t &inputdata );
	void InputGargantuaExplode( inputdata_t &inputdata );
	void InputAssault( inputdata_t &inputdata );

	DEFINE_CUSTOM_AI;

private:
	EHANDLE	m_hFlameLeft;	// 0x1064
	EHANDLE	m_hFlameRight;	// 0x1068
	EHANDLE	m_hTriggerPush;	// 0x106c
	CAI_ChaseBehavior	m_ChaseBehavior;	// 0x1070
	CAI_TauntBehavior	m_TauntBehavior;	// 0x1084
	CAI_ActBusyBehavior	m_ActBusyBehavior;	// 0x1098
	CAI_AssaultBehavior	m_AssaultBehavior;	// 0x1110
	CBoneFollowerManager	m_BoneFollowerManager;	// 0x1144
	CParticleEmitterHelper	m_EyeParticle;	// 0x115c
	CDopplerEffectHelper	m_BreathSound;	// 0x1164
	COutputEvent	m_OnWishToDie;	// 0x1178
	// sizeof 4496 (0x1190)
};

class CTriggerGargantuaShake : public CBaseTrigger
{
public:
	DECLARE_CLASS( CTriggerGargantuaShake, CBaseTrigger );
	DECLARE_DATADESC();

	virtual void Spawn();
	void SanityCheckThink();
	void InputGargantua( inputdata_t &inputdata );
	void InputPush( inputdata_t &inputdata );

private:
	char	m_pad_lead[1172 - sizeof( CBaseTrigger )];
	EHANDLE	m_hGargantua;	// 0x494
	float	m_flPushTime;	// 0x498 (unsaved)
	// sizeof 1180 (0x49c)
};

void CNPC_Gargantua::Spawn()
{
	Precache();

	SetModel( "models/xenians/garg.mdl" );

	SetMoveType( MOVETYPE_STEP );
	SetNavType( NAV_GROUND );
	SetSolid( SOLID_VPHYSICS );
	AddSolidFlags( FSOLID_NOT_STANDABLE | FSOLID_FORCE_WORLD_ALIGNED );

	SetHullType( (Hull_t)11 );
	SetHullSizeNormal();

	CapabilitiesClear();
	CapabilitiesAdd( bits_CAP_MOVE_GROUND | bits_CAP_TURN_HEAD | bits_CAP_ANIMATEDFACE | bits_CAP_AIM_GUN );
	CapabilitiesAdd( bits_CAP_MOVE_SHOOT | bits_CAP_INNATE_RANGE_ATTACK1 | bits_CAP_INNATE_MELEE_ATTACK1 );

	CollisionProp()->SetSurroundingBoundsType( USE_HITBOXES );

	SetBloodColor( BLOOD_COLOR_YELLOW );
	m_iHealth = 1337;
	m_iMaxHealth = 1337;
	m_flFieldOfView = -0.4f;

	NPCInit();

	m_BreathSound.AttachTo( this, "eyes" );
	m_BreathSound.TurnOn();
	m_EyeParticle.AttachTo( this, "eyes" );
	m_EyeParticle.TurnOn();

	m_HackedGunPos = Vector( 0, 0, 48 );

	if ( !m_hTriggerPush )
	{
		g_EventQueue.AddEvent( this, "findtriggers", 1.0f, this, this );
	}
}

void CNPC_Gargantua::Precache()
{
	UTIL_PrecacheOther( "env_gargantua_flame" );
	PropBreakablePrecacheAll( MAKE_STRING( "models/xenians/garg.mdl" ) );

	PrecacheScriptSound( "npc_sounds_gargantua.AnnounceAttack" );
	PrecacheScriptSound( "npc_sounds_gargantua.Footstep" );
	PrecacheScriptSound( "npc_sounds_gargantua.Idle" );
	PrecacheScriptSound( "npc_sounds_gargantua.Alert" );
	PrecacheScriptSound( "npc_sounds_gargantua.Pain" );
	PrecacheScriptSound( "npc_sounds_gargantua.Die" );

	m_EyeParticle.Precache();
	m_BreathSound.Precache();

	BaseClass::Precache();
}

Class_T CNPC_Gargantua::Classify()
{
	return CLASS_ALIEN_MILITARY;
}

bool CNPC_Gargantua::PassesDamageFilter( CTakeDamageInfo const& a0 )
{
	return BaseClass::PassesDamageFilter( a0 );
}

void CNPC_Gargantua::TraceAttack( CTakeDamageInfo const& a0, Vector const& a1, trace_t * a2, CDmgAccumulator* a3 )
{
	BaseClass::TraceAttack( a0, a1, a2, a3 );
}

void CNPC_Gargantua::UpdateOnRemove()
{
	m_BoneFollowerManager.DestroyBoneFollowers();

	BaseClass::UpdateOnRemove();
}

bool CNPC_Gargantua::CreateVPhysics()
{
	if ( !m_BoneFollowerManager.GetNumBoneFollowers() )
	{
		const char *pszBoneNames[128];
		for ( int i = 0; i < GetModelPtr()->numbones(); i++ )
		{
			pszBoneNames[i] = GetModelPtr()->pBone( i )->pszName();
		}

		m_BoneFollowerManager.InitBoneFollowers( this, GetModelPtr()->numbones(), pszBoneNames );
	}

	return true;
}

float CNPC_Gargantua::GetIdealSpeed() const
{
	return BaseClass::GetIdealSpeed() * 0.925f;
}

void CNPC_Gargantua::HandleAnimEvent( animevent_t* a0 )
{
	BaseClass::HandleAnimEvent( a0 );
}

int CNPC_Gargantua::OnTakeDamage_Alive( const CTakeDamageInfo &inputInfo )
{
	CTakeDamageInfo info = inputInfo;

	if ( sk_gargantua_debug_allow_death.GetInt() == 2 )
		info.SetDamage( m_iHealth + 1 );

	if ( !sk_gargantua_debug_allow_death.GetBool() )
	{
		if ( ( info.GetDamageType() & ( DMG_CRUSH | DMG_BULLET | DMG_SLASH | DMG_CLUB ) ) || info.GetAttacker()->IsNPC() || info.GetAttacker()->IsPlayer() )
			info.SetDamage( 0 );
	}

	if ( ( info.GetDamageType() & DMG_BLAST ) && CanFlinch() )
	{
		Activity flinchActivity = GetFlinchActivity( false, true );
		if ( HaveSequenceForActivity( flinchActivity ) )
		{
			PainSound( inputInfo );
			RestartGesture( flinchActivity );
			m_flNextFlinchTime = gpGlobals->curtime + RandomFloat( 2.5, 4.5 );
		}
	}

	if ( !sk_gargantua_debug_allow_death.GetBool() && info.GetDamage() != 0 && m_iHealth - info.GetDamage() <= 0 )
	{
		m_OnWishToDie.FireOutput( info.GetAttacker(), this );
		m_iHealth = 1;
		info.SetDamage( 0 );
	}

	return BaseClass::OnTakeDamage_Alive( info );
}

bool CNPC_Gargantua::ShouldGib( CTakeDamageInfo const& a0 )
{
	return true;
}

void CNPC_Gargantua::RunAI()
{
	m_BoneFollowerManager.UpdateBoneFollowers( this );
	BaseClass::RunAI();
}

void CNPC_Gargantua::OnScheduleChange()
{
	if ( m_hFlameLeft )
	{
		variant_t value;
		value.SetFloat( 0.05f );
		m_hFlameLeft->AcceptInput( "SetLife", this, this, value, 0 );
	}

	if ( m_hFlameRight )
	{
		variant_t value;
		value.SetFloat( 0.05f );
		m_hFlameRight->AcceptInput( "SetLife", this, this, value, 0 );
	}

	BaseClass::OnScheduleChange();
}

int CNPC_Gargantua::SelectSchedule()
{
	if ( BehaviorSelectSchedule() )
		return BaseClass::SelectSchedule();

	return BaseClass::SelectSchedule();
}

int CNPC_Gargantua::SelectFailSchedule( int a0, int a1, int a2 )
{
	if ( a2 == FAIL_NO_ROUTE || a0 == SCHED_CHASE_ENEMY )
		return SCHED_ESTABLISH_LINE_OF_FIRE;

	if ( a0 == SCHED_ESTABLISH_LINE_OF_FIRE )
	{
		CBaseEntity *pEnemy = GetEnemy();
		if ( pEnemy )
		{
			RememberUnreachable( pEnemy );
		}

		if ( BehaviorSelectSchedule() )
			return BaseClass::SelectSchedule();
	}

	return BaseClass::SelectFailSchedule( a0, a1, a2 );
}

int CNPC_Gargantua::TranslateSchedule( int a0 )
{
	if ( a0 == SCHED_ALERT_FACE || a0 == SCHED_ALERT_STAND )
		return SCHED_GARGANTUA_PATROL;

	return BaseClass::TranslateSchedule( a0 );
}

void CNPC_Gargantua::BuildScheduleTestBits()
{
	if ( IsCurSchedule( SCHED_GARGANTUA_PATROL ) && GetEnemy() && IsUnreachable( GetEnemy() ) )
	{
		SetCustomInterruptCondition( COND_SEE_ENEMY );
	}

	BaseClass::BuildScheduleTestBits();
}

bool CNPC_Gargantua::CanFlinch()
{
	return gpGlobals->curtime > m_flNextFlinchTime;
}

void CNPC_Gargantua::DeathSound( CTakeDamageInfo const& a0 )
{
	EmitSound( "npc_sounds_gargantua.Die" );
}

void CNPC_Gargantua::AlertSound()
{
	BaseClass::AlertSound();
}

void CNPC_Gargantua::IdleSound()
{
	EmitSound( "npc_sounds_gargantua.Idle" );
}

void CNPC_Gargantua::PainSound( CTakeDamageInfo const& a0 )
{
	EmitSound( "npc_sounds_gargantua.Pain" );
}

bool CNPC_Gargantua::ShouldPlayIdleSound()
{
	if ( HasSpawnFlags( SF_NPC_GAG ) )
		return false;

	return RandomInt( 0, 99 ) == 0;
}

float CNPC_Gargantua::MaxYawSpeed()
{
	return 15.0f;
}

float CNPC_Gargantua::StepHeight() const
{
	return BaseClass::StepHeight();
}

Vector CNPC_Gargantua::FacingPosition()
{
	return WorldSpaceCenter();
}

int CNPC_Gargantua::RangeAttack1Conditions( float a0, float a1 )
{
	if ( a1 < InnateRange1MinRange() )
		return COND_TOO_CLOSE_TO_ATTACK;

	if ( a1 > InnateRange1MaxRange() )
		return COND_TOO_FAR_TO_ATTACK;

	if ( a0 < 0.5 )
		return COND_NOT_FACING_ATTACK;

	return COND_CAN_RANGE_ATTACK1;
}

int CNPC_Gargantua::MeleeAttack1Conditions( float a0, float a1 )
{
	if ( a1 > 150.0f )
		return COND_TOO_FAR_TO_ATTACK;

	if ( a0 < 0.5f )
		return COND_NOT_FACING_ATTACK;

	return COND_CAN_MELEE_ATTACK1;
}

float CNPC_Gargantua::InnateRange1MinRange()
{
	return 150.0f;
}

float CNPC_Gargantua::InnateRange1MaxRange()
{
	return sk_gargantua_flame_length.GetFloat();
}

bool CNPC_Gargantua::ShouldProbeCollideAgainstEntity( CBaseEntity *pEntity )
{
	if ( ( pEntity->GetMoveType() == MOVETYPE_VPHYSICS || pEntity->IsNPC() ) && !pEntity->IsPlayer() && pEntity->m_takedamage == DAMAGE_YES )
	{
		float flCrushDistance = sk_gargantua_crush_distance.GetFloat();
		if ( ( pEntity->GetAbsOrigin() - GetAbsOrigin() ).LengthSqr() > flCrushDistance * flCrushDistance )
			return false;

		Vector vecDir = pEntity->GetAbsOrigin() - GetAbsOrigin();
		VectorNormalize( vecDir );

		Vector vecForward, vecRight, vecUp;
		AngleVectors( GetAbsAngles(), &vecForward, &vecRight, &vecUp );

		Vector vecPush;
		float flDot = DotProduct( vecDir, vecRight );
		if ( fabs( flDot ) <= 0.15f )
			vecPush = ( RandomInt( 0, 1 ) == 0 ) ? vecRight : -vecRight;
		else if ( flDot < 0 )
			vecPush = vecRight;
		else
			vecPush = -vecRight;

		CTakeDamageInfo info( this, this, vecPush, pEntity->GetAbsOrigin(), pEntity->m_iHealth, DMG_CRUSH | DMG_ALWAYSGIB );
		CalculateExplosiveDamageForce( &info, vecPush, pEntity->GetAbsOrigin() );
		pEntity->TakeDamage( info );
		return false;
	}

	return BaseClass::ShouldProbeCollideAgainstEntity( pEntity );
}

CBaseEntity *CNPC_Gargantua::CreateFlameEntity( const char *pszAttachment )
{
	int iAttachment = LookupAttachment( pszAttachment );

	Vector vecOrigin;
	QAngle angAngles;
	GetAttachment( iAttachment, vecOrigin, angAngles );

	CBaseEntity *pFlame = CBaseEntity::CreateNoSpawn( "env_gargantua_flame", vecOrigin, angAngles, this );
	if ( pFlame )
	{
		pFlame->SetParent( this, iAttachment );
		pFlame->Spawn();
		pFlame->SetLocalOrigin( vec3_origin );
		pFlame->SetLocalAngles( vec3_angle );

		for ( int i = 0; i < m_BoneFollowerManager.GetNumBoneFollowers(); i++ )
		{
			PhysDisableEntityCollisions( m_BoneFollowerManager.GetBoneFollower( i )->hFollower, pFlame );
		}
	}

	return pFlame;
}

bool CNPC_Gargantua::CreateBehaviors()
{
	AddBehavior( &m_ChaseBehavior );
	AddBehavior( &m_TauntBehavior );
	AddBehavior( &m_ActBusyBehavior );
	AddBehavior( &m_AssaultBehavior );

	return BaseClass::CreateBehaviors();
}

void CNPC_Gargantua::InputChasePlayer( inputdata_t &inputdata )
{
	SetTarget( AI_GetSinglePlayer() );
	m_ChaseBehavior.SetActive( true );
}

void CNPC_Gargantua::InputEndChase( inputdata_t &inputdata )
{
	SetTarget( NULL );
	m_ChaseBehavior.SetActive( false );
}

void CNPC_Gargantua::InputFindTriggers( inputdata_t &inputdata )
{
	m_hTriggerPush = gEntList.FindEntityByClassname( NULL, "trigger_gargantua_shake" );

	if ( m_hTriggerPush )
	{
		variant_t emptyVariant;
		m_hTriggerPush->AcceptInput( "SetGargantua", this, this, emptyVariant, 0 );
	}
}

void CNPC_Gargantua::InputGargantuaExplode( inputdata_t &inputdata )
{
	CTakeDamageInfo info( this, this, Vector( 0, 0, 100 ), GetAbsOrigin(), GetHealth() + 1337, DMG_BLAST | DMG_ALWAYSGIB );

	Event_Killed( info );

	if ( !Event_Gibbed( info ) )
	{
		Event_Dying();
	}
}

void CNPC_Gargantua::InputAssault( inputdata_t &inputdata )
{
	m_AssaultBehavior.SetParameters( AllocPooledString( inputdata.value.String() ), CUE_DONT_WAIT, RALLY_POINT_SELECT_DEFAULT );
}

void CTriggerGargantuaShake::Spawn()
{
	BaseClass::Spawn();
	InitTrigger();
}

void CTriggerGargantuaShake::SanityCheckThink()
{
}

void CTriggerGargantuaShake::InputGargantua( inputdata_t &inputdata )
{
	SetThink( &CTriggerGargantuaShake::SanityCheckThink );
	m_hGargantua = inputdata.pActivator;
	SetNextThink( gpGlobals->curtime );
}

void CTriggerGargantuaShake::InputPush( inputdata_t &inputdata )
{
	m_flPushTime = gpGlobals->curtime + inputdata.value.Float();
}

AI_BEGIN_CUSTOM_NPC( npc_cnpc_gargantua, CNPC_Gargantua )

	DECLARE_ANIMEVENT( AE_GARG_PUSH_TRIGGER )
	DECLARE_ANIMEVENT( AE_SCREEN_SHAKE )
	DECLARE_ANIMEVENT( AE_GARG_FLAME_LEFT )
	DECLARE_ANIMEVENT( AE_GARG_FLAME_RIGHT )
	DECLARE_ANIMEVENT( AE_GARG_SCREENSHAKE )
	DECLARE_ANIMEVENT( AE_GARG_REMOVE )
	DECLARE_ANIMEVENT( AE_MELEE_ATTACK_LEFT )
	DECLARE_ANIMEVENT( AE_MELEE_ATTACK_RIGHT )

	DECLARE_ACTIVITY( ACT_ROAR )

	DEFINE_SCHEDULE
	(
		SCHED_GARGANTUA_ROAR,

		"	Tasks"
		"		TASK_STOP_MOVING	0"
		"		TASK_WAIT			0.5"
		"		TASK_PLAY_SEQUENCE	ACTIVITY:ACT_ROAR"
	)

	DEFINE_SCHEDULE
	(
		SCHED_GARGANTUA_PATROL,

		"	Tasks"
		"		TASK_STOP_MOVING				0"
		"		TASK_WAIT						0.5"
		"		TASK_WANDER						720432"
		"		TASK_FACE_PATH					0"
		"		TASK_WALK_PATH					0"
		"		TASK_WAIT_FOR_MOVEMENT			0"
		"		TASK_STOP_MOVING				0"
		"		TASK_FACE_REASONABLE			0"
		"		TASK_WAIT_RANDOM				1.5"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_LIGHT_DAMAGE"
		"		COND_HEAVY_DAMAGE"
		"		COND_HEAR_BULLET_IMPACT"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_CAN_RANGE_ATTACK2"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_CAN_MELEE_ATTACK2"
	)

AI_END_CUSTOM_NPC()

// Generated by devtools/bytematch/bms/datatables/cppgen.py from server_srv.so.
// Items are in retail construction order.

IMPLEMENT_SERVERCLASS_ST( CNPC_Gargantua, DT_NPC_Gargantua )
END_SEND_TABLE()

BEGIN_DATADESC( CNPC_Gargantua )	// base CAI_BaseActor
	DEFINE_EMBEDDED( m_BoneFollowerManager ),	// +0x1144 td=CBoneFollowerManager
	DEFINE_EMBEDDED( m_EyeParticle ),	// +0x115c td=CParticleEmitterHelper
	DEFINE_EMBEDDED( m_BreathSound ),	// +0x1164 td=CDopplerEffectHelper
	DEFINE_FIELD( m_hTriggerPush, FIELD_EHANDLE ),	// +0x106c
	DEFINE_INPUTFUNC( FIELD_VOID, "chaseplayer", InputChasePlayer ),
	DEFINE_INPUTFUNC( FIELD_VOID, "chaseend", InputEndChase ),
	DEFINE_INPUTFUNC( FIELD_VOID, "findtriggers", InputFindTriggers ),
	DEFINE_INPUTFUNC( FIELD_VOID, "GargantuaExplode", InputGargantuaExplode ),
	DEFINE_INPUTFUNC( FIELD_STRING, "Assault", InputAssault ),
	DEFINE_OUTPUT( m_OnWishToDie, "OnWishToDie" ),	// +0x1178
END_DATADESC()

BEGIN_DATADESC( CTriggerGargantuaShake )	// base CBaseTrigger
	DEFINE_FIELD( m_hGargantua, FIELD_EHANDLE ),	// +0x494
	DEFINE_FUNCTION( SanityCheckThink ),
	DEFINE_INPUTFUNC( FIELD_VOID, "SetGargantua", InputGargantua ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "Push", InputPush ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_gargantua, CNPC_Gargantua );	// sizeof 4496

LINK_ENTITY_TO_CLASS( trigger_gargantua_shake, CTriggerGargantuaShake );	// sizeof 1180


