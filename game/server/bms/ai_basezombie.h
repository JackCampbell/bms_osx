//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef AI_BASEZOMBIE_H
#define AI_BASEZOMBIE_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_basenpc.h"
#include "ai_blended_movement.h"
#include "soundenvelope.h"
#include "ai_behavior_actbusy.h"
#include "ai_behavior_drown.h"
#include "igamesystem.h"
#include "simtimer.h"

#define ZOM_ATTN_FOOTSTEP ATTN_IDLE

#define	ENVELOPE_CONTROLLER		(CSoundEnvelopeController::GetController())

#define ZOMBIE_MELEE_REACH	55							// units; only npc_zombie_hev still uses it

#define ZOMBIE_BODYGROUP_HEADCRAB	1	// The crab on our head

#define SF_ZOMBIE_NO_HEADCRAB		( 1 << 16 )			// 65536

// Pass these to claw attack so we know where to draw the blood.
#define ZOMBIE_BLOOD_LEFT_HAND		0
#define ZOMBIE_BLOOD_RIGHT_HAND		1
#define ZOMBIE_BLOOD_BOTH_HANDS		2
#define ZOMBIE_BLOOD_BITE			3
	

enum HeadcrabRelease_t
{
	RELEASE_NO,
	RELEASE_IMMEDIATE,		// release the headcrab right now!
	RELEASE_SCHEDULED,		// release the headcrab through the AI schedule.
	RELEASE_VAPORIZE,		// just destroy the crab.	
	RELEASE_RAGDOLL,		// release a dead crab
	RELEASE_RAGDOLL_SLICED_OFF	// toss the crab up a bit
};


//=========================================================
// schedules
//=========================================================
enum
{
	SCHED_ZOMBIE_CHASE_ENEMY = LAST_SHARED_SCHEDULE,
	SCHED_ZOMBIE_MOVE_SWATITEM,
	SCHED_ZOMBIE_SWATITEM,
	SCHED_ZOMBIE_ATTACKITEM,
	SCHED_ZOMBIE_RELEASECRAB,
	SCHED_ZOMBIE_MOVE_TO_AMBUSH,
	SCHED_ZOMBIE_WAIT_AMBUSH,
	SCHED_ZOMBIE_WANDER_MEDIUM,	// medium range wandering behavior.
	SCHED_ZOMBIE_WANDER_FAIL,
	SCHED_ZOMBIE_WANDER_STANDOFF,
	SCHED_ZOMBIE_MELEE_ATTACK1,
	SCHED_ZOMBIE_POST_MELEE_WAIT,

	LAST_BASE_ZOMBIE_SCHEDULE,
};

//=========================================================
// tasks
//=========================================================
enum 
{
	TASK_ZOMBIE_DELAY_SWAT = LAST_SHARED_TASK,
	TASK_ZOMBIE_GET_PATH_TO_PHYSOBJ,
	TASK_ZOMBIE_SWAT_ITEM,
	TASK_ZOMBIE_DIE,
	TASK_ZOMBIE_RELEASE_HEADCRAB,
	TASK_ZOMBIE_WAIT_POST_MELEE,

	LAST_BASE_ZOMBIE_TASK,
};


//=========================================================
// Zombie conditions
//=========================================================
enum Zombie_Conds
{
	COND_ZOMBIE_CAN_SWAT_ATTACK = LAST_SHARED_CONDITION,
	COND_ZOMBIE_RELEASECRAB,
	COND_ZOMBIE_LOCAL_MELEE_OBSTRUCTION,

	LAST_BASE_ZOMBIE_CONDITION,
};



typedef CAI_BlendingHost< CAI_BehaviorHost<CAI_BaseNPC> > CAI_BaseZombieBase;

//=========================================================
//=========================================================
abstract_class CAI_BaseZombie : public CAI_BaseZombieBase
{
	DECLARE_CLASS( CAI_BaseZombie, CAI_BaseZombieBase );

public:
	CAI_BaseZombie( void );
	~CAI_BaseZombie( void );

	void Spawn( void );
	void Precache( void );
	void StartTouch( CBaseEntity *pOther );
	bool CreateBehaviors();
	float MaxYawSpeed( void );
	bool OverrideMoveFacing( const AILocalMoveGoal_t &move, float flInterval );
	Class_T Classify( void );
	Disposition_t IRelationType( CBaseEntity *pTarget );
	void HandleAnimEvent( animevent_t *pEvent );

	void OnStateChange( NPC_STATE OldState, NPC_STATE NewState );
	bool OnBehaviorChangeStatus( CAI_BehaviorBase *pBehavior, bool fCanFinishSchedule );

	void KillMe( void );

	int MeleeAttack1Conditions ( float flDot, float flDist );

	// No range attacks
	int RangeAttack1Conditions ( float flDot, float flDist ) { return( 0 ); }
	
	virtual float GetHitgroupDamageMultiplier( int iHitGroup, const CTakeDamageInfo &info );
	void TraceAttack( const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr, CDmgAccumulator *pAccumulator );
	int OnTakeDamage_Alive( const CTakeDamageInfo &info );
	virtual float	GetReactionDelay( CBaseEntity *pEnemy ) { return 0.0; }

	virtual bool IsLightDamage( const CTakeDamageInfo &info );
	virtual bool IsHeavyDamage( const CTakeDamageInfo &info );
	virtual bool CanFlinch( void );

	virtual int SelectSchedule ( void );
	virtual int	SelectFailSchedule( int failedSchedule, int failedTask, AI_TaskFailureCode_t taskFailCode );
	virtual void BuildScheduleTestBits( void );

	virtual int TranslateSchedule( int scheduleType );
	virtual Activity NPC_TranslateActivity( Activity baseAct );

	void StartTask( const Task_t *pTask );
	void RunTask( const Task_t *pTask );

	void GatherConditions( void );
	void PrescheduleThink( void );

	virtual void Event_Killed( const CTakeDamageInfo &info );
	virtual bool BecomeRagdoll( const CTakeDamageInfo &info, const Vector &forceVector );
	void StopLoopingSounds();
	virtual void OnScheduleChange( void );

	// Custom damage/death 
	bool ShouldIgnite( const CTakeDamageInfo &info );
	bool ShouldIgniteZombieGib( void );
	bool IsChopped( const CTakeDamageInfo &info );
	void DieChopped( const CTakeDamageInfo &info );
	virtual void Ignite( float flFlameLifetime, bool bNPCOnly = true, float flSize = 0.0f, bool bCalledByLevelDesigner = false );
	virtual void Extinguish();
	void CopyRenderColorTo( CBaseEntity *pOther );

	virtual	bool		AllowedToIgnite( void ) { return true; }

	void InputBecomeTorso( inputdata_t &inputdata );

	// Headcrab releasing/breaking apart
	void RemoveHead( void );
	void BecomeTorso( const Vector &vecTorsoForce, const Vector &vecLegsForce );
	bool HeadcrabFits( CBaseAnimating *pCrab );
	void ReleaseHeadcrab( const CTakeDamageInfo &info, const Vector &vecOrigin, const Vector &vecVelocity, bool fRemoveHead, bool fRagdollBody, bool fRagdollCrab = false );
	void SetHeadcrabSpawnLocation( int iCrabAttachment, CBaseAnimating *pCrab );

	// Slumping/sleeping
	bool IsSlumped( void );
	bool IsGettingUp( void );

	// Swatting physics objects
	int GetSwatActivity( void );
	float DistToPhysicsEnt( void );

	CBaseEntity *ClawAttack( float flDist, int iDamage, QAngle &qaViewPunch, Vector &vecVelocityPunch, int BloodOrigin );

	// Sounds & sound envelope
	virtual void PainSound( const CTakeDamageInfo &info )
	{
		if ( IsOnFire() )
			return;

		EmitSound( "npc_zombie.Pain" );
	}
	virtual void AlertSound( void )
	{
		EmitSound( "npc_zombie.Alert" );

		// Don't let a moan sound cut off the alert sound.
		m_flNextMoanSound += random->RandomFloat( 2.0, 4.0 );
	}
	virtual void IdleSound( void );

	void MoanSound( envelopePoint_t *pEnvelope, int iEnvelopeSize );
	bool ShouldPlayIdleSound( void ) { return false; }

	virtual Vector BodyTarget( const Vector &posSrc, bool bNoisy );
	virtual Vector HeadTarget( const Vector &posSrc );
	virtual float  GetAutoAimRadius();
	virtual void TranslateNavGoal( CBaseEntity *pEnemy, Vector &chasePosition );

	virtual bool OnInsufficientStopDist( AILocalMoveGoal_t *pMoveGoal, float distClear, AIMoveResult_t *pResult );

	virtual bool CanBecomeLiveTorso() { return false; }
	virtual bool CanPlayMoanSound();
	virtual bool CanSwatPhysicsObjects( void ) { return true; }

	// Returns whether we must be very near our enemy to attack them.
	virtual bool MustCloseToAttack(void) { return true; }

	virtual bool ShouldPlayFootstepMoan( void );		// never called
	virtual bool ShouldBecomeTorso( const CTakeDamageInfo &info, float flDamageThreshold );

	virtual const char *GetMoanSound( int nSound ) { return UTIL_VarArgs( "npc_zombie.Moan%i", nSound % 5 ); }
	virtual const char *GetHeadcrabClassname( void ) { return "npc_headcrab"; }
	virtual const char *GetLegsModel( void ) = 0;
	virtual const char *GetTorsoModel( void ) = 0;
	virtual const char *GetHeadcrabModel( void ) { return "models/xenians/headcrab.mdl"; }
	virtual float GetClawAttackRange() const { return ZOMBIE_MELEE_REACH; }
	virtual void SetZombieModel( void ) { };

	virtual void AttackSound( void ) { EmitSound( "npc_zombie.Attack" ); }
	virtual void AttackHitSound( void ) { EmitSound( "npc_zombie.AttackHit" ); }
	virtual void AttackMissSound( void ) { EmitSound( "npc_zombie.AttackMiss" ); }
	virtual void FootstepSound( bool fRightFoot ) { EmitSound( "npc_zombie.Footstep" ); }
	virtual void FootscuffSound( bool fRightFoot ) { EmitSound( "npc_zombie.Footscuff" ); }
	virtual void PoundSound();

	virtual HeadcrabRelease_t ShouldReleaseHeadcrab( const CTakeDamageInfo &info, float flDamageThreshold );

private:
	bool FindNearestPhysicsObject( int iMaxMass );

public:
	class CAngryZombieCounter : public CAutoGameSystem
	{
	public:
		CAngryZombieCounter( char const *name ) : CAutoGameSystem( name )
		{
		}
		// Level init, shutdown
		virtual void LevelInitPreEntity()
		{
			g_angryZombies = 0;
		}
	};

	static int g_angryZombies;

protected:
	DEFINE_CUSTOM_AI;	// schedule loader is the first member (0xe55)

protected:
	bool	m_fIsTorso;			// is this is a half-zombie?
	bool	m_fIsHeadless;		// is this zombie headless

	// The next four are not used: Black Mesa zombies have no door bashing code.
	EHANDLE		m_hBlockingDoor;
	float		m_flDoorBashYaw;

	CRandSimTimer	m_DurationDoorBash;
	CSimTimer		m_NextTimeToStartDoorBash;

	bool m_bIsSlumped;
	bool m_bHeadShot;			// Used to determine the survival of our crab beyond our death.

	CSoundPatch	*m_pMoanSound;

	float	m_flNextFlinch;

	//
	// Zombies catch on fire if they take too much burn damage in a given time period.
	//
	float	m_flBurnDamage;				// Keeps track of how much burn damage we've incurred in the last few seconds.
	float	m_flBurnDamageResetTime;	// Time at which we reset the burn damage.

	float m_flNextMoanSound;
	float m_flNextSwat;
	float m_flNextSwatScan;
	float m_crabHealth;									// not used
	float m_flMoanPitch;

	int m_iMoanSound; // each zombie picks one of the 4 and keeps it.

	EHANDLE	m_hObstructor;
	EHANDLE m_hPhysicsEnt;

public:
	CAI_ActBusyBehavior		m_ActBusyBehavior;
	CAI_DrowningBehavior	m_DrowningBehavior;

protected:
	static int g_numZombies;	// counts total number of existing zombies.

	static int ACT_ZOM_SWATLEFTMID;
	static int ACT_ZOM_SWATRIGHTMID;
	static int ACT_ZOM_SWATLEFTLOW;
	static int ACT_ZOM_SWATRIGHTLOW;
	static int ACT_ZOM_RELEASECRAB;
	static int ACT_ZOM_FALL;
	static int ACT_ZOM_FAKE_DEAD;
	static int ACT_ZOM_EATING;

	DECLARE_DATADESC();
};

#endif // AI_BASEZOMBIE_H
