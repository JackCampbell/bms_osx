//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "eventqueue.h"
#include "dopplereffecthelper.h"
#include "particleemitterhelper.h"
#include "particle_parse.h"
#include "props.h"
#include "ai_baseactor.h"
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
	void InputChasePlayer( inputdata_t &inputdata );
	void InputEndChase( inputdata_t &inputdata );
	void InputFindTriggers( inputdata_t &inputdata );
	void InputGargantuaExplode( inputdata_t &inputdata );
	void InputAssault( inputdata_t &inputdata );

	DEFINE_CUSTOM_AI;

private:
	char	m_pad_lead[4204 - sizeof( CAI_BaseActor ) - 1];
	EHANDLE	m_hTriggerPush;	// 0x106c
	char	m_pad_1070[212];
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
	BaseClass::UpdateOnRemove();
}

bool CNPC_Gargantua::CreateVPhysics()
{
	return BaseClass::CreateVPhysics();
}

float CNPC_Gargantua::GetIdealSpeed() const
{
	return BaseClass::GetIdealSpeed() * 0.925f;
}

void CNPC_Gargantua::HandleAnimEvent( animevent_t* a0 )
{
	BaseClass::HandleAnimEvent( a0 );
}

int CNPC_Gargantua::OnTakeDamage_Alive( CTakeDamageInfo const& a0 )
{
	return BaseClass::OnTakeDamage_Alive( a0 );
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
	BaseClass::OnScheduleChange();
}

int CNPC_Gargantua::SelectSchedule()
{
	return BaseClass::SelectSchedule();
}

int CNPC_Gargantua::SelectFailSchedule( int a0, int a1, int a2 )
{
	return BaseClass::SelectFailSchedule( a0, a1, a2 );
}

int CNPC_Gargantua::TranslateSchedule( int a0 )
{
	return BaseClass::TranslateSchedule( a0 );
}

void CNPC_Gargantua::BuildScheduleTestBits()
{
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
	return BaseClass::RangeAttack1Conditions( a0, a1 );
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

bool CNPC_Gargantua::ShouldProbeCollideAgainstEntity( CBaseEntity* a0 )
{
	return BaseClass::ShouldProbeCollideAgainstEntity( a0 );
}

bool CNPC_Gargantua::CreateBehaviors()
{
	return BaseClass::CreateBehaviors();
}

void CNPC_Gargantua::InputChasePlayer( inputdata_t &inputdata )
{
}

void CNPC_Gargantua::InputEndChase( inputdata_t &inputdata )
{
}

void CNPC_Gargantua::InputFindTriggers( inputdata_t &inputdata )
{
}

void CNPC_Gargantua::InputGargantuaExplode( inputdata_t &inputdata )
{
}

void CNPC_Gargantua::InputAssault( inputdata_t &inputdata )
{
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
}

void CTriggerGargantuaShake::InputPush( inputdata_t &inputdata )
{
	m_flPushTime = gpGlobals->curtime + inputdata.value.Float();
}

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

AI_BEGIN_CUSTOM_NPC( npc_cnpc_gargantua, CNPC_Gargantua )
AI_END_CUSTOM_NPC()

