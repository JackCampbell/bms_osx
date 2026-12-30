//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: npc_osprey, the HECU V-22. Flies in along a path, lowers grunts on ropes and leaves. It has no weapons.
//			Flying, damage and crashing are in ai_basehelicopter.cpp. Health 300 (skill.cfg).
//
// Grunts: keys NPCTemplate1 to NPCTemplate8 name NPCs with the template spawnflag. Those that are dead or not spawned
// yet are lowered on the next visit, two ropes at a time.
//
// The map runs the visit: it waits out of sight (from the start, or "WaitHereTillReady") until it has grunts to
// deliver, then fires "OnReadyToMoveDeployZone". Above the landing zone send "BeginRappellingGrunts"; when all are
// down it fires "OnReadyToRetreat".
//
//=============================================================================//

#include "cbase.h"
#include "ai_default.h"
#include "ai_task.h"
#include "ai_schedule.h"
#include "ai_basehelicopter.h"
#include "pathtrack.h"
#include "saverestore_utlvector.h"
#include "TemplateEntities.h"
#include "mapentities.h"
#include "particle_parse.h"
#include "props.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define OSPREY_MODEL	"models/props_vehicles/osprey.mdl"

#define SF_OSPREY_NO_WOBBLE	0x00010000					// same bit as "no random sway" of the helicopter base

ConVar sk_osprey_health( "sk_osprey_health", "0", 0 );

static const char *pFollowerBoneNames[] =
{
	"bone_osprey_nacelle_right",
	"bone_osprey_nacelle_left",
	"attach_center",
};

enum OspreyState_t
{
	OSPREY_STATE_WAITING = 0,
	OSPREY_STATE_DEPLOYING,
	OSPREY_STATE_RAPPELLING,
	OSPREY_STATE_RETREATING,
	OSPREY_STATE_DEAD,
};

//-----------------------------------------------------------------------------
// One grunt the osprey can deploy: the template it is spawned from and the live entity.
//-----------------------------------------------------------------------------
class CGruntList
{
public:
	DECLARE_SIMPLE_DATADESC();

	CGruntList() : sTemplateData( NULL_STRING ), sTemplateName( NULL_STRING ) {}

	CHandle<CAI_BaseNPC>	Entity;
	string_t	sTemplateData;
	string_t	sTemplateName;
};

//-----------------------------------------------------------------------------
class CNPC_Osprey : public CAI_BaseHelicopter
{
public:
	DECLARE_CLASS( CNPC_Osprey, CAI_BaseHelicopter );
	DECLARE_DATADESC();
	DEFINE_CUSTOM_AI;

	CNPC_Osprey() : CAI_BaseHelicopter( "npc_sounds_osprey.HoverLoop" ) {}

	virtual void	Spawn();
	virtual void	Precache();
#ifdef _MSC_VER
	__declspec(noinline)
#endif
	void			PrecacheTemplates();
	virtual bool	KeyValue( const char *szKeyName, const char *szValue );
	virtual Class_T	Classify() { return CLASS_MACHINE; }
	virtual void	TraceAttack( const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr, CDmgAccumulator *pAccumulator );
	virtual void	Event_Killed( const CTakeDamageInfo &info );
	virtual void	PopulatePoseParameters();
	virtual bool	CreateComponents();
	virtual int		SelectSchedule();
	virtual void	StartTask( const Task_t *pTask );
	virtual void	RunTask( const Task_t *pTask );
	virtual void	UpdateEfficiency( bool bInPVS );
	virtual bool	IsCurTaskContinuousMove() { return true; }

	virtual void	ComputeIdealAcceleration( Vector &vecAccel );
	virtual void	GetFaceDirection( Vector &vecPitchDir, Vector &vecYawDir, Vector &vecRollDir );
	virtual void	GetAngleLimits( float &flPitch, float &flYaw, float &flRoll );
	virtual void	SetPoses( const float &flInterval );
	virtual CBaseEntity *GetCurrentTarget();
	virtual float	GetMaxSpeed() { return 600.0f; }
	virtual Vector	GetLinearAccel() { return Vector( 320, 320, 884 ); }
	virtual Vector2D GetThetaPitchLimit() { return Vector2D( -18, 25 ); }
	virtual Vector2D GetThetaRollLimit() { return Vector2D( -25, 25 ); }
	virtual Vector2D GetVelPitchLimit() { return Vector2D( -360, 360 ); }
	virtual Vector2D GetVelYawLimit() { return Vector2D( -70, 70 ); }
	virtual Vector2D GetVelRollLimit() { return Vector2D( -360, 360 ); }
	virtual Vector	GetMaxAngularAccel() { return Vector( 15, 30, 20 ); }

	virtual void	IntializeBoneController();
	virtual void	StartUp();
	virtual void	ComputeRandomOffset();

	void InputWaitHereTillReady( inputdata_t &inputdata );
	void InputBeginRappelling( inputdata_t &inputdata );
	void InputRappelToTarget( inputdata_t &inputdata );
	void InputRemoveGrunts( inputdata_t &inputdata );
	void InputKillRappelingGrunts( inputdata_t &inputdata );

private:
	FORCEINLINE bool IsGruntRappelling( int iSlot )
	{
		CBaseEntity *pGrunt = m_hCurrentGrunts[iSlot].Get();
		if ( pGrunt && pGrunt->IsAlive() && !pGrunt->GetGroundEntity() && ( pGrunt->GetFlags() & FL_FLY ) )
			return true;
		return false;
	}
#ifndef _MSC_VER
	inline
#endif
	CAI_BaseNPC *SpawnNextGrunt();
#ifndef _MSC_VER
	inline
#endif
	bool IsReadyToDeploy();
#ifndef _MSC_VER
	inline
#endif
	void CalculateReinforcements();
	enum
	{
		SCHED_OSPREY_DORMANT = LAST_SHARED_SCHEDULE,
		SCHED_OSPREY_UNUSED,							// has no definition
		SCHED_OSPREY_RAPPEL,
	};

	enum
	{
		TASK_OSPREY_DORMANT = LAST_SHARED_TASK,
		TASK_OSPREY_LEVELOUT,
		TASK_OSPREY_CALCULATE_REINFORCEMENTS,
		TASK_OSPREY_OPEN_HATCH,
		TASK_OSPREY_RAPPEL,
		TASK_OSPREY_RETURN,
	};

	CUtlVectorFixed< CGruntList, 8 >	m_GruntRoster;
	CUtlVectorFixed< int, 8 >			m_ReinforcementIndex;
	COutputEvent	m_OnReadyToBegin;
	COutputEvent	m_OnReadyToRetreat;
	int				m_iOspreyState;
	int				m_poseRudderR;
	int				m_poseRudderM;
	int				m_poseRudderL;
	int				m_poseWingFlapR;
	int				m_poseWingFlapL;
	int				m_poseNacelleR;
	int				m_poseNacelleL;
	int				m_poseSideDoor;
	int				m_poseGear;
	int				m_poseBackDoor;
	float			m_flHatchLevel;
	float			m_flGearLevel;						// only ever 100, the gear never comes up
	EHANDLE			m_hCurrentGrunts[2];				// on the ropes: 0 left, 1 right
	EHANDLE			m_hRappelTarget;					// its height sets the rope length
};

#line 204
AI_BEGIN_CUSTOM_NPC( npc_osprey, CNPC_Osprey )

	DECLARE_TASK( TASK_OSPREY_DORMANT )
	DECLARE_TASK( TASK_OSPREY_LEVELOUT )
	DECLARE_TASK( TASK_OSPREY_CALCULATE_REINFORCEMENTS )
	DECLARE_TASK( TASK_OSPREY_OPEN_HATCH )
	DECLARE_TASK( TASK_OSPREY_RAPPEL )
	DECLARE_TASK( TASK_OSPREY_RETURN )

	DEFINE_SCHEDULE
	(
		SCHED_OSPREY_DORMANT,

		"	Tasks"
		// LEVELOUT: units from the path point, has to be almost still as well
		"	TASK_OSPREY_LEVELOUT	25"
		"	TASK_OSPREY_DORMANT		0"
		"	Interrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_OSPREY_RAPPEL,

		"	Tasks"
		"	TASK_OSPREY_LEVELOUT					25"
		"	TASK_OSPREY_OPEN_HATCH					0"
		"	TASK_OSPREY_CALCULATE_REINFORCEMENTS	0"
		"	TASK_WAIT								1.0f"
		"	TASK_OSPREY_RAPPEL						0"
		"	TASK_WAIT								1.0f"
		"	TASK_OSPREY_RETURN						0"
		"	Interrupts"
	)

AI_END_CUSTOM_NPC()
#line 169

BEGIN_DATADESC( CNPC_Osprey )
	DEFINE_INPUTFUNC( FIELD_VOID, "WaitHereTillReady", InputWaitHereTillReady ),
	DEFINE_INPUTFUNC( FIELD_VOID, "BeginRappellingGrunts", InputBeginRappelling ),
	DEFINE_INPUTFUNC( FIELD_STRING, "RappelToTarget", InputRappelToTarget ),
	DEFINE_INPUTFUNC( FIELD_VOID, "RemoveGrunts", InputRemoveGrunts ),
	DEFINE_INPUTFUNC( FIELD_VOID, "KillRappelingGrunts", InputKillRappelingGrunts ),
	DEFINE_OUTPUT( m_OnReadyToBegin, "OnReadyToMoveDeployZone" ),
	DEFINE_OUTPUT( m_OnReadyToRetreat, "OnReadyToRetreat" ),
	DEFINE_UTLVECTOR( m_GruntRoster, FIELD_EMBEDDED ),
	DEFINE_UTLVECTOR( m_ReinforcementIndex, FIELD_INTEGER ),
	DEFINE_FIELD( m_poseRudderR, FIELD_INTEGER ),
	DEFINE_FIELD( m_poseRudderM, FIELD_INTEGER ),
	DEFINE_FIELD( m_poseRudderL, FIELD_INTEGER ),
	DEFINE_FIELD( m_poseWingFlapR, FIELD_INTEGER ),
	DEFINE_FIELD( m_poseWingFlapL, FIELD_INTEGER ),
	DEFINE_FIELD( m_poseNacelleR, FIELD_INTEGER ),
	DEFINE_FIELD( m_poseNacelleL, FIELD_INTEGER ),
	DEFINE_FIELD( m_poseSideDoor, FIELD_INTEGER ),
	DEFINE_FIELD( m_poseGear, FIELD_INTEGER ),
	DEFINE_FIELD( m_poseBackDoor, FIELD_INTEGER ),
	DEFINE_FIELD( m_flHatchLevel, FIELD_FLOAT ),
	DEFINE_FIELD( m_flGearLevel, FIELD_FLOAT ),
	DEFINE_FIELD( m_iOspreyState, FIELD_INTEGER ),
	DEFINE_ARRAY( m_hCurrentGrunts, FIELD_EHANDLE, 2 ),
	DEFINE_FIELD( m_hRappelTarget, FIELD_EHANDLE ),
	DEFINE_EMBEDDED( m_BoneFollowerManager ),
END_DATADESC()

BEGIN_SIMPLE_DATADESC( CGruntList )
	DEFINE_FIELD( sTemplateData, FIELD_STRING ),
	DEFINE_FIELD( Entity, FIELD_EHANDLE ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_osprey, CNPC_Osprey );
#line 240

//-----------------------------------------------------------------------------
static float OspreySinWave( float flFrequency, float flAmplitude )
{
	return sin( ( gpGlobals->curtime + 1.0f ) * flFrequency ) * flAmplitude;
}

static float OspreyCosWave( float flFrequency, float flAmplitude )
{
	return cos( ( gpGlobals->curtime + 1.0f ) * flFrequency ) * flAmplitude;
}

//-----------------------------------------------------------------------------
inline void CNPC_Osprey::UpdateEfficiency( bool bInPVS )
{
	SetEfficiency( GetSleepState() != AISS_AWAKE ? AIE_DORMANT : AIE_NORMAL );
	SetMoveEfficiency( AIME_NORMAL );
}

//-----------------------------------------------------------------------------
inline CBaseEntity *CNPC_Osprey::GetCurrentTarget()
{
	return GetDestPathTarget();
}

//-----------------------------------------------------------------------------
inline int CNPC_Osprey::SelectSchedule()
{
	switch ( m_iOspreyState )
	{
	case OSPREY_STATE_WAITING:
		return SCHED_OSPREY_DORMANT;

	case OSPREY_STATE_RAPPELLING:
		return SCHED_OSPREY_RAPPEL;
	}

	return SCHED_IDLE_STAND;
}

//-----------------------------------------------------------------------------
inline void CNPC_Osprey::InputWaitHereTillReady( inputdata_t &inputdata )
{
	if ( IsAlive() )
	{
		m_iOspreyState = OSPREY_STATE_WAITING;
	}
}

//-----------------------------------------------------------------------------
inline void CNPC_Osprey::InputBeginRappelling( inputdata_t &inputdata )
{
	if ( IsAlive() )
	{
		m_iOspreyState = OSPREY_STATE_RAPPELLING;
	}
}

//-----------------------------------------------------------------------------
#ifndef _MSC_VER
inline
#endif
void CNPC_Osprey::PrecacheTemplates()
{
	for ( unsigned int i = 0; (int)i < m_GruntRoster.Count(); i++ )
	{
		if ( m_GruntRoster[i].sTemplateName != NULL_STRING )
		{
			if ( m_GruntRoster[i].sTemplateData == NULL_STRING )
			{
				m_GruntRoster[i].sTemplateData = Templates_FindByTargetName( STRING( m_GruntRoster[i].sTemplateName ) );
			}
		}
	}
}

inline void CNPC_Osprey::Precache()
{
	PrecacheParticleSystem( "osprey_smoke_propeller" );
	PrecacheParticleSystem( "osprey_smoke_center" );

	PropBreakablePrecacheAll( MAKE_STRING( OSPREY_MODEL ) );

	PrecacheTemplates();

	BaseClass::Precache();
}

//-----------------------------------------------------------------------------
inline void CNPC_Osprey::IntializeBoneController()
{
	m_BoneFollowerManager.InitBoneFollowers( this, ARRAYSIZE( pFollowerBoneNames ), pFollowerBoneNames );
}

//-----------------------------------------------------------------------------
inline void CNPC_Osprey::Spawn()
{
	InitPathingData( 800, 128, 256 );

	Precache();
	SetModel( OSPREY_MODEL );

	BaseClass::Spawn();

	m_iOspreyState = OSPREY_STATE_WAITING;
	m_iHealth = sk_osprey_health.GetFloat();

	m_flGearLevel = 100;
	m_flHatchLevel = 0;

	NPCInit();

	SetCollisionGroup( COLLISION_GROUP_NPC_ACTOR );
}

//-----------------------------------------------------------------------------
inline void CNPC_Osprey::TraceAttack( const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr, CDmgAccumulator *pAccumulator )
{
	if ( info.GetDamageType() & DMG_BLAST )
	{
		switch ( ptr->hitgroup )
		{
		case 1:
			DispatchParticleEffect( "osprey_smoke_propeller", PATTACH_POINT_FOLLOW, this, "propeller_right" );
			break;

		case 2:
			DispatchParticleEffect( "osprey_smoke_propeller", PATTACH_POINT_FOLLOW, this, "propeller_left" );
			break;

		default:
		{
			Vector vecRight;
			AngleVectors( GetAbsAngles(), NULL, &vecRight, NULL );
			if ( DotProduct( vecDir, vecRight ) >= 0 )
				DispatchParticleEffect( "heli_smoke_small", PATTACH_POINT_FOLLOW, this, "fuel_right" );
			else
				DispatchParticleEffect( "heli_smoke_small", PATTACH_POINT_FOLLOW, this, "fuel_left" );
			DispatchParticleEffect( "osprey_smoke_center", PATTACH_POINT_FOLLOW, this, "center" );
		}
			break;
		}
	}

	BaseClass::TraceAttack( info, vecDir, ptr, pAccumulator );
}

//-----------------------------------------------------------------------------
inline void CNPC_Osprey::InputKillRappelingGrunts( inputdata_t &inputdata )
{
	for ( int i = 0; i < m_GruntRoster.Count(); i++ )
	{
		if ( m_GruntRoster[i].Entity && m_GruntRoster[i].Entity->IsAlive() && !( m_GruntRoster[i].Entity->GetFlags() & FL_ONGROUND ) )
		{
			CTakeDamageInfo info( this, this, m_GruntRoster[i].Entity->GetHealth(), DMG_GENERIC );
			CalculateMeleeDamageForce( &info, GetAbsVelocity(), GetAbsOrigin() );
			m_GruntRoster[i].Entity->TakeDamage( info );
		}
	}
}

//-----------------------------------------------------------------------------
// Also empties the list of templates, so it never delivers grunts again.
inline void CNPC_Osprey::InputRemoveGrunts( inputdata_t &inputdata )
{
	for ( int i = 0; i < m_GruntRoster.Count(); i++ )
	{
		if ( m_GruntRoster[i].Entity && m_GruntRoster[i].Entity->IsAlive() )
		{
			UTIL_Remove( m_GruntRoster[i].Entity );
			m_GruntRoster[i].Entity = NULL;
		}
	}

	m_GruntRoster.Purge();
}

//-----------------------------------------------------------------------------
inline bool CNPC_Osprey::CreateComponents()
{
	if ( !BaseClass::CreateComponents() )
		return false;

	m_RotorWash.SetRadius( 512 );
	m_RotorWash.SetPushForce( 40, 80 );
	return true;
}

//-----------------------------------------------------------------------------
inline void CNPC_Osprey::ComputeIdealAcceleration( Vector &vecAccel )
{
	Vector vecDir = m_vecIdealDirection;
	Vector vecIdeal = vecDir * m_flIdealDistance;

	vecAccel.Init();

	if ( m_iOspreyState != OSPREY_STATE_WAITING && ( !GetTask() || GetTask()->iTask < TASK_OSPREY_RAPPEL ) && !PathTrackForceAngles() )
	{
		VectorMA( vecAccel, 2.0f, vecIdeal, vecAccel );
		vecAccel -= GetAbsVelocity();
		return;
	}

	VectorSubtract( vecIdeal, GetAbsVelocity(), vecAccel );
	vecAccel *= 2.0f;
}

//-----------------------------------------------------------------------------
inline void CNPC_Osprey::StartUp()
{
	SetBodygroup( FindBodygroupByName( "props_2d" ), 1 );
	SetBodygroup( FindBodygroupByName( "props_3d" ), 1 );

	BaseClass::StartUp();
}

//-----------------------------------------------------------------------------
// Sway in units: 4 when healthy to 16 when nearly dead while grunts are on the ropes, 4 times that in flight.
inline void CNPC_Osprey::ComputeRandomOffset()
{
	if ( m_iOspreyState == OSPREY_STATE_WAITING )
	{
		m_vRandomOffset.Init();
	}
	else
	{
		float flRange = RemapVal( GetHealth(), 0, GetMaxHealth(), 16, 4 );
		if ( m_iOspreyState != OSPREY_STATE_RAPPELLING )
		{
			flRange *= 4;
		}

		m_vRandomOffset.Random( -flRange, flRange );
	}

	m_flRandomOffsetTime = gpGlobals->curtime + 1.0f;
}

//-----------------------------------------------------------------------------
// Trap: a name that does not exist crashes the game here when grunts are on the ropes.
inline void CNPC_Osprey::InputRappelToTarget( inputdata_t &inputdata )
{
	m_hRappelTarget = gEntList.FindEntityByName( NULL, inputdata.value.String(), this, inputdata.pActivator, inputdata.pCaller );

	for ( int i = 0; i < 2; i++ )
	{
		if ( m_hCurrentGrunts[i] && m_hCurrentGrunts[i]->IsAlive() )
		{
			Vector vecAttachment;
			int iAttachment = LookupAttachment( i == 0 ? "left" : "right" );
			GetAttachment( iAttachment, vecAttachment );

			variant_t value;
			value.SetFloat( fabs( vecAttachment.z - m_hRappelTarget->GetAbsOrigin().z ) );
			m_hCurrentGrunts[i]->AcceptInput( "RopeLength", this, this, value, 0 );
		}
	}
}

//-----------------------------------------------------------------------------
inline void CNPC_Osprey::PopulatePoseParameters()
{
	m_poseRudderR = LookupPoseParameter( "right_back_rudder" );
	m_poseRudderM = LookupPoseParameter( "middle_back_rudder" );
	m_poseRudderL = LookupPoseParameter( "left_back_rudder" );
	m_poseWingFlapR = LookupPoseParameter( "right_wingflap" );
	m_poseWingFlapL = LookupPoseParameter( "left_wingflap" );
	m_poseNacelleR = LookupPoseParameter( "right_nacelle" );
	m_poseNacelleL = LookupPoseParameter( "left_nacelle" );
	m_poseSideDoor = LookupPoseParameter( "pose_sidedoor" );
	m_poseGear = LookupPoseParameter( "pose_gear" );
	m_poseBackDoor = LookupPoseParameter( "pose_backdoor" );

	BaseClass::PopulatePoseParameters();
}

//-----------------------------------------------------------------------------
inline void CNPC_Osprey::SetPoses( const float &flInterval )
{
	SetPoseParameter( m_poseRudderR, RemapVal( GetLocalAngularVelocity().y, -30, 30, 25, -25 ) + OspreySinWave( 3.0f, 4.0f ) );
	SetPoseParameter( m_poseRudderM, RemapVal( GetLocalAngularVelocity().x, -10, 10, 25, -25 ) + OspreySinWave( 4.0f, 2.0f ) );
	SetPoseParameter( m_poseRudderL, RemapVal( GetLocalAngularVelocity().y, -30, 30, 25, -25 ) + OspreyCosWave( 3.0f, 4.0f ) );

	float flRoll = SimpleSplineRemapVal( GetLocalAngularVelocity().z, -25, 25, 10, -10 );
	float flClimb = SimpleSplineRemapVal( GetAbsVelocity().z, -50, 50, 15, -15 );

	float flWingFlapR = RemapVal( flRoll + flClimb + OspreySinWave( 4.0f, 1.5f ), -25, 25, -15, 15 ) * 0.6f + GetPoseParameter( m_poseWingFlapR ) * 0.4f;
	float flWingFlapL = RemapVal( flClimb - flRoll + OspreyCosWave( 4.0f, 1.5f ), -25, 25, -15, 15 ) * 0.6f + GetPoseParameter( m_poseWingFlapL ) * 0.4f;
	SetPoseParameter( m_poseWingFlapR, flWingFlapR );
	SetPoseParameter( m_poseWingFlapL, flWingFlapL );

	SetPoseParameter( m_poseSideDoor, 100 );
	SetPoseParameter( m_poseBackDoor, GetPoseParameter( m_poseBackDoor ) * 0.65f + m_flHatchLevel * 0.35f );
	SetPoseParameter( m_poseGear, GetPoseParameter( m_poseGear ) * 0.65f + m_flGearLevel * 0.35f );

	float flNacelle = 0;
	if ( m_iOspreyState == OSPREY_STATE_DEPLOYING || m_iOspreyState == OSPREY_STATE_RETREATING )
	{
		if ( GetAbsVelocity().Length() / GetMaxSpeed() > 0.6f )
			flNacelle = 45;
	}

	SetPoseParameter( m_poseNacelleL, GetPoseParameter( m_poseNacelleL ) * 0.85f + flNacelle * 0.15f );
	SetPoseParameter( m_poseNacelleR, GetPoseParameter( m_poseNacelleR ) * 0.85f + flNacelle * 0.15f );
}

//-----------------------------------------------------------------------------
inline bool CNPC_Osprey::KeyValue( const char *szKeyName, const char *szValue )
{
	if ( FStrEq( szKeyName, "NPCTemplate1" ) || FStrEq( szKeyName, "NPCTemplate2" ) ||
		FStrEq( szKeyName, "NPCTemplate3" ) || FStrEq( szKeyName, "NPCTemplate4" ) ||
		FStrEq( szKeyName, "NPCTemplate5" ) || FStrEq( szKeyName, "NPCTemplate6" ) ||
		FStrEq( szKeyName, "NPCTemplate7" ) || FStrEq( szKeyName, "NPCTemplate8" ) )
	{
		string_t iszTemplate;
		iszTemplate = AllocPooledString( szValue );
		if ( m_GruntRoster.Count() < 8 && iszTemplate != NULL_STRING )
		{
			CGruntList grunt;
			grunt.sTemplateData = NULL_STRING;
			grunt.sTemplateName = iszTemplate;
			m_GruntRoster.AddToTail( grunt );
		}

		return true;
	}

	return BaseClass::KeyValue( szKeyName, szValue );
}

//-----------------------------------------------------------------------------
inline void CNPC_Osprey::GetFaceDirection( Vector &vecPitchDir, Vector &vecYawDir, Vector &vecRollDir )
{
	if ( GetCurrentTarget() )
	{
		if ( m_iOspreyState == OSPREY_STATE_WAITING || ( m_iOspreyState == OSPREY_STATE_RAPPELLING || PathTrackForceAngles() ) )
		{
			if ( m_iOspreyState == OSPREY_STATE_WAITING || PathTrackForceAngles() )
				AngleVectors( GetCurrentTarget()->GetAbsAngles(), &vecYawDir );
			else
				AngleVectors( GetAbsAngles(), &vecYawDir );
			vecYawDir.NormalizeInPlace();
			vecPitchDir.Init();
			vecRollDir.Init();
			return;
		}
	}

	BaseClass::GetFaceDirection( vecPitchDir, vecYawDir, vecRollDir );
}

//-----------------------------------------------------------------------------
#ifndef _MSC_VER
inline
#endif
bool CNPC_Osprey::IsReadyToDeploy()
{
	int nMissing = 0;
	for ( int i = 0; i < m_GruntRoster.Count(); i++ )
	{
		if ( m_GruntRoster[i].sTemplateData != NULL_STRING )
		{
			if ( !m_GruntRoster[i].Entity || !m_GruntRoster[i].Entity->IsAlive() )
			{
				nMissing++;
			}
		}
		else
		{
			m_GruntRoster.FastRemove( i-- );
		}
	}

	// Two ropes, so it wants two grunts. With a single template it never gets ready.
	return nMissing >= 2;
}

#ifndef _MSC_VER
inline
#endif
void CNPC_Osprey::CalculateReinforcements()
{
	m_ReinforcementIndex.Purge();
	for ( int i = 0; i < m_GruntRoster.Count(); i++ )
	{
		if ( m_GruntRoster[i].sTemplateData != NULL_STRING )
		{
			if ( !m_GruntRoster[i].Entity.Get() || !m_GruntRoster[i].Entity->IsAlive() )
			{
				m_ReinforcementIndex.AddToTail( i );
			}
		}
		else
		{
			m_GruntRoster.FastRemove( i-- );
		}
	}
}

inline void CNPC_Osprey::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_OSPREY_DORMANT:
		if ( IsReadyToDeploy() )
		{
			m_iOspreyState = OSPREY_STATE_DEPLOYING;
			m_OnReadyToBegin.FireOutput( NULL, this );
		}
		TaskComplete();
		return;

	case TASK_OSPREY_LEVELOUT:
		return;

	case TASK_OSPREY_RAPPEL:
		ComputeRandomOffset();
		return;

	case TASK_OSPREY_CALCULATE_REINFORCEMENTS:
		CalculateReinforcements();
		TaskComplete();
		return;

	case TASK_OSPREY_OPEN_HATCH:
		m_flHatchLevel = 100;
		TaskComplete();
		return;

	case TASK_OSPREY_RETURN:
		m_flGearLevel = 100;
		m_flHatchLevel = 0;
		m_iOspreyState = OSPREY_STATE_RETREATING;
		m_OnReadyToRetreat.FireOutput( NULL, this );
		TaskComplete();
		return;

	default:
		BaseClass::StartTask( pTask );
		return;
	}
}

//-----------------------------------------------------------------------------
inline void CNPC_Osprey::GetAngleLimits( float &flPitch, float &flYaw, float &flRoll )
{
	BaseClass::GetAngleLimits( flPitch, flYaw, flRoll );

	if ( HasSpawnFlags( SF_OSPREY_NO_WOBBLE ) )
		return;

	flPitch += OspreySinWave( RemapVal( GetHealth(), 0, GetMaxHealth(), 4.0f, 0.8f ), 2.0f );
	flYaw += OspreySinWave( RemapVal( GetHealth(), 0, GetMaxHealth(), 2.0f, 0.8f ), 1.0f );
	flRoll += OspreyCosWave( RemapVal( GetHealth(), 0, GetMaxHealth(), 5.0f, 0.8f ), 0.5f );
}

//-----------------------------------------------------------------------------
inline void CNPC_Osprey::Event_Killed( const CTakeDamageInfo &info )
{
	TaskFail( "Dead" );
	m_iOspreyState = OSPREY_STATE_DEAD;

#ifdef _MSC_VER
	inputdata_t inputdata;
	InputKillRappelingGrunts( inputdata );
#else
	for ( unsigned int i = 0; (int)i < m_GruntRoster.Count(); i++ )
	{
		if ( m_GruntRoster[i].Entity && m_GruntRoster[i].Entity->IsAlive() && !( m_GruntRoster[i].Entity->GetFlags() & FL_ONGROUND ) )
		{
			CTakeDamageInfo killInfo( this, this, m_GruntRoster[i].Entity->GetHealth(), DMG_GENERIC );
			CalculateMeleeDamageForce( &killInfo, GetAbsVelocity(), GetAbsOrigin() );
			m_GruntRoster[i].Entity->TakeDamage( killInfo );
		}
	}
#endif

	BaseClass::Event_Killed( info );
}

//-----------------------------------------------------------------------------
CAI_BaseNPC *CNPC_Osprey::SpawnNextGrunt()
{
	for ( int i = 0; i < m_ReinforcementIndex.Count(); i++ )
	{
		int iGrunt = m_ReinforcementIndex[i];
		if ( !m_GruntRoster.IsValidIndex( iGrunt ) )
			continue;

		if ( m_GruntRoster[iGrunt].Entity && m_GruntRoster[iGrunt].Entity->IsAlive() )
			continue;

		if ( m_GruntRoster[iGrunt].sTemplateData != NULL_STRING )
		{
			CBaseEntity *pEntity = NULL;
			MapEntity_ParseEntity( pEntity, STRING( m_GruntRoster[iGrunt].sTemplateData ), NULL );
			m_GruntRoster[iGrunt].Entity = dynamic_cast< CAI_BaseNPC * >( pEntity );
		}

		m_ReinforcementIndex.FastRemove( i );
		i--;

		if ( m_GruntRoster[iGrunt].Entity )
			return m_GruntRoster[iGrunt].Entity;
	}

	return NULL;
}

//-----------------------------------------------------------------------------
inline void CNPC_Osprey::RunTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_OSPREY_LEVELOUT:
		{
			Vector vecForward;
			AngleVectors( GetLocalAngles(), &vecForward );

			float flYawDiff = 0;
			// These are parts of a direction (-1 to 1), not angles, so the pitch and roll checks below always pass.
			float flPitchDiff = fabs( AngleDiff( 0, vecForward.x ) );
			float flRollDiff = fabs( AngleDiff( 0, vecForward.z ) );

			if ( ( m_iOspreyState == OSPREY_STATE_WAITING || PathTrackForceAngles() ) && GetCurrentTarget() )
			{
				Vector vecTargetForward;
				AngleVectors( GetCurrentTarget()->GetAbsAngles(), &vecTargetForward );
				flYawDiff = fabs( AngleDiff( vecTargetForward.y, vecForward.y ) );
			}

			if ( GetAbsVelocity().Length() <= 50 && flYawDiff <= 1 && flPitchDiff <= 1 && flRollDiff <= 1 && pTask->flTaskData > m_flIdealDistance )
			{
				if ( m_iOspreyState == OSPREY_STATE_WAITING )
				{
					SetAbsVelocity( vec3_origin );
					SetLocalAngularVelocity( vec3_angle );
				}

				TaskComplete();
			}
		}
		return;

	case TASK_OSPREY_RAPPEL:
		{
			bool bLeftFree = !IsGruntRappelling( 0 );
			bool bRightFree = !IsGruntRappelling( 1 );

			if ( !bLeftFree && !bRightFree )
				return;

			// Nobody left to send, but the task waits until the last one is off the rope.
			if ( !( bLeftFree && bRightFree ) && m_ReinforcementIndex.Count() <= 0 )
				return;

			CAI_BaseNPC *pGrunt = SpawnNextGrunt();
			if ( !pGrunt )
				break;

			bool bUseLeft = bLeftFree && !bRightFree;
			m_hCurrentGrunts[ bUseLeft ? 0 : 1 ] = pGrunt;

			for ( int j = 0; j < m_BoneFollowerManager.GetNumBoneFollowers(); j++ )
			{
				PhysDisableEntityCollisions( m_BoneFollowerManager.GetBoneFollower( j )->hFollower, pGrunt );
			}

			Vector vecForward, vecRight, vecUp;
			GetVectors( &vecForward, &vecRight, &vecUp );

			int iAttachment = LookupAttachment( bUseLeft ? "left" : "right" );
			Vector vecAttachment;
			GetAttachment( iAttachment, vecAttachment );
			VectorMA( vecAttachment, -88.0f, vecUp, vecAttachment );

			variant_t value;
			if ( m_hRappelTarget )
			{
				value.SetFloat( fabs( vecAttachment.z - m_hRappelTarget->GetAbsOrigin().z ) );
				pGrunt->AcceptInput( "RopeLength", this, this, value, 0 );
			}

			value.SetInt( iAttachment );
			pGrunt->AcceptInput( "RappelAttachment", this, this, value, 0 );

			// Corpses of its grunts always fade, whatever the template says.
			pGrunt->AddSpawnFlags( SF_NPC_FADE_CORPSE );
			pGrunt->SetAbsOrigin( vecAttachment );
			pGrunt->SetEnemy( GetEnemy() );
			pGrunt->AddFlag( FL_FLY );
			pGrunt->SetAbsAngles( QAngle( 0, UTIL_AngleMod( CalcIdealYaw( -vecForward ) ), 0 ) );
			pGrunt->SetOwnerEntity( this );
			pGrunt->SetGroundEntity( NULL );
			pGrunt->RemoveSpawnFlags( SF_NPC_TEMPLATE );
			pGrunt->RemoveSpawnFlags( SF_NPC_FALL_TO_GROUND );
			pGrunt->KeyValue( "waitingtorappel", "1" );
			pGrunt->SetCollisionGroup( COLLISION_GROUP_NPC_SCRIPTED );
			DispatchSpawn( pGrunt );
			pGrunt->Activate();
			pGrunt->BeginRappel();
			return;
		}
		break;

	default:
		BaseClass::RunTask( pTask );
		return;
	}

	TaskComplete();
}
