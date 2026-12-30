//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Xen hacker tree. Swipes at enemies in reach, retracts when hurt.
//
//=============================================================================//

#include "cbase.h"
#include "ai_default.h"
#include "ai_task.h"
#include "ai_schedule.h"
#include "ai_basenpc.h"
#include "npcevent.h"
#include "activitylist.h"
#include "eventlist.h"
#include "studio.h"
#include "bone_setup.h"
#include "physics_bone_follower.h"
#include "props.h"
#include "vstdlib/random.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Hits enemies in front of it within 256 units for 25 damage. It is deaf and doesn't move.
// When its health runs out it pulls in and stays that way for good. Only a pure blast, a strong tau shot or the
// gluon gun really destroys it (Event_Killed).

#ifdef _MSC_VER
const char *XENTREE_MODEL = "models/props_xen/foliage/hacker_tree.mdl";
#else
#define XENTREE_MODEL	"models/props_xen/foliage/hacker_tree.mdl"
#endif

extern ConVar sk_weapon_tau_beam_charged_dmg;

ConVar sk_xen_tree_damage( "sk_xen_tree_damage", "20", FCVAR_REPLICATED );	// 25 shipped (skill.cfg)
ConVar sk_xen_tree_detect_rad( "sk_xen_tree_detect_rad", "400", FCVAR_REPLICATED );
ConVar sk_xen_tree_attack_rad( "sk_xen_tree_attack_rad", "128", FCVAR_REPLICATED );	// 256 shipped
ConVar sk_xen_tree_attack_delay( "sk_xen_tree_attack_delay", "0.5", FCVAR_REPLICATED );	// Seconds, at least, between swings
ConVar sk_xen_tree_sleep_time( "sk_xen_tree_sleep_time", "10.0", FCVAR_REPLICATED );	// No effect, see TASK_HACKTREE_WAIT_RETRACT
ConVar sk_xen_tree_hp( "sk_xen_tree_hp", "25", FCVAR_REPLICATED );

Activity ACT_HACKER_IDLE_1;
Activity ACT_HACKER_IDLE_2;
Activity ACT_HACKER_IDLE_3;
Activity ACT_HACKER_MELEE_1;
Activity ACT_HACKER_MELEE_2;
Activity ACT_HACKER_MELEE_3;
Activity ACT_HACKER_FLINCH_1;
Activity ACT_HACKER_FLINCH_2;
Activity ACT_HACKER_FLINCH_3;
Activity ACT_HACKER_IDLE_TO_RETRACT_1;
Activity ACT_HACKER_IDLE_TO_RETRACT_2;
Activity ACT_HACKER_IDLE_TO_RETRACT_3;
Activity ACT_HACKER_RETRACT_TO_IDLE_1;
Activity ACT_HACKER_RETRACT_TO_IDLE_2;
Activity ACT_HACKER_RETRACT_TO_IDLE_3;
Activity ACT_HACKER_RETRACT_IDLE_1;
Activity ACT_HACKER_RETRACT_IDLE_2;
Activity ACT_HACKER_RETRACT_IDLE_3;
Activity ACT_HACKER_ANNOYED_1;
Activity ACT_HACKER_ANNOYED_2;
Activity ACT_HACKER_ANNOYED_3;
Activity ACT_HACKER_DEATH_1;
Activity ACT_HACKER_DEATH_2;
Activity ACT_HACKER_DEATH_3;

int AE_HACKER_MELEE;
int AE_HACKER_FLINCH_OVER;

enum
{
	TASK_HACKTREE_PLAY_IDLE = LAST_SHARED_TASK,
	TASK_HACKTREE_PLAY_ATTACK,
	TASK_HACKTREE_PLAY_FLINCH,
	TASK_HACKTREE_PLAY_IDLE_TO_RETRACT,
	TASK_HACKTREE_PLAY_RETRACT_TO_IDLE,
	TASK_HACKTREE_PLAY_RETRACT,
	TASK_HACKTREE_PLAY_ANNOYED,
	TASK_HACKTREE_WAIT_RETRACT,							// In no schedule, so a retracted tree never comes back out
	TASK_HACKTREE_COME_OUT_OF_RETRACT,
};

enum
{
	COND_HACKTREE_RETRACT_STATE = LAST_SHARED_CONDITION,
};

enum
{
	SCHED_HACKTREE_IDLE = LAST_SHARED_SCHEDULE,
	SCHED_HACKTREE_ATTACK,
	SCHED_HACKTREE_FLINCH,
	SCHED_HACKTREE_IDLE_TO_RETRACT,
	SCHED_HACKTREE_RETRACT_TO_IDLE,
	SCHED_HACKTREE_RETRACT,
	SCHED_HACKTREE_ANNOYED,
};

enum
{
	HACKTREE_STATE_IDLE = 0,
	HACKTREE_STATE_RETRACTING,
	HACKTREE_STATE_RETRACTED,
	HACKTREE_STATE_COMING_OUT,
};

#define HACKTREE_ACTIVITY( name ) \
	Activity Get##name##Activity( void ) \
	{ \
		switch ( m_iActivityVariation ) \
		{ \
		case 0:	return ACT_HACKER_##name##_1; \
		case 1:	return ACT_HACKER_##name##_2; \
		case 2:	return ACT_HACKER_##name##_3; \
		} \
		return ACT_HACKER_##name##_1; \
	}

//=============================================================================
class CNPCXenTree final : public CAI_BaseNPC
{
	DECLARE_CLASS( CNPCXenTree, CAI_BaseNPC );
	DECLARE_DATADESC();
	DEFINE_CUSTOM_AI;

public:
	CNPCXenTree() :
		m_iActivityVariation( RandomInt( 0, 2 ) ),
		m_bGib( false )
	{
		m_flAttackYaw = 0;
	}

	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual void	Think( void );
#ifndef _MSC_VER
	inline
#endif
	bool			IsAimedAtTarget( void );
#ifndef _MSC_VER
	inline
#endif
	void			UpdateAimPose( void );
	virtual Class_T	Classify( void );
	virtual void	Event_Killed( const CTakeDamageInfo &info );
	virtual void	UpdateOnRemove( void );
	virtual bool	CreateVPhysics( void );
	virtual bool	CanBecomeRagdoll( void );
	virtual void	HandleAnimEvent( animevent_t *pEvent );
	virtual void	PopulatePoseParameters( void );
	virtual int		OnTakeDamage_Alive( const CTakeDamageInfo &info );
	virtual Activity GetDeathActivity( void );
	virtual bool	ShouldGib( const CTakeDamageInfo &info );
	virtual void	RunAI( void );
	virtual void	GatherConditions( void );
	virtual int		SelectSchedule( void );
	virtual void	StartTask( const Task_t *pTask );
	virtual void	RunTask( const Task_t *pTask );
	virtual bool	QueryHearSound( CSound *pSound );
	virtual int		MeleeAttack1Conditions( float flDot, float flDist );

private:
	HACKTREE_ACTIVITY( IDLE )
	HACKTREE_ACTIVITY( MELEE )
	HACKTREE_ACTIVITY( FLINCH )
	HACKTREE_ACTIVITY( IDLE_TO_RETRACT )
	HACKTREE_ACTIVITY( RETRACT_TO_IDLE )
	HACKTREE_ACTIVITY( RETRACT_IDLE )
	HACKTREE_ACTIVITY( ANNOYED )

	// 0 to 2, random per tree: picks one of three animation sets
	int				m_iActivityVariation;
	int				m_iPoseAim;
	float			m_flWakeTime;
	bool			m_bGib;
	int				m_iRetractState;
	float			m_flAttackYaw;
	CBoneFollowerManager m_BoneFollowerManager;
};

#line 179

BEGIN_DATADESC( CNPCXenTree )
	DEFINE_EMBEDDED( m_BoneFollowerManager ),
END_DATADESC()

//-----------------------------------------------------------------------------
void CNPCXenTree::Precache( void )
{
	PropBreakablePrecacheAll( MAKE_STRING( XENTREE_MODEL ) );
	PrecacheModel( XENTREE_MODEL );

	BaseClass::Precache();
}

//-----------------------------------------------------------------------------
void CNPCXenTree::Spawn( void )
{
	PropBreakablePrecacheAll( MAKE_STRING( XENTREE_MODEL ) );
	PrecacheModel( XENTREE_MODEL );
	BaseClass::Precache();

	SetDistLook( sk_xen_tree_detect_rad.GetFloat() );
	m_flFieldOfView = -1.0f;

	BaseClass::Spawn();

#ifdef _MSC_VER
	BaseClass::SetModel( XENTREE_MODEL );
#else
	SetModel( XENTREE_MODEL );
#endif

	CapabilitiesClear();
	ClearAllSchedules();
	CapabilitiesAdd( bits_CAP_INNATE_MELEE_ATTACK1 );

	SetHealth( sk_xen_tree_hp.GetFloat() );
	// No effect, NPCInit below turns damage on again
	m_takedamage = DAMAGE_NO;

#ifdef _MSC_VER
	BaseClass::NPCInit();
#else
	NPCInit();
#endif

	SetHullSizeNormal();
	SetSize( Vector( -32, -32, -128 ), Vector( 32, 32, 128 ) );

	CollisionProp()->SetSolid( SOLID_VPHYSICS );
	SetBoneCacheFlags( BCF_NO_ANIMATION_SKIP );
	AddSolidFlags( FSOLID_NOT_STANDABLE | FSOLID_CUSTOMRAYTEST | FSOLID_CUSTOMBOXTEST );
	SetMoveType( MOVETYPE_NONE );
	SetCollisionGroup( COLLISION_GROUP_NONE );
	SetBloodColor( BLOOD_COLOR_YELLOW );
	SetEffects( EF_NOSHADOW );

#ifdef _MSC_VER
	BaseClass::SetActivity( GetIDLEActivity() );
#else
	SetActivity( GetIDLEActivity() );
#endif

	SetNextAttack( gpGlobals->curtime );
	m_flWakeTime = 0;
#ifdef _MSC_VER
	BaseClass::ClearCondition( COND_HACKTREE_RETRACT_STATE );
#else
	ClearCondition( COND_HACKTREE_RETRACT_STATE );
#endif
	m_iRetractState = HACKTREE_STATE_IDLE;
}

//-----------------------------------------------------------------------------
bool CNPCXenTree::CreateVPhysics( void )
{
	if ( !m_BoneFollowerManager.GetNumBoneFollowers() )
	{
		const char *pBoneNames[MAXSTUDIOBONES];

		int i;
		for ( i = 0; i < GetModelPtr()->numbones(); i++ )
		{
			pBoneNames[i] = GetModelPtr()->pBone( i )->pszName();
		}

		m_BoneFollowerManager.InitBoneFollowers( this, GetModelPtr()->numbones(), pBoneNames );
	}

	return true;
}

//-----------------------------------------------------------------------------
void CNPCXenTree::UpdateOnRemove( void )
{
	m_BoneFollowerManager.DestroyBoneFollowers();

	BaseClass::UpdateOnRemove();
}

//-----------------------------------------------------------------------------
void CNPCXenTree::RunAI( void )
{
	m_BoneFollowerManager.UpdateBoneFollowers( this );

	BaseClass::RunAI();
}

//-----------------------------------------------------------------------------
void CNPCXenTree::PopulatePoseParameters( void )
{
	m_iPoseAim = LookupPoseParameter( GetModelPtr(), "hackertree_aim" );

	BaseClass::PopulatePoseParameters();
}

//-----------------------------------------------------------------------------
bool CNPCXenTree::IsAimedAtTarget( void )
{
	float flCur = GetPoseParameter( m_iPoseAim );
	float flPose = Studio_GetPoseParameter( GetModelPtr(), m_iPoseAim, flCur );
	// Compares the pose parameter's index instead of m_flAttackYaw, so the test means nothing
	if ( fabs( m_iPoseAim - flPose ) <= 0.006f )
		return true;

	return false;
}

void CNPCXenTree::UpdateAimPose( void )
{
	float flCur = GetPoseParameter( m_iPoseAim );
	float flNew = Approach( m_flAttackYaw, flCur, 5.0f );
	SetPoseParameter( m_iPoseAim, flNew );
}

void CNPCXenTree::Think( void )
{
	if ( !IsAimedAtTarget() )
	{
		UpdateAimPose();
	}

	BaseClass::Think();
}

//-----------------------------------------------------------------------------
Class_T CNPCXenTree::Classify( void )
{
	return CLASS_ALIEN_MONSTER;
}

//-----------------------------------------------------------------------------
Activity CNPCXenTree::GetDeathActivity( void )
{
	switch ( m_iActivityVariation )
	{
	case 0:		return ACT_HACKER_DEATH_1;
	case 1:		return ACT_HACKER_DEATH_2;
	case 2:		return ACT_HACKER_DEATH_3;
	}

	return ACT_HACKER_DEATH_1;
}

//-----------------------------------------------------------------------------
bool CNPCXenTree::ShouldGib( const CTakeDamageInfo &info )
{
	return m_bGib;
}

//-----------------------------------------------------------------------------
bool CNPCXenTree::CanBecomeRagdoll( void )
{
	return m_bGib;
}

//-----------------------------------------------------------------------------
bool CNPCXenTree::QueryHearSound( CSound *pSound )
{
	return false;
}

//-----------------------------------------------------------------------------
void CNPCXenTree::GatherConditions( void )
{
	BaseClass::GatherConditions();
}

//-----------------------------------------------------------------------------
int CNPCXenTree::MeleeAttack1Conditions( float flDot, float flDist )
{
	int iCondition = COND_NONE;

	if ( m_iRetractState == HACKTREE_STATE_IDLE && gpGlobals->curtime > m_flNextAttack )
	{
		if ( flDist > sk_xen_tree_attack_rad.GetFloat() )
		{
		}
		// Nearly the whole front half
		else if ( flDot < 0.1f )
		{
		}
		else
		{
			iCondition = COND_CAN_MELEE_ATTACK1;
		}
	}

	return iCondition;
}

//-----------------------------------------------------------------------------
int CNPCXenTree::SelectSchedule( void )
{
	if ( m_iRetractState == HACKTREE_STATE_RETRACTING )
		return SCHED_HACKTREE_IDLE_TO_RETRACT;

	if ( m_iRetractState == HACKTREE_STATE_RETRACTED )
		return SCHED_HACKTREE_RETRACT;

	if ( m_iRetractState == HACKTREE_STATE_COMING_OUT )
		return SCHED_HACKTREE_RETRACT_TO_IDLE;

#ifdef _MSC_VER
	if ( BaseClass::HasCondition( COND_CAN_MELEE_ATTACK1 ) )
		return SCHED_HACKTREE_ATTACK;

	m_flAttackYaw = 0;

	if ( BaseClass::HasCondition( COND_LIGHT_DAMAGE ) || BaseClass::HasCondition( COND_HEAVY_DAMAGE ) )
	{
		if ( !IsCurSchedule( SCHED_HACKTREE_FLINCH ) )
			return SCHED_HACKTREE_FLINCH;
	}

	if ( BaseClass::GetEnemy() )
		return SCHED_HACKTREE_ANNOYED;
#else
	if ( HasCondition( COND_CAN_MELEE_ATTACK1 ) )
		return SCHED_HACKTREE_ATTACK;

	m_flAttackYaw = 0;

	if ( HasCondition( COND_LIGHT_DAMAGE ) || HasCondition( COND_HEAVY_DAMAGE ) )
	{
		if ( !IsCurSchedule( SCHED_HACKTREE_FLINCH ) )
			return SCHED_HACKTREE_FLINCH;
	}

	if ( GetEnemy() )
		return SCHED_HACKTREE_ANNOYED;
#endif

	return SCHED_HACKTREE_IDLE;
}

//-----------------------------------------------------------------------------
#ifdef _MSC_VER
__declspec(noinline)
#else
inline
#endif
static float XenTreeSign( float x )
{
	return ( x < 0.0f ) ? -1.0f : 1.0f;
}

void CNPCXenTree::StartTask( const Task_t *pTask )
{
	Vector vecToEnemy;
	VPROF_BUDGET( "CNPCXenTree::StartTask", VPROF_BUDGETGROUP_NPCS );

	switch ( pTask->iTask )
	{
	case TASK_HACKTREE_PLAY_IDLE:
		m_flAttackYaw = 0;
		ResetActivity();
		SetIdealActivity( GetIDLEActivity() );
		return;

	case TASK_HACKTREE_PLAY_ATTACK:
		ResetActivity();
		SetIdealActivity( GetMELEEActivity() );
		m_flAttackYaw = 0;
		if ( GetEnemy() )
		{
			vecToEnemy = GetEnemy()->GetAbsOrigin() - GetAbsOrigin();
			vecToEnemy.z = 0;
			VectorNormalize( vecToEnemy );

			Vector vecFacing = BodyDirection2D();
			float flDot = DotProduct( vecToEnemy, vecFacing );
			// Leftover debug text, printed to the console on every attack
			Msg( "flDot is %f\n", flDot );

			m_flAttackYaw = RAD2DEG( acos( fabs( flDot ) ) );

			Vector vecForward, vecUp, vecRight;
			GetVectors( &vecForward, &vecRight, &vecUp );
			float flSide = -DotProduct( vecRight, vecToEnemy );
			m_flAttackYaw *= XenTreeSign( flSide );
		}
		return;

	case TASK_HACKTREE_PLAY_FLINCH:
		ResetActivity();
		SetIdealActivity( GetFLINCHActivity() );
		return;

	case TASK_HACKTREE_PLAY_IDLE_TO_RETRACT:
		m_flAttackYaw = 0;
		ResetActivity();
		SetIdealActivity( GetIDLE_TO_RETRACTActivity() );
		return;

	case TASK_HACKTREE_PLAY_RETRACT_TO_IDLE:
		m_flAttackYaw = 0;
		ResetActivity();
		SetIdealActivity( GetRETRACT_TO_IDLEActivity() );
		return;

	case TASK_HACKTREE_PLAY_RETRACT:
		m_flAttackYaw = 0;
		ResetActivity();
		SetIdealActivity( GetRETRACT_IDLEActivity() );
		return;

	case TASK_HACKTREE_PLAY_ANNOYED:
		ResetActivity();
		SetIdealActivity( GetANNOYEDActivity() );
		return;

	case TASK_HACKTREE_WAIT_RETRACT:
		m_flWakeTime = gpGlobals->curtime + sk_xen_tree_sleep_time.GetFloat();
		return;

	case TASK_HACKTREE_COME_OUT_OF_RETRACT:
		ClearCondition( COND_HACKTREE_RETRACT_STATE );
		m_iRetractState = HACKTREE_STATE_IDLE;
		return;

	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

//-----------------------------------------------------------------------------
void CNPCXenTree::RunTask( const Task_t *pTask )
{
	VPROF_BUDGET( "CNPCXenTree::RunTask", VPROF_BUDGETGROUP_NPCS );

	switch ( pTask->iTask )
	{
	case TASK_HACKTREE_PLAY_IDLE:
		if ( IsActivityFinished() )
			TaskComplete();
		return;
	case TASK_HACKTREE_PLAY_ATTACK:
		if ( IsActivityFinished() )
			TaskComplete();
		return;
	case TASK_HACKTREE_PLAY_FLINCH:
		if ( IsActivityFinished() )
			TaskComplete();
		return;
	case TASK_HACKTREE_PLAY_IDLE_TO_RETRACT:
		if ( IsActivityFinished() )
		{
			m_iRetractState = HACKTREE_STATE_RETRACTED;
			TaskComplete();
		}
		return;
	case TASK_HACKTREE_PLAY_RETRACT_TO_IDLE:
		if ( IsActivityFinished() )
			TaskComplete();
		return;
	case TASK_HACKTREE_PLAY_RETRACT:
		if ( IsActivityFinished() )
			TaskComplete();
		return;
	case TASK_HACKTREE_PLAY_ANNOYED:
		if ( IsActivityFinished() )
			TaskComplete();
		return;
	case TASK_HACKTREE_WAIT_RETRACT:
		if ( gpGlobals->curtime > m_flWakeTime )
		{
			m_iRetractState = HACKTREE_STATE_COMING_OUT;
			TaskComplete();
		}
		return;
	case TASK_HACKTREE_COME_OUT_OF_RETRACT:
		TaskComplete();
		return;
	default:
		BaseClass::RunTask( pTask );
		break;
	}
}

//-----------------------------------------------------------------------------
void CNPCXenTree::HandleAnimEvent( animevent_t *pEvent )
{
	int nEvent = pEvent->Event();

	if ( m_NPCState == NPC_STATE_DEAD )
		return;

#ifdef _MSC_VER
	CBaseEntity *pEnemy = BaseClass::GetEnemy();
	if ( pEnemy )
	{
		if ( nEvent == AE_HACKER_MELEE )
		{
			SetNextAttack( gpGlobals->curtime + sk_xen_tree_attack_delay.GetFloat() );

			if ( ( pEnemy->GetAbsOrigin() - GetAbsOrigin() ).Length() < sk_xen_tree_attack_rad.GetFloat() )
			{
				pEnemy->TakeDamage( CTakeDamageInfo( this, this, sk_xen_tree_damage.GetFloat(), DMG_CRUSH ) );
			}
			return;
		}

		BaseClass::HandleAnimEvent( pEvent );
	}
	else
	{
		Warning( "CNPCXenTree Attacking Invalid Enemy??" );
	}
#else
	CBaseEntity *pEnemy = GetEnemy();
	if ( !pEnemy )
	{
		Warning( "CNPCXenTree Attacking Invalid Enemy??" );
		return;
	}

	if ( nEvent == AE_HACKER_MELEE )
	{
		m_flNextAttack = gpGlobals->curtime + sk_xen_tree_attack_delay.GetFloat();

		if ( ( pEnemy->GetAbsOrigin() - GetAbsOrigin() ).Length() < sk_xen_tree_attack_rad.GetFloat() )
		{
			CTakeDamageInfo info( this, this, sk_xen_tree_damage.GetFloat(), DMG_CRUSH );
			pEnemy->TakeDamage( info );
		}
		return;
	}

	BaseClass::HandleAnimEvent( pEvent );
#endif
}

//-----------------------------------------------------------------------------
int CNPCXenTree::OnTakeDamage_Alive( const CTakeDamageInfo &info )
{
	// Invulnerable once it has pulled in
	if ( m_iRetractState == HACKTREE_STATE_RETRACTED )
		return 0;

	return BaseClass::OnTakeDamage_Alive( info );
}

//-----------------------------------------------------------------------------
void CNPCXenTree::Event_Killed( const CTakeDamageInfo &info )
{
	// The blast must have no other damage type. Shock needs more than half the damage of a charged tau shot.
	if ( info.GetDamageType() == DMG_BLAST || ( ( info.GetDamageType() & DMG_SHOCK ) && info.GetDamage() > sk_weapon_tau_beam_charged_dmg.GetInt() / 2 ) )
	{
		Break( this );
	}
	else if ( !IsCurSchedule( SCHED_HACKTREE_IDLE_TO_RETRACT ) && !IsCurSchedule( SCHED_HACKTREE_RETRACT ) )
	{
		m_iRetractState = HACKTREE_STATE_RETRACTING;
		SetSchedule( SCHED_HACKTREE_IDLE_TO_RETRACT );
	}

	if ( info.GetInflictor() && FStrEq( info.GetInflictor()->GetClassname(), "weapon_gluon" ) )
	{
		m_bGib = true;
		BaseClass::Event_Killed( info );
	}
}

//-----------------------------------------------------------------------------
AI_BEGIN_CUSTOM_NPC( npc_xentree, CNPCXenTree )

	DECLARE_ACTIVITY( ACT_HACKER_IDLE_1 )
	DECLARE_ACTIVITY( ACT_HACKER_IDLE_2 )
	DECLARE_ACTIVITY( ACT_HACKER_IDLE_3 )
	DECLARE_ACTIVITY( ACT_HACKER_MELEE_1 )
	DECLARE_ACTIVITY( ACT_HACKER_MELEE_2 )
	DECLARE_ACTIVITY( ACT_HACKER_MELEE_3 )
	DECLARE_ACTIVITY( ACT_HACKER_FLINCH_1 )
	DECLARE_ACTIVITY( ACT_HACKER_FLINCH_2 )
	DECLARE_ACTIVITY( ACT_HACKER_FLINCH_3 )
	DECLARE_ACTIVITY( ACT_HACKER_IDLE_TO_RETRACT_1 )
	DECLARE_ACTIVITY( ACT_HACKER_IDLE_TO_RETRACT_2 )
	DECLARE_ACTIVITY( ACT_HACKER_IDLE_TO_RETRACT_3 )
	DECLARE_ACTIVITY( ACT_HACKER_RETRACT_TO_IDLE_1 )
	DECLARE_ACTIVITY( ACT_HACKER_RETRACT_TO_IDLE_2 )
	DECLARE_ACTIVITY( ACT_HACKER_RETRACT_TO_IDLE_3 )
	DECLARE_ACTIVITY( ACT_HACKER_RETRACT_IDLE_1 )
	DECLARE_ACTIVITY( ACT_HACKER_RETRACT_IDLE_2 )
	DECLARE_ACTIVITY( ACT_HACKER_RETRACT_IDLE_3 )
	DECLARE_ACTIVITY( ACT_HACKER_ANNOYED_1 )
	DECLARE_ACTIVITY( ACT_HACKER_ANNOYED_2 )
	DECLARE_ACTIVITY( ACT_HACKER_ANNOYED_3 )
	DECLARE_ACTIVITY( ACT_HACKER_DEATH_1 )
	DECLARE_ACTIVITY( ACT_HACKER_DEATH_2 )
	DECLARE_ACTIVITY( ACT_HACKER_DEATH_3 )

	DECLARE_TASK( TASK_HACKTREE_PLAY_IDLE )
	DECLARE_TASK( TASK_HACKTREE_PLAY_ATTACK )
	DECLARE_TASK( TASK_HACKTREE_PLAY_FLINCH )
	DECLARE_TASK( TASK_HACKTREE_PLAY_IDLE_TO_RETRACT )
	DECLARE_TASK( TASK_HACKTREE_PLAY_RETRACT_TO_IDLE )
	DECLARE_TASK( TASK_HACKTREE_PLAY_RETRACT )
	DECLARE_TASK( TASK_HACKTREE_PLAY_ANNOYED )
	DECLARE_TASK( TASK_HACKTREE_WAIT_RETRACT )
	DECLARE_TASK( TASK_HACKTREE_COME_OUT_OF_RETRACT )

	DECLARE_ANIMEVENT( AE_HACKER_MELEE )
	DECLARE_ANIMEVENT( AE_HACKER_FLINCH_OVER )

	DECLARE_CONDITION( COND_HACKTREE_RETRACT_STATE )

	DEFINE_SCHEDULE
	(
		SCHED_HACKTREE_IDLE,

		"	Tasks"
		"		TASK_HACKTREE_PLAY_IDLE				0"
		"	Interrupts"
		"		COND_HEAVY_DAMAGE"
		"		COND_LIGHT_DAMAGE"
		"		COND_NEW_ENEMY"
		"		COND_CAN_MELEE_ATTACK1"
	)

	DEFINE_SCHEDULE
	(
		SCHED_HACKTREE_IDLE_TO_RETRACT,

		"	Tasks"
		"		TASK_HACKTREE_PLAY_IDLE_TO_RETRACT				0"
		"	Interrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_HACKTREE_RETRACT_TO_IDLE,

		"	Tasks"
		"		TASK_HACKTREE_PLAY_RETRACT_TO_IDLE				0"
		"		TASK_HACKTREE_COME_OUT_OF_RETRACT				0"
		"	Interrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_HACKTREE_RETRACT,

		"	Tasks"
		"		TASK_HACKTREE_PLAY_RETRACT				0"
		"	Interrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_HACKTREE_FLINCH,

		"	Tasks"
		"		TASK_HACKTREE_PLAY_FLINCH				0"
		"	Interrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_HACKTREE_ANNOYED,

		"	Tasks"
		"		TASK_HACKTREE_PLAY_ANNOYED				0"
		"	Interrupts"
		"		COND_HEAVY_DAMAGE"
		"		COND_LIGHT_DAMAGE"
		"		COND_LOST_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_CAN_MELEE_ATTACK1"
	)

	DEFINE_SCHEDULE
	(
		SCHED_HACKTREE_ATTACK,

		"	Tasks"
		"		TASK_HACKTREE_PLAY_ATTACK				0"
		"	Interrupts"
		"		COND_HEAVY_DAMAGE"
		"		COND_LIGHT_DAMAGE"
		"		COND_LOST_ENEMY"
		"		COND_ENEMY_DEAD"
	)

AI_END_CUSTOM_NPC()
#line 178
LINK_ENTITY_TO_CLASS( npc_xentree, CNPCXenTree );
#line 776
