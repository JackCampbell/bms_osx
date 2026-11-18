//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "particle_parse.h"
#include "ai_behavior.h"
#include "ai_basenpc.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_houndeye_health( "sk_houndeye_health", "0", 0 );
ConVar sk_houndeye_health_knockback( "sk_houndeye_health_knockback", "0", 0 );
ConVar sk_houndeye_blast_damage( "sk_houndeye_blast_dmg", "0", 0 );
ConVar sk_houndeye_knockback_blast_damage( "sk_houndeye_knockback_blast_damage", "0", 0 );
ConVar sk_houndeye_blast_force( "sk_houndeye_blast_force", "0", 0 );
ConVar sk_houndeye_blast_force_knockback_variant( "sk_houndeye_blast_force_knockback_variant", "2200", 0 );
ConVar sk_houndeye_blast_punch_angle( "sk_houndeye_punch_angle", "0", 0 );
ConVar sk_houndeye_blast_punch_angle_knockback_variant( "sk_houndeye_punch_angle_knockback_variant", "35", 0 );
ConVar sk_houndeye_blast_radius( "sk_houndeye_blast_radius", "0", 0 );
ConVar sk_houndeye_blast_delay( "sk_houndeye_blast_delay", "4", 0 );
ConVar sk_houndeye_bullet_dmg_scale( "sk_houndeye_bullet_dmg_scale", "0", 0 );
ConVar sk_houndeye_357_dmg_scale( "sk_houndeye_357_dmg_scale", "0", 0 );
ConVar sk_houndeye_buckshot_dmg_scale( "sk_houndeye_buckshot_dmg_scale", "0", 0 );
ConVar sk_houndeye_blunt_dmg_scale( "sk_houndeye_blunt_dmg_scale", "0", 0 );
ConVar sk_houndeye_suicide_radius( "sk_houndeye_suicide_radius", "150", 0 );
ConVar sk_houndeye_suicide_dmg( "sk_houndeye_suicide_dmg", "50", 0 );
ConVar bm_sv_houndeye_tinnitus( "sv_houndeye_tinnitus", "0", FCVAR_ARCHIVE );
#include "props.h"
#include "world.h"
#include "hl2_shareddefs.h"

#define HOUNDEYE_SUICIDE	1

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

	DEFINE_CUSTOM_AI;

private:
	char	m_pad_lead[3780 - sizeof( CAI_BehaviorHost<CAI_BaseNPC> ) - 1];
	EHANDLE	m_hBlocker;	// 0xec4
	int	m_eHoundeyeType;	// 0xec8
	float	m_flNextIdleSound;	// 0xecc
	bool	m_bEnableMemoryUpdateEveryFrame;	// 0xed0
	char	m_pad_ed1[3];
	float	m_fLastBlastAttack;	// 0xed4
	// sizeof 3800 (0xed8)
};

void CNPC_Houndeye::Spawn()
{
	BaseClass::Spawn();
}

void CNPC_Houndeye::Precache()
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

Class_T CNPC_Houndeye::Classify()
{
	return CLASS_HOUNDEYE;
}

void CNPC_Houndeye::Event_Killed( CTakeDamageInfo const& a0 )
{
	BaseClass::Event_Killed( a0 );
}

void CNPC_Houndeye::StartTouch( CBaseEntity* a0 )
{
	BaseClass::StartTouch( a0 );

	if ( m_eHoundeyeType == HOUNDEYE_SUICIDE && IRelationType( a0 ) == D_HT )
	{
		CTakeDamageInfo info( GetWorldEntity(), GetWorldEntity(), Vector( 0, 0, 1024 ), GetAbsOrigin(), 8192.0f, DMG_ALWAYSGIB | DMG_SONIC | DMG_SHOCK | DMG_BLAST );
		TakeDamage( info );
	}
}

void CNPC_Houndeye::HandleAnimEvent( animevent_t* a0 )
{
	BaseClass::HandleAnimEvent( a0 );
}

int CNPC_Houndeye::OnTakeDamage_Alive( CTakeDamageInfo const& a0 )
{
	return BaseClass::OnTakeDamage_Alive( a0 );
}

bool CNPC_Houndeye::ShouldGib( CTakeDamageInfo const& a0 )
{
	if ( m_eHoundeyeType == HOUNDEYE_SUICIDE )
		return true;

	return CBaseCombatCharacter::ShouldGib( a0 );
}

bool CNPC_Houndeye::BecomeRagdoll( CTakeDamageInfo const& a0, Vector const& a1 )
{
	if ( m_eHoundeyeType == HOUNDEYE_SUICIDE )
	{
		RemoveDeferred();
		return false;
	}

	return BaseClass::BecomeRagdoll( a0, a1 );
}

void CNPC_Houndeye::NPCThink()
{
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

int CNPC_Houndeye::SelectSchedule()
{
	return BaseClass::SelectSchedule();
}

int CNPC_Houndeye::SelectFailSchedule( int a0, int a1, int a2 )
{
	return BaseClass::SelectFailSchedule( a0, a1, a2 );
}

void CNPC_Houndeye::StartTask( Task_t const* a0 )
{
	BaseClass::StartTask( a0 );
}

void CNPC_Houndeye::BuildScheduleTestBits()
{
	if ( IsCurSchedule( SCHED_RANGE_ATTACK1 ) )
	{
		ClearCustomInterruptConditions();
	}

	BaseClass::BuildScheduleTestBits();
}

bool CNPC_Houndeye::OnBehaviorChangeStatus( CAI_BehaviorBase* a0, bool a1 )
{
	return BaseClass::OnBehaviorChangeStatus( a0, a1 );
}

void CNPC_Houndeye::DeathSound( CTakeDamageInfo const& a0 )
{
	EmitSound( "npc_houndeye.Die" );
}

void CNPC_Houndeye::AlertSound()
{
	EmitSound( "npc_houndeye.Alert" );
}

void CNPC_Houndeye::IdleSound()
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

void CNPC_Houndeye::PainSound( CTakeDamageInfo const& a0 )
{
	EmitSound( "npc_houndeye.Pain" );
}

bool CNPC_Houndeye::ShouldPlayIdleSound()
{
	if ( HasSpawnFlags( SF_NPC_GAG ) )
		return false;

	if ( m_flNextIdleSound > gpGlobals->curtime )
		return false;

	return random->RandomInt( 0, 20 ) == 0;
}

bool CNPC_Houndeye::OnObstructionPreSteer( AILocalMoveGoal_t* a0, float a1, AIMoveResult_t* a2 )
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

int CNPC_Houndeye::RangeAttack1Conditions( float a0, float a1 )
{
	if ( m_fLastBlastAttack + sk_houndeye_blast_delay.GetFloat() > gpGlobals->curtime )
		return COND_NONE;

	if ( !GetEnemy() )
		return COND_NONE;

	if ( a1 > InnateRange1MaxRange() )
		return COND_TOO_FAR_TO_ATTACK;

	float flMinDot = ( m_eHoundeyeType == HOUNDEYE_SUICIDE ) ? 0.0f : m_flFieldOfView;
	if ( a0 < flMinDot )
		return COND_NOT_FACING_ATTACK;

	return COND_CAN_RANGE_ATTACK1;
}

float CNPC_Houndeye::InnateRange1MaxRange()
{
	if ( m_eHoundeyeType == HOUNDEYE_SUICIDE )
		return 50.0f;

	return sk_houndeye_blast_radius.GetFloat();
}

bool CNPC_Houndeye::UseAttackSquadSlots()
{
	return true;
}

bool CNPC_Houndeye::CreateBehaviors()
{
	return BaseClass::CreateBehaviors();
}

bool CNPC_Houndeye::OnInsufficientStopDist( AILocalMoveGoal_t* a0, float a1, AIMoveResult_t* a2 )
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

void CNPC_Houndeye::InputAssault( inputdata_t &inputdata )
{
}

void CNPC_Houndeye::InputEnableMemUpdatePerFrame( inputdata_t &inputdata )
{
	m_bEnableMemoryUpdateEveryFrame = true;
}

void CNPC_Houndeye::InputDisableMemUpdatePerFrame( inputdata_t &inputdata )
{
	m_bEnableMemoryUpdateEveryFrame = false;
}

// Generated by devtools/bytematch/bms/datatables/cppgen.py from server_srv.so.
// Items are in retail construction order.

BEGIN_DATADESC( CNPC_Houndeye )	// base CAI_BaseNPC
	DEFINE_FIELD( m_flNextIdleSound, FIELD_TIME ),	// +0xecc
	DEFINE_FIELD( m_fLastBlastAttack, FIELD_TIME ),	// +0xed4
	DEFINE_FIELD( m_hBlocker, FIELD_EHANDLE ),	// +0xec4
	DEFINE_FIELD( m_eHoundeyeType, FIELD_INTEGER ),	// +0xec8
	DEFINE_KEYFIELD( m_bEnableMemoryUpdateEveryFrame, FIELD_BOOLEAN, "m_bEnableMemoryUpdateEveryFrame" ),	// +0xed0
	DEFINE_INPUTFUNC( FIELD_STRING, "Assault", InputAssault ),
	DEFINE_INPUTFUNC( FIELD_VOID, "InputEnableMemUpdatePerFrame", InputEnableMemUpdatePerFrame ),
	DEFINE_INPUTFUNC( FIELD_VOID, "InputDisableMemUpdatePerFrame", InputDisableMemUpdatePerFrame ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_houndeye, CNPC_Houndeye );	// sizeof 3800

LINK_ENTITY_TO_CLASS( npc_houndeye_suicide, CNPC_Houndeye );	// sizeof 3800

LINK_ENTITY_TO_CLASS( npc_houndeye_knockback, CNPC_Houndeye );	// sizeof 3800

AI_BEGIN_CUSTOM_NPC( npc_cnpc_houndeye, CNPC_Houndeye )
AI_END_CUSTOM_NPC()

