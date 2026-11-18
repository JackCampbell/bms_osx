//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: HECU V-22 Osprey. Flies in along a path, lowers grunts on ropes and leaves.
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
#include "particle_parse.h"
#include "props.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define OSPREY_MODEL	"models/props_vehicles/osprey.mdl"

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

	EHANDLE		Entity;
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

	CNPC_Osprey() : CAI_BaseHelicopter( "npc_sounds_osprey.HoverLoop" )
	{
		m_iOspreyState = OSPREY_STATE_WAITING;
	}

	virtual void	Spawn();
	virtual void	Precache();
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
	enum
	{
		SCHED_OSPREY_DORMANT = LAST_SHARED_SCHEDULE,
		SCHED_OSPREY_UNUSED,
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
	float			m_flGearLevel;
	EHANDLE			m_hCurrentGrunts[2];
	EHANDLE			m_hRappelTarget;
};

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

//-----------------------------------------------------------------------------
void CNPC_Osprey::UpdateEfficiency( bool bInPVS )
{
	SetEfficiency( GetSleepState() != AISS_AWAKE ? AIE_DORMANT : AIE_NORMAL );
	SetMoveEfficiency( AIME_NORMAL );
}

//-----------------------------------------------------------------------------
CBaseEntity *CNPC_Osprey::GetCurrentTarget()
{
	return GetDestPathTarget();
}

//-----------------------------------------------------------------------------
int CNPC_Osprey::SelectSchedule()
{
	if ( m_iOspreyState == OSPREY_STATE_WAITING )
		return SCHED_OSPREY_DORMANT;

	if ( m_iOspreyState == OSPREY_STATE_RAPPELLING )
		return SCHED_OSPREY_RAPPEL;

	return SCHED_IDLE_STAND;
}

//-----------------------------------------------------------------------------
void CNPC_Osprey::InputWaitHereTillReady( inputdata_t &inputdata )
{
	if ( IsAlive() )
	{
		m_iOspreyState = OSPREY_STATE_WAITING;
	}
}

//-----------------------------------------------------------------------------
void CNPC_Osprey::InputBeginRappelling( inputdata_t &inputdata )
{
	if ( IsAlive() )
	{
		m_iOspreyState = OSPREY_STATE_RAPPELLING;
	}
}

//-----------------------------------------------------------------------------
void CNPC_Osprey::Precache()
{
	PrecacheParticleSystem( "osprey_smoke_propeller" );
	PrecacheParticleSystem( "osprey_smoke_center" );

	PropBreakablePrecacheAll( MAKE_STRING( OSPREY_MODEL ) );

	for ( int i = 0; i < m_GruntRoster.Count(); i++ )
	{
		if ( m_GruntRoster[i].sTemplateName != NULL_STRING && m_GruntRoster[i].sTemplateData == NULL_STRING )
		{
			m_GruntRoster[i].sTemplateData = Templates_FindByTargetName( STRING( m_GruntRoster[i].sTemplateName ) );
		}
	}

	BaseClass::Precache();
}

//-----------------------------------------------------------------------------
void CNPC_Osprey::IntializeBoneController()
{
	m_BoneFollowerManager.InitBoneFollowers( this, ARRAYSIZE( pFollowerBoneNames ), pFollowerBoneNames );
}

//-----------------------------------------------------------------------------
void CNPC_Osprey::Spawn()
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
void CNPC_Osprey::TraceAttack( const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr, CDmgAccumulator *pAccumulator )
{
	if ( info.GetDamageType() & DMG_BLAST )
	{
		if ( ptr->hitgroup == 1 )
		{
			DispatchParticleEffect( "osprey_smoke_propeller", PATTACH_POINT_FOLLOW, this, "propeller_right" );
		}
		else if ( ptr->hitgroup == 2 )
		{
			DispatchParticleEffect( "osprey_smoke_propeller", PATTACH_POINT_FOLLOW, this, "propeller_left" );
		}
		else
		{
			Vector vecRight;
			AngleVectors( GetAbsAngles(), NULL, &vecRight, NULL );
			DispatchParticleEffect( "heli_smoke_small", PATTACH_POINT_FOLLOW, this, DotProduct( vecRight, vecDir ) < 0 ? "fuel_left" : "fuel_right" );
			DispatchParticleEffect( "osprey_smoke_center", PATTACH_POINT_FOLLOW, this, "center" );
		}
	}

	BaseClass::TraceAttack( info, vecDir, ptr, pAccumulator );
}

//-----------------------------------------------------------------------------
void CNPC_Osprey::InputKillRappelingGrunts( inputdata_t &inputdata )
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
void CNPC_Osprey::InputRemoveGrunts( inputdata_t &inputdata )
{
	for ( int i = 0; i < m_GruntRoster.Count(); i++ )
	{
		if ( m_GruntRoster[i].Entity && m_GruntRoster[i].Entity->IsAlive() )
		{
			UTIL_Remove( m_GruntRoster[i].Entity );
			m_GruntRoster[i].Entity = NULL;
		}
	}

	m_GruntRoster.RemoveAll();
}

//-----------------------------------------------------------------------------
bool CNPC_Osprey::CreateComponents()
{
	bool bResult = BaseClass::CreateComponents();
	if ( bResult )
	{
		m_RotorWash.SetRadius( 512 );
		m_RotorWash.SetPushForce( 40, 80 );
	}

	return bResult;
}

//-----------------------------------------------------------------------------
void CNPC_Osprey::ComputeIdealAcceleration( Vector &vecAccel )
{
	Vector vecIdeal = m_vecIdealDirection * m_flIdealDistance;

	vecAccel.Init();

	if ( m_iOspreyState != OSPREY_STATE_WAITING && ( !GetTask() || GetTask()->iTask <= TASK_OSPREY_OPEN_HATCH ) && !PathTrackForceAngles() )
	{
		vecAccel += vecIdeal * 2.0f;
		vecAccel -= GetAbsVelocity();
		return;
	}

	vecAccel = ( vecIdeal - GetAbsVelocity() ) * 2.0f;
}

//-----------------------------------------------------------------------------
void CNPC_Osprey::StartUp()
{
	SetBodygroup( FindBodygroupByName( "props_2d" ), 1 );
	SetBodygroup( FindBodygroupByName( "props_3d" ), 1 );

	BaseClass::StartUp();
}

//-----------------------------------------------------------------------------
void CNPC_Osprey::ComputeRandomOffset()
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
void CNPC_Osprey::InputRappelToTarget( inputdata_t &inputdata )
{
	m_hRappelTarget = gEntList.FindEntityByName( NULL, inputdata.value.String(), this, inputdata.pActivator, inputdata.pCaller );

	for ( int i = 0; i < 2; i++ )
	{
		if ( m_hCurrentGrunts[i] && m_hCurrentGrunts[i]->IsAlive() )
		{
			Vector vecAttachment;
			GetAttachment( LookupAttachment( i == 0 ? "left" : "right" ), vecAttachment );

			variant_t value;
			value.SetFloat( fabs( vecAttachment.z - m_hRappelTarget->GetAbsOrigin().z ) );
			m_hCurrentGrunts[i]->AcceptInput( "RopeLength", this, this, value, 0 );
		}
	}
}

//-----------------------------------------------------------------------------
void CNPC_Osprey::PopulatePoseParameters()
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
void CNPC_Osprey::SetPoses( const float &flInterval )
{
	SetPoseParameter( m_poseRudderR, RemapVal( GetLocalAngularVelocity().y, -30, 30, 25, -25 ) + sin( ( gpGlobals->curtime + 1.0f ) * 3.0f ) * 4.0f );
	SetPoseParameter( m_poseRudderM, RemapVal( GetLocalAngularVelocity().x, -10, 10, 25, -25 ) + sin( ( gpGlobals->curtime + 1.0f ) * 4.0f ) * 2.0f );
	SetPoseParameter( m_poseRudderL, RemapVal( GetLocalAngularVelocity().y, -30, 30, 25, -25 ) + cos( ( gpGlobals->curtime + 1.0f ) * 3.0f ) * 4.0f );

	float flRoll = SimpleSplineRemapVal( GetLocalAngularVelocity().z, -25, 25, 10, -10 );
	float flClimb = SimpleSplineRemapVal( GetAbsVelocity().z, -50, 50, 15, -15 );

	float flWingFlapR = RemapVal( flRoll + flClimb + 25.0f + sin( ( gpGlobals->curtime + 1.0f ) * 4.0f ) * 1.5f, 0, 50, -15, 15 ) * 0.6f + GetPoseParameter( m_poseWingFlapR ) * 0.4f;
	float flWingFlapL = RemapVal( flClimb + 25.0f - flRoll + cos( ( gpGlobals->curtime + 1.0f ) * 4.0f ) * 1.5f, 0, 50, -15, 15 ) * 0.6f + GetPoseParameter( m_poseWingFlapL ) * 0.4f;
	SetPoseParameter( m_poseWingFlapR, flWingFlapR );
	SetPoseParameter( m_poseWingFlapL, flWingFlapL );

	SetPoseParameter( m_poseSideDoor, 100 );
	SetPoseParameter( m_poseBackDoor, GetPoseParameter( m_poseBackDoor ) * 0.65f + m_flHatchLevel * 0.35f );
	SetPoseParameter( m_poseGear, GetPoseParameter( m_poseGear ) * 0.65f + m_flGearLevel * 0.35f );

	float flNacelle = 0;
	if ( ( m_iOspreyState == OSPREY_STATE_DEPLOYING || m_iOspreyState == OSPREY_STATE_RETREATING ) && GetAbsVelocity().Length() / GetMaxSpeed() > 0.6f )
	{
		flNacelle = 45;
	}

	SetPoseParameter( m_poseNacelleL, GetPoseParameter( m_poseNacelleL ) * 0.85f + flNacelle * 0.15f );
	SetPoseParameter( m_poseNacelleR, GetPoseParameter( m_poseNacelleR ) * 0.85f + flNacelle * 0.15f );
}

//-----------------------------------------------------------------------------
bool CNPC_Osprey::KeyValue( const char *szKeyName, const char *szValue )
{
	if ( FStrEq( szKeyName, "NPCTemplate1" ) || FStrEq( szKeyName, "NPCTemplate2" ) ||
		FStrEq( szKeyName, "NPCTemplate3" ) || FStrEq( szKeyName, "NPCTemplate4" ) ||
		FStrEq( szKeyName, "NPCTemplate5" ) || FStrEq( szKeyName, "NPCTemplate6" ) ||
		FStrEq( szKeyName, "NPCTemplate7" ) || FStrEq( szKeyName, "NPCTemplate8" ) )
	{
		string_t iszTemplate = AllocPooledString( szValue );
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
void CNPC_Osprey::GetFaceDirection( Vector &vecPitchDir, Vector &vecYawDir, Vector &vecRollDir )
{
	if ( GetCurrentTarget() && ( m_iOspreyState == OSPREY_STATE_WAITING || m_iOspreyState == OSPREY_STATE_RAPPELLING || PathTrackForceAngles() ) )
	{
		if ( m_iOspreyState == OSPREY_STATE_WAITING || PathTrackForceAngles() )
		{
			AngleVectors( GetCurrentTarget()->GetAbsAngles(), &vecYawDir );
		}
		else
		{
			AngleVectors( GetAbsAngles(), &vecYawDir );
		}

		VectorNormalize( vecYawDir );
		vecPitchDir.Init();
		vecRollDir.Init();
		return;
	}

	if ( GetCurrentTarget() )
	{
		vecYawDir = GetCurrentTarget()->GetAbsOrigin() - GetAbsOrigin();
	}
	else
	{
		vecYawDir = m_vecIdealDirection;
	}

	VectorNormalize( vecYawDir );

	vecPitchDir = GetAbsVelocity();
	VectorNormalize( vecPitchDir );
	vecRollDir = vecPitchDir;

	if ( GetCurrentTarget() && GetAbsOrigin().z > GetCurrentTarget()->GetAbsOrigin().z )
	{
		vecPitchDir = -vecPitchDir;
	}
}

//-----------------------------------------------------------------------------
void CNPC_Osprey::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_OSPREY_DORMANT:
		{
			int nMissing = 0;
			for ( int i = 0; i < m_GruntRoster.Count(); i++ )
			{
				if ( m_GruntRoster[i].sTemplateData == NULL_STRING )
				{
					m_GruntRoster.FastRemove( i );
					i--;
					continue;
				}

				if ( !m_GruntRoster[i].Entity || !m_GruntRoster[i].Entity->IsAlive() )
				{
					nMissing++;
				}
			}

			if ( nMissing > 1 )
			{
				m_iOspreyState = OSPREY_STATE_DEPLOYING;
				m_OnReadyToBegin.FireOutput( NULL, this );
			}
		}
		break;

	case TASK_OSPREY_LEVELOUT:
		return;

	case TASK_OSPREY_CALCULATE_REINFORCEMENTS:
		m_ReinforcementIndex.RemoveAll();
		for ( int i = 0; i < m_GruntRoster.Count(); i++ )
		{
			if ( m_GruntRoster[i].sTemplateData == NULL_STRING )
			{
				m_GruntRoster.FastRemove( i );
				i--;
				continue;
			}

			if ( !m_GruntRoster[i].Entity || !m_GruntRoster[i].Entity->IsAlive() )
			{
				m_ReinforcementIndex.AddToTail( i );
			}
		}
		break;

	case TASK_OSPREY_OPEN_HATCH:
		m_flHatchLevel = 100;
		break;

	case TASK_OSPREY_RAPPEL:
		ComputeRandomOffset();
		return;

	case TASK_OSPREY_RETURN:
		m_flGearLevel = 100;
		m_flHatchLevel = 0;
		m_iOspreyState = OSPREY_STATE_RETREATING;
		m_OnReadyToRetreat.FireOutput( NULL, this );
		break;

	default:
		BaseClass::StartTask( pTask );
		return;
	}

	TaskComplete();
}

//-----------------------------------------------------------------------------
void CNPC_Osprey::GetAngleLimits( float &flPitch, float &flYaw, float &flRoll )
{
	BaseClass::GetAngleLimits( flPitch, flYaw, flRoll );
}

//-----------------------------------------------------------------------------
void CNPC_Osprey::Event_Killed( const CTakeDamageInfo &info )
{
	TaskFail( "Dead" );
	m_iOspreyState = OSPREY_STATE_DEAD;

	for ( int i = 0; i < m_GruntRoster.Count(); i++ )
	{
		if ( m_GruntRoster[i].Entity && m_GruntRoster[i].Entity->IsAlive() && !( m_GruntRoster[i].Entity->GetFlags() & FL_ONGROUND ) )
		{
			CTakeDamageInfo killInfo( this, this, m_GruntRoster[i].Entity->GetHealth(), DMG_GENERIC );
			CalculateMeleeDamageForce( &killInfo, GetAbsVelocity(), GetAbsOrigin() );
			m_GruntRoster[i].Entity->TakeDamage( killInfo );
		}
	}

	BaseClass::Event_Killed( info );
}

//-----------------------------------------------------------------------------
void CNPC_Osprey::RunTask( const Task_t *pTask )
{
	BaseClass::RunTask( pTask );
}
