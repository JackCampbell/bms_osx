//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Drives an NPC from a behaviour tree file instead of SelectSchedule. Used by npc_xontroller,
//			npc_xen_grunt and npc_hecu_marine.
//
// THE FILE. ai/<classname>.txt, or the map key "mainbehaviortreename". Read when the NPC spawns, so the attack
// order, pauses and chances can be changed without compiling. Only the first block inside the root block counts:
//	"Root" { "Selector" {
//		"Interrupter" { "CheckAgainst" "COND_HEAVY_DAMAGE COND_NEW_ENEMY" "ClearOnInterrupted" "COND_HEAVY_DAMAGE"
//			"Sequence" {
//				"Task" { "ID" "TASK_CHECK_HAS_CONDITION" "Data" "Condition:COND_CAN_RANGE_ATTACK1" }
//				"Task" { "ID" "TASK_WAIT" "Data" "1.5" } } } } }
//
// NODES. Each one ends with success or failure, or keeps running into the next think.
//	Sequence		children in order, stops at the first failure
//	Selector		children in order, stops at the first that doesn't fail
//	Interrupter		fails and stops its child as soon as one of the CheckAgainst conditions is set
//	Cooldown		fails for "TimeValue" seconds after its child last ended, also when the child failed
//	TimeLimit		fails and stops its child after "TimeValue" seconds
//	Repeater		runs its child "RepeatValue" times, -1 is forever, missing or 0 is never
//	RepeatUntilFail	runs its child until it fails, then fails itself
//	Succeeder, Inverter		turn the child's result into success, or into the opposite
//	Tree			"Path" names another tree file to use here
//	Task			runs the NPC task "ID" with "Data" (see TraverseKeyValuesNode for the kinds of data)
//
// RUNNING. Every think (0.1 s) the tree continues at the node that was still running. Earlier children of a Selector are
// not tried again meanwhile, so wrap anything that must give way in an Interrupter. When the top node ends, the
// tree starts over on the next think.
//
// LIMITS. 16 children for a Sequence or Selector, one for all others; more are dropped without a message. An
// unknown node name is dropped silently too, an unknown task or condition only prints a developer message.
//
// Normal schedules still run while the NPC sleeps or is in a scripted sequence, see RunAI.
//
//=============================================================================//

#ifndef AI_BEHAVIORTREEHOST_H
#define AI_BEHAVIORTREEHOST_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_basenpc.h"
#include "ai_task.h"
#include "utlvector.h"
#include "saverestore_utlvector.h"
#include "behaviortreenode_base.h"
#include "behaviortreenode_decorator_base.h"
#include "behaviortreenode_saverestoreoperations.h"
#include "behaviortreenode_sequence.h"
#include "behaviortreenode_selector.h"
#include "behaviortreenode_npc_interrupter.h"
#include "behaviortreenode_cooldown.h"
#include "behaviortreenode_succeeder.h"
#include "behaviortreenode_inverter.h"
#include "behaviortreenode_repeater.h"
#include "behaviortreenode_repeatuntilfail.h"
#include "behaviortreenode_timelimit.h"
#include "ai_behavior_assault.h"
#include "ai_hint.h"
#include "ai_navigator.h"
#include "KeyValues.h"
#include "filesystem.h"

//-----------------------------------------------------------------------------
// The part an NPC class derives from: it runs the tree and answers its tasks. Tasks added in a derived class or in
// CAI_BaseNPC work in the file as well, by name.
//
//-----------------------------------------------------------------------------
// LoadMainBehaviorTreeScript names the root node before its definition below. MSVC parses the template lazily; GCC
// needs the declaration at this point.
template < class HOST >
class CBehaviorTreeNodeNPCRootBase;

template < class BASE_NPC >
class CAI_BehaviorTreeHost : public BASE_NPC
{
public:
	typedef BASE_NPC BaseClass;
	typedef CAI_BehaviorTreeHost< BASE_NPC > ThisClass;

	DECLARE_DATADESC();

	// Tasks a behavior tree "Task" node can run on any host (names from GetTaskID)
	enum
	{
		// CHECK tasks end at once with success or failure. SECONDARY memory is 32 free flags for the tree's own use, its
		// data is the bit number 0-31. RANDOM_CHANCE takes 0 to 1.
		TASK_CHECK_HAS_CONDITION = BaseClass::NEXT_TASK,
		TASK_SET_CONDITION,
		TASK_CLEAR_CONDITION,
		TASK_CHECK_HAS_MEMORY,
		TASK_CHECK_HAS_SECONDARY_MEMORY,
		TASK_REMEMBER_SECONDARY,
		TASK_FORGET_SECONDARY,
		TASK_RANDOM_CHANCE,
		TASK_RESET_TO_MAIN_BEHAVIOR_TREE,				// the only way out of a second tree
		TASK_CHECK_IS_ASSAULTING,
		TASK_GET_PATH_TO_RALLY_POINT,
		TASK_HIT_RALLY_POINT,
		TASK_WAIT_FOR_RALLY_POINT_DELAY,
		TASK_TRAVERSE_RALLY_POINT,
		TASK_GET_PATH_TO_ASSAULT_POINT,
		TASK_HIT_ASSAULT_POINT,
		TASK_WAIT_FOR_ASSAULT_POINT_TIMEOUT,
		TASK_TRAVERSE_ASSAULT_POINT,
		TASK_GET_PATH_TO_CONTROL_POINT,					// random one of the points from the ControlPointSet input
		TASK_CAPABILITIES_ADD,
		TASK_CAPABILITIES_REMOVE,
		TASK_CAPABILITIES_CHECK_HAVE,

		NEXT_TASK,
	};

	CAI_BehaviorTreeHost();

	virtual void	Spawn( void );
	virtual void	Event_Killed( const CTakeDamageInfo &info );
	virtual void	RunAI( void );
	void			TerminateBehaviorTree( void );
	string_t		GetMainBehaviorTreeName() const;
	string_t		GetAssaultBehaviorTreeName() const;
	// Stops the main tree and runs this one instead, over and over, until it runs TASK_RESET_TO_MAIN_BEHAVIOR_TREE.
	void			SwitchToSecondaryBehaviorTreeScript( KeyValues *pKeyValues );
	void			SwitchToSecondaryBehaviorTreeScript( const char *pszFile )
	{
		KeyValues *pKeyValues = new KeyValues( pszFile );
		if ( pKeyValues->LoadFromFile( filesystem, pszFile, "GAME" ) )
		{
			SwitchToSecondaryBehaviorTreeScript( pKeyValues );
		}
		pKeyValues->deleteThis();
	}
	void			LoadMainBehaviorTreeScript( const char *pszFile )
	{
		KeyValues *pKeyValues = new KeyValues( pszFile );
		if ( pKeyValues->LoadFromFile( filesystem, pszFile, "GAME" ) )
		{
			CBehaviorTreeNodeNPCRootBase<ThisClass> *pRoot = static_cast< CBehaviorTreeNodeNPCRootBase<ThisClass> * >( (CBehaviorTreeNodeBase *)m_pRootBehaviorTreeNode );
			pRoot->SetChildNode( pRoot->TraverseKeyValuesNode( pKeyValues->GetFirstTrueSubKey() ) );
			this->SetSchedule( SCHED_IDLE_STAND );
		}
		pKeyValues->deleteThis();
	}
	static int		GetTaskID( const char *pszTaskName );
	virtual void	StartTask( const Task_t *pTask );

	virtual void	RunTask( const Task_t *pTask );

	virtual const Task_t *GetTask( void )
	{
		return m_bScriptedScheduleOverride ? BaseClass::GetTask() : &m_savedWrappedTask;
	}

	virtual void	TaskFail( AI_TaskFailureCode_t code )
	{
		this->EndTaskOverlay();
		SetCondition( COND_TASK_FAILED );
		this->Forget( bits_MEMORY_TURNING );
		m_iSavedTaskStatus = BEHAVIOR_FAILURE;
	}

	virtual void	TaskComplete( bool fIgnoreSetFailedCondition = false )
	{
		this->EndTaskOverlay();
		m_iSavedTaskStatus = BEHAVIOR_FAILURE;
		if ( fIgnoreSetFailedCondition || !HasCondition( COND_TASK_FAILED ) )
		{
			m_iSavedTaskStatus = BEHAVIOR_SUCCESS;
			this->SetTaskStatus( TASKSTATUS_COMPLETE );
		}
	}

	virtual float	GetTimeTaskStarted() const						{ return m_flTimeTaskStarted; }
	virtual void	SetCondition( int iCondition )					{ BaseClass::SetCondition( iCondition ); }
	virtual bool	HasCondition( int iCondition )					{ return BaseClass::HasCondition( iCondition ); }

	virtual bool	HasCondition( int iCondition, bool bUseIgnoreConditions )
	{
		return BaseClass::HasCondition( iCondition, bUseIgnoreConditions ) || HasCondition( iCondition );
	}

	virtual void	ClearCondition( int iCondition )				{ BaseClass::ClearCondition( iCondition ); }

	virtual void	ClearConditions( int *pConditions, int nConditions )
	{
		for ( int i = 0; i < nConditions; i++ )
		{
			ClearCondition( pConditions[i] );
		}
	}

	virtual void	Wake( bool bFireOutput = true )
	{
		if ( this->GetSleepState() != AISS_AWAKE )
		{
			this->SetSchedule( SCHED_IDLE_STAND );
		}

		BaseClass::Wake( bFireOutput );
	}
	virtual void	SetScriptedScheduleIgnoreConditions( Interruptability_t interrupt );

	virtual bool	ScheduledMoveToGoalEntity( int scheduleType, CBaseEntity *pGoalEntity, Activity movementActivity )
	{
		m_bScheduledMoveToGoalEntity = BaseClass::ScheduledMoveToGoalEntity( scheduleType, pGoalEntity, movementActivity );
		return m_bScheduledMoveToGoalEntity;
	}

	virtual bool	ScheduledFollowPath( int scheduleType, CBaseEntity *pPathStart, Activity movementActivity )
	{
		m_bScheduledFollowPath = BaseClass::ScheduledFollowPath( scheduleType, pPathStart, movementActivity );
		return m_bScheduledFollowPath;
	}

	virtual bool	UpdateEnemyMemory( CBaseEntity *pEnemy, const Vector &position, CBaseEntity *pInformer = NULL )
	{
		// Trap: any news of an enemy counts as seeing it, also a position passed on by someone else.
		SetCondition( COND_SEE_ENEMY );
		return BaseClass::UpdateEnemyMemory( pEnemy, position, pInformer );
	}

	// These three run a Task node: start it, run it every think, clean up. String data only reaches classes that
	// override them (npc_xontroller), StartTask and RunTask never get it.
	virtual void	BehaviorTreeNodeInitialize( int iTaskId, float flTaskData, const string_t &strTaskData )
	{
		Task_t task = { iTaskId, flTaskData };
		m_iSavedTaskStatus = BEHAVIOR_RUNNING;
		m_flTimeTaskStarted = gpGlobals->curtime;
		m_savedWrappedTask = task;
		ClearCondition( COND_TASK_FAILED );
		this->SetTaskStatus( TASKSTATUS_RUN_MOVE_AND_TASK );

		StartTask( &task );

		if ( m_iSavedTaskStatus == BEHAVIOR_RUNNING )
		{
			this->StartTaskOverlay();
		}
	}

	virtual BehaviorResult_e BehaviorTreeNodeUpdate( int iTaskId, float flTaskData, const string_t &strTaskData )
	{
		BehaviorResult_e eResult = (BehaviorResult_e)m_iSavedTaskStatus;
		if ( eResult != BEHAVIOR_RUNNING )
			return eResult;

		Task_t task = { iTaskId, flTaskData };
		RunTask( &task );

		if ( m_iSavedTaskStatus == BEHAVIOR_RUNNING )
		{
			this->RunTaskOverlay();
		}

		return (BehaviorResult_e)m_iSavedTaskStatus;
	}

	virtual void	BehaviorTreeNodeShutdown( int iTaskId, float flTaskData, const string_t &strTaskData, BehaviorResult_e result )
	{
		this->EndTaskOverlay();
	}

	// Input "Assault": the targetname of an assault_rallypoint. Runs ai/<classname>_assault.txt, or the file in the
	// map key "assaultbehaviortreename". Without that file nothing happens.
	virtual void	InputAssault( inputdata_t &inputdata );
	virtual void	InputControlPointClear( inputdata_t &inputdata ) { m_controlPointsList.RemoveAll(); }

	bool			GetPathToCustomGoalEntity( CBaseEntity *pGoalEntity );
	virtual void	InputControlPointSet( inputdata_t &inputdata );

protected:
	Task_t							m_savedWrappedTask;				// +0x00
	int								m_iSavedTaskStatus;				// +0x08
	float							m_flTimeTaskStarted;			// +0x0c
	bool							m_bScriptedOverride;			// +0x10
	bool							m_bScheduledFollowPath;			// +0x11
	bool							m_bScheduledMoveToGoalEntity;	// +0x12
	bool							m_bScriptedScheduleOverride;	// +0x13
	int								m_iSecondaryMemory;				// +0x14
	CBehaviorTreeNodeSafePointer	m_pScriptBehaviorTreeNode;		// +0x18
	CBehaviorTreeNodeSafePointer	m_pRootBehaviorTreeNode;		// +0x1c
	CHandle<CRallyPoint>			m_hRallyPoint;					// +0x20
	CHandle<CAssaultPoint>			m_hAssaultPoint;				// +0x24
	CUtlVector< EHANDLE >			m_controlPointsList;			// +0x28
	string_t						m_behaviorTreeNameMain;			// +0x3c
	string_t						m_behaviorTreeNameAssault;		// +0x40
};

//-----------------------------------------------------------------------------
template < class BASE_NPC >
void CAI_BehaviorTreeHost<BASE_NPC>::RunTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_WAIT_FOR_RALLY_POINT_DELAY:
		{
			Task_t task;
			task.iTask = TASK_WAIT;
			task.flTaskData = m_hRallyPoint->m_flAssaultDelay;
			RunTask( &task );
		}
		break;

	case TASK_WAIT_FOR_ASSAULT_POINT_TIMEOUT:
		{
			Task_t task;
			task.iTask = TASK_WAIT;
			task.flTaskData = m_hAssaultPoint->m_flAssaultTimeout;
			RunTask( &task );
		}
		break;

	default:
		BaseClass::RunTask( pTask );
		break;
	}
}

//-----------------------------------------------------------------------------
template < class BASE_NPC >
bool CAI_BehaviorTreeHost<BASE_NPC>::GetPathToCustomGoalEntity( CBaseEntity *pGoalEntity )
{
	if ( pGoalEntity )
	{
		AI_NavGoal_t goal( pGoalEntity->GetAbsOrigin() );
		goal.pTarget = pGoalEntity;
		if ( !this->GetNavigator()->SetGoal( goal, AIN_CLEAR_PREVIOUS_STATE ) )
		{
			// No path to the point itself: go to the nearest node within 256 units of it.
			AI_NavGoal_t nearGoal( GOALTYPE_LOCATION_NEAREST_NODE, pGoalEntity->GetAbsOrigin(), AIN_DEF_ACTIVITY, 256 );
			if ( !this->GetNavigator()->SetGoal( nearGoal, AIN_CLEAR_PREVIOUS_STATE ) )
				return false;

			ClearCondition( COND_TASK_FAILED );
			this->GetNavigator()->SetArrivalDirection( pGoalEntity->GetAbsAngles() );
			return true;
		}

		this->GetNavigator()->SetArrivalDirection( pGoalEntity->GetAbsAngles() );
		return true;
	}

	return false;
}

//-----------------------------------------------------------------------------
template < class BASE_NPC >
void CAI_BehaviorTreeHost<BASE_NPC>::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_CAPABILITIES_ADD:
		this->CapabilitiesAdd( (int)pTask->flTaskData );
		TaskComplete();
		break;

	case TASK_CAPABILITIES_REMOVE:
		this->CapabilitiesRemove( (int)pTask->flTaskData );
		TaskComplete();
		break;

	case TASK_CAPABILITIES_CHECK_HAVE:
		{
			int iCap = (int)pTask->flTaskData;
			if ( this->CapabilitiesGet() & iCap )
				TaskComplete();
			else
				TaskFail( NO_TASK_FAILURE );
		}
		break;

	case TASK_CHECK_HAS_CONDITION:
		{
			int iCondition = (int)pTask->flTaskData;
			if ( HasCondition( iCondition, true ) || HasCondition( iCondition, false ) )
				TaskComplete();
			else
				TaskFail( NO_TASK_FAILURE );
		}
		break;

	case TASK_SET_CONDITION:
		SetCondition( (int)pTask->flTaskData );
		TaskComplete();
		break;

	case TASK_CLEAR_CONDITION:
		ClearCondition( (int)pTask->flTaskData );
		TaskComplete();
		break;

	case TASK_CHECK_HAS_MEMORY:
		if ( this->HasMemory( (int)pTask->flTaskData ) )
			TaskComplete();
		else
			TaskFail( NO_TASK_FAILURE );
		break;

	case TASK_CHECK_HAS_SECONDARY_MEMORY:
		{
			int iMask = 1 << (int)pTask->flTaskData;
			if ( ( m_iSecondaryMemory & iMask ) != 0 )
				TaskComplete();
			else
				TaskFail( NO_TASK_FAILURE );
		}
		break;

	case TASK_REMEMBER_SECONDARY:
		m_iSecondaryMemory |= ( 1 << (int)pTask->flTaskData );
		TaskComplete();
		break;

	case TASK_FORGET_SECONDARY:
		m_iSecondaryMemory &= ~( 1 << (int)pTask->flTaskData );
		TaskComplete();
		break;

	case TASK_RANDOM_CHANCE:
		if ( RandomFloat( 0.0f, 1.0f ) <= pTask->flTaskData )
			TaskComplete();
		else
			TaskFail( NO_TASK_FAILURE );
		break;

	case TASK_RESET_TO_MAIN_BEHAVIOR_TREE:
		m_bScriptedOverride = false;
		TaskComplete();
		break;

	case TASK_CHECK_IS_ASSAULTING:
		if ( m_hRallyPoint || m_hAssaultPoint )
			TaskComplete();
		else
			TaskFail( NO_TASK_FAILURE );
		break;

	case TASK_GET_PATH_TO_RALLY_POINT:
		if ( GetPathToCustomGoalEntity( m_hRallyPoint ) )
			TaskComplete();
		else
			TaskFail( NO_TASK_FAILURE );
		break;

	case TASK_HIT_RALLY_POINT:
		if ( m_hRallyPoint )
		{
			// Retail passes 1000 / 1001 (stock SENTENCE_BASE_BEHAVIOR_INDEX before standoff's 1300 offset)
			this->SpeakSentence( 1000 );
			m_hRallyPoint->m_OnArrival.FireOutput( this, m_hRallyPoint );
			TaskComplete();
		}
		else
		{
			TaskFail( NO_TASK_FAILURE );
		}
		break;

	case TASK_WAIT_FOR_RALLY_POINT_DELAY:
		if ( m_hRallyPoint )
		{
			Task_t task;
			task.iTask = TASK_WAIT;
			task.flTaskData = m_hRallyPoint->m_flAssaultDelay;
			StartTask( &task );
		}
		else
		{
			TaskFail( NO_TASK_FAILURE );
		}
		break;

	case TASK_TRAVERSE_RALLY_POINT:
		if ( m_hRallyPoint )
		{
			CBaseEntity *pAssaultEnt = gEntList.FindEntityByName( NULL, STRING( m_hRallyPoint->m_AssaultPointName ) );
			m_hAssaultPoint = dynamic_cast<CAssaultPoint *>( pAssaultEnt );
			m_hRallyPoint = NULL;
			TaskComplete();
		}
		else
		{
			TaskFail( NO_TASK_FAILURE );
		}
		break;

	case TASK_GET_PATH_TO_ASSAULT_POINT:
		if ( GetPathToCustomGoalEntity( m_hAssaultPoint ) )
			TaskComplete();
		else
			TaskFail( NO_TASK_FAILURE );
		break;

	case TASK_HIT_ASSAULT_POINT:
		if ( m_hAssaultPoint )
		{
			this->SpeakSentence( 1001 );
			m_hAssaultPoint->m_OnArrival.FireOutput( this, m_hAssaultPoint );
			TaskComplete();
		}
		else
		{
			TaskFail( NO_TASK_FAILURE );
		}
		break;

	case TASK_WAIT_FOR_ASSAULT_POINT_TIMEOUT:
		if ( m_hAssaultPoint )
		{
			Task_t task;
			task.iTask = TASK_WAIT;
			task.flTaskData = m_hAssaultPoint->m_flAssaultTimeout;
			StartTask( &task );
		}
		else
		{
			TaskFail( NO_TASK_FAILURE );
		}
		break;

	case TASK_TRAVERSE_ASSAULT_POINT:
		if ( m_hAssaultPoint )
		{
			// A point set to never time out is kept, so the NPC holds it for good.
			if ( !m_hAssaultPoint->m_bNeverTimeout )
			{
				CBaseEntity *pNextEnt = gEntList.FindEntityByName( NULL, STRING( m_hAssaultPoint->m_NextAssaultPointName ) );
				m_hAssaultPoint = dynamic_cast<CAssaultPoint *>( pNextEnt );
			}
			TaskComplete();
		}
		else
		{
			TaskFail( NO_TASK_FAILURE );
		}
		break;

	case TASK_GET_PATH_TO_CONTROL_POINT:
		if ( !m_controlPointsList.Count() )
		{
			TaskFail( NO_TASK_FAILURE );
			break;
		}
		else
		{
			CBaseEntity *pControlPoint = m_controlPointsList[ RandomInt( 0, m_controlPointsList.Count() - 1 ) ];
			if ( !pControlPoint )
			{
				TaskFail( NO_TASK_FAILURE );
				break;
			}
			if ( GetPathToCustomGoalEntity( pControlPoint ) )
				TaskComplete();
			else
				TaskFail( NO_TASK_FAILURE );
		}
		break;

	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

//-----------------------------------------------------------------------------
// Names for "Data" "Capability:..." in a tree file. MOVE_CLIMB and the others are the bits_CAP_ flags.
//-----------------------------------------------------------------------------
struct BehaviorTreeParserCapabilityEntry
{
	const char		*pszName;
	Capability_t	capability;
};

static const BehaviorTreeParserCapabilityEntry g_BehaviorTreeParserCapabilityEntries[] =
{
	{ "MOVE_GROUND",			bits_CAP_MOVE_GROUND },
	{ "MOVE_JUMP",				bits_CAP_MOVE_JUMP },
	{ "MOVE_FLY",				bits_CAP_MOVE_FLY },
	{ "MOVE_CLIMB",				bits_CAP_MOVE_CLIMB },
	{ "MOVE_SWIM",				bits_CAP_MOVE_SWIM },
	{ "MOVE_CRAWL",				bits_CAP_MOVE_CRAWL },
	{ "MOVE_SHOOT",				bits_CAP_MOVE_SHOOT },
	{ "SKIP_NAV_GROUND_CHECK",	bits_CAP_SKIP_NAV_GROUND_CHECK },
	{ "USE",					bits_CAP_USE },
	{ "AUTO_DOORS",				bits_CAP_AUTO_DOORS },
	{ "OPEN_DOORS",				bits_CAP_OPEN_DOORS },
	{ "TURN_HEAD",				bits_CAP_TURN_HEAD },
	{ "WEAPON_RANGE_ATTACK1",	bits_CAP_WEAPON_RANGE_ATTACK1 },
	{ "WEAPON_RANGE_ATTACK2",	bits_CAP_WEAPON_RANGE_ATTACK2 },
	{ "WEAPON_MELEE_ATTACK1",	bits_CAP_WEAPON_MELEE_ATTACK1 },
	{ "WEAPON_MELEE_ATTACK2",	bits_CAP_WEAPON_MELEE_ATTACK2 },
	{ "INNATE_RANGE_ATTACK1",	bits_CAP_INNATE_RANGE_ATTACK1 },
	{ "INNATE_RANGE_ATTACK2",	bits_CAP_INNATE_RANGE_ATTACK2 },
	{ "INNATE_MELEE_ATTACK1",	bits_CAP_INNATE_MELEE_ATTACK1 },
	{ "INNATE_MELEE_ATTACK2",	bits_CAP_INNATE_MELEE_ATTACK2 },
	{ "USE_WEAPONS",			bits_CAP_USE_WEAPONS },
	{ "ANIMATEDFACE",			bits_CAP_ANIMATEDFACE },
	{ "USE_SHOT_REGULATOR",		bits_CAP_USE_SHOT_REGULATOR },
	{ "FRIENDLY_DMG_IMMUNE",	bits_CAP_FRIENDLY_DMG_IMMUNE },
	{ "SQUAD",					bits_CAP_SQUAD },
	{ "DUCK",					bits_CAP_DUCK },
	{ "NO_HIT_PLAYER",			bits_CAP_NO_HIT_PLAYER },
	{ "AIM_GUN",				bits_CAP_AIM_GUN },
	{ "NO_HIT_SQUADMATES",		bits_CAP_NO_HIT_SQUADMATES },
	{ "SIMPLE_RADIUS_DAMAGE",	bits_CAP_SIMPLE_RADIUS_DAMAGE },
};

//-----------------------------------------------------------------------------
// Root of an NPC's behavior tree: loads the tree file and builds the nodes.
// sizeof 0x18
//-----------------------------------------------------------------------------
template < class HOST >
class CBehaviorTreeNodeNPCRootBase : public CBehaviorTreeNodeDecoratorBase
{
public:
	typedef CBehaviorTreeNodeDecoratorBase BaseClass;
	typedef CBehaviorTreeNodeNPCRootBase< HOST > CBehaviorTreeNodeNPCRoot;

	DECLARE_DATADESC();
	DECLARE_BEHAVIORTREENODE( CBehaviorTreeNodeNPCRoot );

#ifdef _MSC_VER
	CBehaviorTreeNodeNPCRootBase() : m_pOuter( NULL ) {}
#else
	// The NULL init matches the Windows build; the Linux factories (CBehaviorTreeNodeNPCRootCreate in
	// npc_hecu_marine/npc_xen_grunt/npc_xontroller) match retail with `= default`.
	CBehaviorTreeNodeNPCRootBase() = default;
#endif
	explicit CBehaviorTreeNodeNPCRootBase( HOST *pOuter ) : m_pOuter( pOuter ) {}

	void			SetOuter( HOST *pOuter )	{ m_pOuter = pOuter; }

#ifdef BMS_WIN32_SERVER
	// VC12 places this helper after LoadMainBehaviorTreeScript in each host.
	void			LoadTreeFromFile( const char *pszPath )
#else
	void			BuildFromFile( const char *pszPath )
#endif
	{
		KeyValues *pTreeKeyValues = new KeyValues( pszPath );
		if ( pTreeKeyValues->LoadFromFile( filesystem, pszPath, "GAME" ) )
		{
			SetChildNode( TraverseKeyValuesNode( pTreeKeyValues->GetFirstTrueSubKey() ) );
		}
		pTreeKeyValues->deleteThis();
	}

	CBehaviorTreeNodeBase *TraverseKeyValuesNode( KeyValues *pKeyValues );

protected:
	HOST			*m_pOuter;					// +0x14
};

template < class HOST >
BehaviorTreeNodeFactory_t CBehaviorTreeNodeNPCRootBase< HOST >::GetFactory()
{
	return &CBehaviorTreeNodeNPCRootCreate;
}

//-----------------------------------------------------------------------------
// Leaf node: runs one of the host's tasks through BehaviorTreeNode*().
// sizeof 0x20
//-----------------------------------------------------------------------------
template < class HOST >
class CBehaviorTreeNodeNPCTaskBase : public CBehaviorTreeNodeBase
{
public:
	typedef CBehaviorTreeNodeBase BaseClass;
	typedef CBehaviorTreeNodeNPCTaskBase< HOST > CBehaviorTreeNodeNPCTask;

	DECLARE_DATADESC();
	DECLARE_BEHAVIORTREENODE( CBehaviorTreeNodeNPCTask );

	CBehaviorTreeNodeNPCTaskBase() = default;
	CBehaviorTreeNodeNPCTaskBase( HOST *pOuter, int iTaskId, float flTaskData, const string_t &strTaskData )
		: m_pOuter( pOuter ), m_iTaskId( iTaskId ), m_flTaskData( flTaskData ), m_strTaskData( strTaskData ) {}

protected:
	virtual void Initialize()
	{
		if ( m_pOuter )
		{
			m_pOuter->BehaviorTreeNodeInitialize( m_iTaskId, m_flTaskData, m_strTaskData );
		}
	}

	virtual BehaviorResult_e Update()
	{
		if ( m_bFrozen )
		{
			Terminate();
			return BEHAVIOR_ABORTED;
		}

		if ( m_pOuter )
			return m_pOuter->BehaviorTreeNodeUpdate( m_iTaskId, m_flTaskData, m_strTaskData );

		return BEHAVIOR_INVALID;
	}

	virtual void Shutdown( BehaviorResult_e result )
	{
		if ( m_pOuter )
		{
			m_pOuter->BehaviorTreeNodeShutdown( m_iTaskId, m_flTaskData, m_strTaskData, result );
		}
	}

public:
	HOST			*m_pOuter = NULL;			// +0x10
	int				m_iTaskId = -1;				// +0x14
	float			m_flTaskData = 0.0f;		// +0x18
	string_t		m_strTaskData = NULL_STRING;	// +0x1c
};

template < class HOST >
BehaviorTreeNodeFactory_t CBehaviorTreeNodeNPCTaskBase< HOST >::GetFactory()
{
	return &CBehaviorTreeNodeNPCTaskCreate;
}

//-----------------------------------------------------------------------------
template < class HOST >
CBehaviorTreeNodeBase *CBehaviorTreeNodeNPCRootBase< HOST >::TraverseKeyValuesNode( KeyValues *pKeyValues )
{
	if ( pKeyValues )
	{
		const char *pszNodeType = pKeyValues->GetName();

		if ( !V_stricmp( pszNodeType, "Tree" ) )
		{
			const char *pszPath = pKeyValues->GetString( "Path" );

			CBehaviorTreeNodeNPCRoot *pRoot = new CBehaviorTreeNodeNPCRoot( m_pOuter );
#ifdef BMS_WIN32_SERVER
			pRoot->LoadTreeFromFile( pszPath );
#else
			pRoot->BuildFromFile( pszPath );
#endif

			return pRoot;
		}

		if ( !V_stricmp( pszNodeType, "Sequence" ) )
		{
			CBehaviorTreeNodeSequence *pSequence = new CBehaviorTreeNodeSequence();
			for ( KeyValues *pSub = pKeyValues->GetFirstTrueSubKey(); pSub; pSub = pSub->GetNextTrueSubKey() )
			{
				pSequence->AppendChildNode( TraverseKeyValuesNode( pSub ) );
			}
			return pSequence;
		}

		if ( !V_stricmp( pszNodeType, "Selector" ) )
		{
			CBehaviorTreeNodeSelector *pSelector = new CBehaviorTreeNodeSelector();
			for ( KeyValues *pSub = pKeyValues->GetFirstTrueSubKey(); pSub; pSub = pSub->GetNextTrueSubKey() )
			{
				pSelector->AppendChildNode( TraverseKeyValuesNode( pSub ) );
			}
			return pSelector;
		}

		if ( !V_stricmp( pszNodeType, "Interrupter" ) )
		{
			const char *pszCheckAgainst = pKeyValues->GetString( "CheckAgainst" );
			const char *pszClearOnInterrupted = pKeyValues->GetString( "ClearOnInterrupted" );
			CAI_ClassScheduleIdSpace *pIdSpace = m_pOuter->GetClassScheduleIdSpace();

			CBehaviorTreeNodeNPCInterrupter *pInterrupter = new CBehaviorTreeNodeNPCInterrupter( m_pOuter );

			char token[1024];
			pszCheckAgainst = engine->ParseFile( pszCheckAgainst, token, sizeof( token ) );
			while ( token[0] )
			{
				const int iGlobal = CAI_BaseNPC::GetConditionID( token );
				const int iCondition = AI_IdIsLocal( iGlobal ) ? iGlobal : ( pIdSpace ? pIdSpace->ConditionGlobalToLocal( iGlobal ) : AI_RemapFromGlobal( iGlobal ) );
				if ( iCondition == -1 )
					DevMsg( "CBehaviorTreeNodeNPCRoot::TraverseKeyValuesNode - Interrupter (Check Against, Condition Not Found): %s\n", token );

				pInterrupter->AppendConditionToCheck( iCondition );
				pszCheckAgainst = engine->ParseFile( pszCheckAgainst, token, sizeof( token ) );
			}

			pszClearOnInterrupted = engine->ParseFile( pszClearOnInterrupted, token, sizeof( token ) );
			while ( token[0] )
			{
				const int iGlobal = CAI_BaseNPC::GetConditionID( token );
				const int iCondition = AI_IdIsLocal( iGlobal ) ? iGlobal : ( pIdSpace ? pIdSpace->ConditionGlobalToLocal( iGlobal ) : AI_RemapFromGlobal( iGlobal ) );
				if ( iCondition == -1 )
					DevMsg( "CBehaviorTreeNodeNPCRoot::TraverseKeyValuesNode - Interrupter (Clear On Interrupted, Condition Not Found): %s\n", token );

				pInterrupter->AppendConditionToClear( iCondition );
				pszClearOnInterrupted = engine->ParseFile( pszClearOnInterrupted, token, sizeof( token ) );
			}

			pInterrupter->SetChildNode( TraverseKeyValuesNode( pKeyValues->GetFirstTrueSubKey() ) );
			return pInterrupter;
		}
		else if ( !V_stricmp( pszNodeType, "Cooldown" ) )
		{
			float flTimeValue = pKeyValues->GetFloat( "TimeValue" );
			CBehaviorTreeNodeCooldown *pCooldown = new CBehaviorTreeNodeCooldown( flTimeValue );
			pCooldown->SetChildNode( TraverseKeyValuesNode( pKeyValues->GetFirstTrueSubKey() ) );
			return pCooldown;
		}
		else if ( !V_stricmp( pszNodeType, "Succeeder" ) )
		{
			CBehaviorTreeNodeSucceeder *pSucceeder = new CBehaviorTreeNodeSucceeder();
			pSucceeder->SetChildNode( TraverseKeyValuesNode( pKeyValues->GetFirstTrueSubKey() ) );
			return pSucceeder;
		}
		else if ( !V_stricmp( pszNodeType, "Inverter" ) )
		{
			CBehaviorTreeNodeInverter *pInverter = new CBehaviorTreeNodeInverter();
			pInverter->SetChildNode( TraverseKeyValuesNode( pKeyValues->GetFirstTrueSubKey() ) );
			return pInverter;
		}
		else if ( !V_stricmp( pszNodeType, "Repeater" ) )
		{
			int iRepeatValue = pKeyValues->GetInt( "RepeatValue" );
			CBehaviorTreeNodeRepeater *pRepeater = new CBehaviorTreeNodeRepeater( iRepeatValue );
			pRepeater->SetChildNode( TraverseKeyValuesNode( pKeyValues->GetFirstTrueSubKey() ) );
			return pRepeater;
		}
		else if ( !V_stricmp( pszNodeType, "RepeatUntilFail" ) )
		{
			CBehaviorTreeNodeRepeatUntilFail *pRepeatUntilFail = new CBehaviorTreeNodeRepeatUntilFail();
			pRepeatUntilFail->SetChildNode( TraverseKeyValuesNode( pKeyValues->GetFirstTrueSubKey() ) );
			return pRepeatUntilFail;
		}
		else if ( !V_stricmp( pszNodeType, "TimeLimit" ) )
		{
			float flTimeValue = pKeyValues->GetFloat( "TimeValue" );
			CBehaviorTreeNodeTimeLimit *pTimeLimit = new CBehaviorTreeNodeTimeLimit( flTimeValue );
			pTimeLimit->SetChildNode( TraverseKeyValuesNode( pKeyValues->GetFirstTrueSubKey() ) );
			return pTimeLimit;
		}
		else if ( !V_stricmp( pszNodeType, "Task" ) )
		{
			const char *pszTaskName = pKeyValues->GetString( "ID" );
			const char *pszTaskData = pKeyValues->GetString( "Data" );
			CAI_ClassScheduleIdSpace *pIdSpace = m_pOuter->GetClassScheduleIdSpace();

			const int iGlobalTask = HOST::GetTaskID( pszTaskName );
			const int iTaskId = AI_IdIsLocal( iGlobalTask ) ? iGlobalTask : ( pIdSpace ? pIdSpace->TaskGlobalToLocal( iGlobalTask ) : AI_RemapFromGlobal( iGlobalTask ) );
			if ( iTaskId == -1 )
				DevMsg( "CBehaviorTreeNodeNPCRoot::TraverseKeyValuesNode - Task (Not Found): %s\n", pszTaskName );

			// "Data" is a plain number, or one of these with the name after the colon:
			//	Activity:ACT_x  Condition:COND_x  Memory:x  Path:x  Goal:x  HintFlags:x  Capability:MOVE_FLY
			//	Secondary:<bit 0-31>  String:<text>
			float flTaskData = -1.0f;
			string_t strTaskData = NULL_STRING;

			char token[1024];
			pszTaskData = engine->ParseFile( pszTaskData, token, sizeof( token ) );
			if ( !V_stricmp( "Activity", token ) )
			{
				pszTaskData = engine->ParseFile( pszTaskData, token, sizeof( token ) );
				V_stricmp( token, ":" );
				pszTaskData = engine->ParseFile( pszTaskData, token, sizeof( token ) );
				int iActivity = CAI_BaseNPC::GetActivityID( token );
				if ( iActivity == ACT_INVALID )
					DevMsg( "CBehaviorTreeNodeNPCRoot::TraverseKeyValuesNode - Activity (Not Found): %s\n", token );
				flTaskData = iActivity;
			}
			else if ( !V_stricmp( "Memory", token ) )
			{
				pszTaskData = engine->ParseFile( pszTaskData, token, sizeof( token ) );
				V_stricmp( token, ":" );
				pszTaskData = engine->ParseFile( pszTaskData, token, sizeof( token ) );
				flTaskData = g_AI_SchedulesManager.GetMemoryID( token );
			}
			else if ( !V_stricmp( "Secondary", token ) )
			{
				pszTaskData = engine->ParseFile( pszTaskData, token, sizeof( token ) );
				V_stricmp( token, ":" );
				pszTaskData = engine->ParseFile( pszTaskData, token, sizeof( token ) );
				flTaskData = atof( token );
			}
			else if ( !V_stricmp( "Path", token ) )
			{
				pszTaskData = engine->ParseFile( pszTaskData, token, sizeof( token ) );
				V_stricmp( token, ":" );
				pszTaskData = engine->ParseFile( pszTaskData, token, sizeof( token ) );
				flTaskData = g_AI_SchedulesManager.GetPathID( token );
			}
			else if ( !V_stricmp( "Goal", token ) )
			{
				pszTaskData = engine->ParseFile( pszTaskData, token, sizeof( token ) );
				V_stricmp( token, ":" );
				pszTaskData = engine->ParseFile( pszTaskData, token, sizeof( token ) );
				flTaskData = g_AI_SchedulesManager.GetGoalID( token );
			}
			else if ( !V_stricmp( "HintFlags", token ) )
			{
				pszTaskData = engine->ParseFile( pszTaskData, token, sizeof( token ) );
				V_stricmp( token, ":" );
				pszTaskData = engine->ParseFile( pszTaskData, token, sizeof( token ) );
				flTaskData = CAI_HintManager::GetFlags( token );
			}
			else if ( !V_stricmp( "Condition", token ) )
			{
				pszTaskData = engine->ParseFile( pszTaskData, token, sizeof( token ) );
				V_stricmp( token, ":" );
				pszTaskData = engine->ParseFile( pszTaskData, token, sizeof( token ) );
				int iCondition = CAI_BaseNPC::GetConditionID( token );
				if ( !AI_IdIsLocal( iCondition ) )
					iCondition = pIdSpace ? pIdSpace->ConditionGlobalToLocal( iCondition ) : AI_RemapFromGlobal( iCondition );
				flTaskData = iCondition;
			}
			else if ( !V_stricmp( "Capability", token ) )
			{
				pszTaskData = engine->ParseFile( pszTaskData, token, sizeof( token ) );
				V_stricmp( token, ":" );
				pszTaskData = engine->ParseFile( pszTaskData, token, sizeof( token ) );

				static const BehaviorTreeParserCapabilityEntry *entryBegin = std::begin( g_BehaviorTreeParserCapabilityEntries );
				static const BehaviorTreeParserCapabilityEntry *entryEnd = std::end( g_BehaviorTreeParserCapabilityEntries );
				auto entry = std::find_if( entryBegin, entryEnd, [&]( const BehaviorTreeParserCapabilityEntry &e ) { return !V_stricmp( e.pszName, token ); } );
				flTaskData = 0.0f;
				if ( entry != entryEnd )
				{
					flTaskData = entry->capability;
				}
				else
				{
					DevMsg( "CBehaviorTreeNodeNPCRoot::TraverseKeyValuesNode - Capability (Not Found): %s\n", token );
				}
			}
			else if ( !V_stricmp( "String", token ) )
			{
				pszTaskData = engine->ParseFile( pszTaskData, token, sizeof( token ) );
				V_stricmp( token, ":" );
				pszTaskData = engine->ParseFile( pszTaskData, token, sizeof( token ) );
				strTaskData = AllocPooledString( token );
			}
			else
			{
				flTaskData = atof( token );
			}

			return new CBehaviorTreeNodeNPCTaskBase< HOST >( m_pOuter, iTaskId, flTaskData, strTaskData );
		}
	}

	return NULL;
}

//-----------------------------------------------------------------------------
template < class BASE_NPC >
CAI_BehaviorTreeHost<BASE_NPC>::CAI_BehaviorTreeHost()
	: BASE_NPC(),
	m_iSavedTaskStatus( 0 ),
	m_flTimeTaskStarted( 0 ),
	m_bScriptedOverride( false ),
	m_bScheduledFollowPath( false ),
	m_bScheduledMoveToGoalEntity( false ),
	m_bScriptedScheduleOverride( false ),
	m_iSecondaryMemory( 0 ),
	m_pScriptBehaviorTreeNode( NULL ),
	m_pRootBehaviorTreeNode( new CBehaviorTreeNodeNPCRootBase<ThisClass>( this ) )
{
}

//-----------------------------------------------------------------------------
// Retail names each instantiation's datamap after a typedef, e.g.
//	typedef CAI_BehaviorTreeHost<CAI_HazardousEnvironmentCombatUnitBase> CNPC_HazardousEnvironmentCombatUnit_BehaviorTreeHost;
//	BEGIN_BEHAVIORTREEHOST_DATADESC( CNPC_HazardousEnvironmentCombatUnit_BehaviorTreeHost )
//		DEFINE_BEHAVIORTREEHOST_FIELDS()
//	END_DATADESC()
//-----------------------------------------------------------------------------
#define BEGIN_BEHAVIORTREEHOST_DATADESC( className ) \
	template <> datamap_t className::m_DataMap = { 0, 0, #className, NULL }; \
	template <> datamap_t *className::GetDataDescMap( void ) { return &m_DataMap; } \
	template <> datamap_t *className::GetBaseMap() { datamap_t *pResult; DataMapAccess( (BaseClass *)NULL, &pResult ); return pResult; } \
	BEGIN_DATADESC_GUTS( className )

#define DEFINE_BEHAVIORTREEHOST_FIELDS() \
	DEFINE_KEYFIELD( m_behaviorTreeNameMain, FIELD_STRING, "mainbehaviortreename" ), \
	DEFINE_KEYFIELD( m_behaviorTreeNameAssault, FIELD_STRING, "assaultbehaviortreename" ), \
	DEFINE_FIELD( m_iSavedTaskStatus, FIELD_INTEGER ), \
	DEFINE_FIELD( m_flTimeTaskStarted, FIELD_TIME ), \
	DEFINE_FIELD( m_savedWrappedTask.iTask, FIELD_INTEGER ), \
	DEFINE_FIELD( m_savedWrappedTask.flTaskData, FIELD_FLOAT ), \
	DEFINE_FIELD( m_bScriptedOverride, FIELD_BOOLEAN ), \
	DEFINE_FIELD( m_bScheduledFollowPath, FIELD_BOOLEAN ), \
	DEFINE_FIELD( m_bScheduledMoveToGoalEntity, FIELD_BOOLEAN ), \
	DEFINE_FIELD( m_bScriptedScheduleOverride, FIELD_BOOLEAN ), \
	DEFINE_FIELD( m_iSecondaryMemory, FIELD_INTEGER ), \
	DEFINE_INPUTFUNC( FIELD_STRING, "Assault", InputAssault ), \
	DEFINE_INPUTFUNC( FIELD_VOID, "ControlPointClear", InputControlPointClear ), \
	DEFINE_INPUTFUNC( FIELD_STRING, "ControlPointSet", InputControlPointSet ), \
	DEFINE_FIELD( m_hRallyPoint, FIELD_EHANDLE ), \
	DEFINE_FIELD( m_hAssaultPoint, FIELD_EHANDLE ), \
	DEFINE_CUSTOM_FIELD( m_pRootBehaviorTreeNode, BehaviorTreeNodeSafePointerSaveRestoreOperations() ), \
	DEFINE_CUSTOM_FIELD( m_pScriptBehaviorTreeNode, BehaviorTreeNodeSafePointerSaveRestoreOperations() ), \
	DEFINE_UTLVECTOR( m_controlPointsList, FIELD_EHANDLE ),

//-----------------------------------------------------------------------------
// The node templates' datamaps are named the same way, e.g.
//	typedef CBehaviorTreeNodeNPCRootBase<CNPC_HazardousEnvironmentCombatUnit_BehaviorTreeHost> CNPC_HazardousEnvironmentCombatUnit_BehaviorTreeRoot;
//	BEGIN_BEHAVIORTREEHOST_DATADESC( CNPC_HazardousEnvironmentCombatUnit_BehaviorTreeRoot )
//		DEFINE_BEHAVIORTREEROOT_FIELDS()
//	END_DATADESC()
//-----------------------------------------------------------------------------
#ifdef BMS_WIN32_SERVER
// Win32 registers the root and task in consecutive startup entries.
#define INSTALL_BEHAVIORTREEHOST_FACTORIES( prefix ) \
	static CBehaviorTreeNodeFactoryInstaller g_##prefix##RootFactoryInstaller( &prefix##Root::CBehaviorTreeNodeNPCRootCreate, #prefix "Root" ); \
	static CBehaviorTreeNodeFactoryInstaller g_##prefix##TaskFactoryInstaller( &prefix##Task::CBehaviorTreeNodeNPCTaskCreate, #prefix "Task" )
#endif

#define DEFINE_BEHAVIORTREEROOT_FIELDS() \
	DEFINE_FIELD( m_pOuter, FIELD_CLASSPTR ),

#define DEFINE_BEHAVIORTREETASK_FIELDS() \
	DEFINE_FIELD( m_pOuter, FIELD_CLASSPTR ), \
	DEFINE_FIELD( m_iTaskId, FIELD_INTEGER ), \
	DEFINE_FIELD( m_flTaskData, FIELD_FLOAT ), \
	DEFINE_FIELD( m_strTaskData, FIELD_STRING ),

//-----------------------------------------------------------------------------
template < class BASE_NPC >
string_t CAI_BehaviorTreeHost<BASE_NPC>::GetAssaultBehaviorTreeName() const
{
	if ( m_behaviorTreeNameAssault != NULL_STRING )
		return m_behaviorTreeNameAssault;

	char szName[1024];
	V_snprintf( szName, sizeof( szName ), "ai/%s_assault.txt", STRING( this->m_iClassname ) );
	return AllocPooledString( szName );
}

//-----------------------------------------------------------------------------
template < class BASE_NPC >
string_t CAI_BehaviorTreeHost<BASE_NPC>::GetMainBehaviorTreeName() const
{
	if ( m_behaviorTreeNameMain != NULL_STRING )
		return m_behaviorTreeNameMain;

	char szName[1024];
	V_snprintf( szName, sizeof( szName ), "ai/%s.txt", STRING( this->m_iClassname ) );
	return AllocPooledString( szName );
}

//-----------------------------------------------------------------------------
template < class BASE_NPC >
void CAI_BehaviorTreeHost<BASE_NPC>::InputControlPointSet( inputdata_t &inputdata )
{
	m_controlPointsList.RemoveAll();

	if ( inputdata.value.StringID() != NULL_STRING )
	{
		CBaseEntity *pControlPoint = NULL;
		while ( ( pControlPoint = gEntList.FindEntityByName( pControlPoint, inputdata.value.StringID(), this, inputdata.pActivator, inputdata.pCaller ) ) != NULL )
		{
			m_controlPointsList.AddToTail( pControlPoint );
		}
	}

	if ( m_controlPointsList.Count() )
	{
		this->GetNavigator()->StopMoving();
	}
}

//-----------------------------------------------------------------------------
template < class BASE_NPC >
int CAI_BehaviorTreeHost<BASE_NPC>::GetTaskID( const char *pszTaskName )
{
	if ( !V_stricmp( "TASK_CHECK_HAS_CONDITION", pszTaskName ) )			return TASK_CHECK_HAS_CONDITION;
	if ( !V_stricmp( "TASK_SET_CONDITION", pszTaskName ) )					return TASK_SET_CONDITION;
	if ( !V_stricmp( "TASK_CLEAR_CONDITION", pszTaskName ) )				return TASK_CLEAR_CONDITION;
	if ( !V_stricmp( "TASK_CHECK_HAS_MEMORY", pszTaskName ) )				return TASK_CHECK_HAS_MEMORY;
	if ( !V_stricmp( "TASK_CHECK_HAS_SECONDARY_MEMORY", pszTaskName ) )		return TASK_CHECK_HAS_SECONDARY_MEMORY;
	if ( !V_stricmp( "TASK_REMEMBER_SECONDARY", pszTaskName ) )				return TASK_REMEMBER_SECONDARY;
	if ( !V_stricmp( "TASK_FORGET_SECONDARY", pszTaskName ) )				return TASK_FORGET_SECONDARY;
	if ( !V_stricmp( "TASK_RANDOM_CHANCE", pszTaskName ) )					return TASK_RANDOM_CHANCE;
	if ( !V_stricmp( "TASK_RESET_TO_MAIN_BEHAVIOR_TREE", pszTaskName ) )	return TASK_RESET_TO_MAIN_BEHAVIOR_TREE;
	if ( !V_stricmp( "TASK_CHECK_IS_ASSAULTING", pszTaskName ) )			return TASK_CHECK_IS_ASSAULTING;
	if ( !V_stricmp( "TASK_GET_PATH_TO_RALLY_POINT", pszTaskName ) )		return TASK_GET_PATH_TO_RALLY_POINT;
	if ( !V_stricmp( "TASK_HIT_RALLY_POINT", pszTaskName ) )				return TASK_HIT_RALLY_POINT;
	if ( !V_stricmp( "TASK_WAIT_FOR_RALLY_POINT_DELAY", pszTaskName ) )		return TASK_WAIT_FOR_RALLY_POINT_DELAY;
	if ( !V_stricmp( "TASK_TRAVERSE_RALLY_POINT", pszTaskName ) )			return TASK_TRAVERSE_RALLY_POINT;
	if ( !V_stricmp( "TASK_GET_PATH_TO_ASSAULT_POINT", pszTaskName ) )		return TASK_GET_PATH_TO_ASSAULT_POINT;
	if ( !V_stricmp( "TASK_HIT_ASSAULT_POINT", pszTaskName ) )				return TASK_HIT_ASSAULT_POINT;
	if ( !V_stricmp( "TASK_WAIT_FOR_ASSAULT_POINT_TIMEOUT", pszTaskName ) )	return TASK_WAIT_FOR_ASSAULT_POINT_TIMEOUT;
	if ( !V_stricmp( "TASK_TRAVERSE_ASSAULT_POINT", pszTaskName ) )			return TASK_TRAVERSE_ASSAULT_POINT;
	if ( !V_stricmp( "TASK_GET_PATH_TO_CONTROL_POINT", pszTaskName ) )		return TASK_GET_PATH_TO_CONTROL_POINT;
	if ( !V_stricmp( "TASK_CAPABILITIES_ADD", pszTaskName ) )				return TASK_CAPABILITIES_ADD;
	if ( !V_stricmp( "TASK_CAPABILITIES_REMOVE", pszTaskName ) )			return TASK_CAPABILITIES_REMOVE;
	if ( !V_stricmp( "TASK_CAPABILITIES_CHECK_HAVE", pszTaskName ) )		return TASK_CAPABILITIES_CHECK_HAVE;

	return CAI_BaseNPC::GetTaskID( pszTaskName );
}

//-----------------------------------------------------------------------------
template < class BASE_NPC >
void CAI_BehaviorTreeHost<BASE_NPC>::SwitchToSecondaryBehaviorTreeScript( KeyValues *pKeyValues )
{
	if ( m_pScriptBehaviorTreeNode )
	{
		m_pScriptBehaviorTreeNode->Terminate();
#ifdef PLATFORM_64BITS
		m_pScriptBehaviorTreeNode.SafeRelease();
#else
		m_pScriptBehaviorTreeNode->Release();
		m_pScriptBehaviorTreeNode = NULL;
#endif
	}

	CBehaviorTreeNodeNPCRootBase<ThisClass> *pRoot = new CBehaviorTreeNodeNPCRootBase<ThisClass>( this );
	m_pScriptBehaviorTreeNode = pRoot;
	pRoot->SetChildNode( pRoot->TraverseKeyValuesNode( pKeyValues->GetFirstTrueSubKey() ) );

	m_bScriptedOverride = true;
	m_pRootBehaviorTreeNode->Terminate();

	CAI_Schedule *pSchedule = this->GetCurSchedule();
	if ( pSchedule )
	{
		CAI_ClassScheduleIdSpace *pIdSpace = this->GetClassScheduleIdSpace();
		int iGlobal = pSchedule->GetId();
		int iSchedule = AI_IdIsLocal( iGlobal ) ? iGlobal : ( pIdSpace ? pIdSpace->ScheduleGlobalToLocal( iGlobal ) : AI_RemapFromGlobal( iGlobal ) );

		if ( iSchedule != SCHED_IDLE_WALK )
			this->SetSchedule( SCHED_IDLE_STAND );
	}
	else
	{
		this->SetSchedule( SCHED_IDLE_STAND );
	}
}

//-----------------------------------------------------------------------------
template < class BASE_NPC >
void CAI_BehaviorTreeHost<BASE_NPC>::InputAssault( inputdata_t &inputdata )
{
	m_hRallyPoint = dynamic_cast<CRallyPoint *>( gEntList.FindEntityByName( NULL, inputdata.value.String() ) );

	const char *pszTreeName = STRING( GetAssaultBehaviorTreeName() );
	KeyValues *pKeyValues = new KeyValues( pszTreeName );
	if ( pKeyValues->LoadFromFile( filesystem, pszTreeName, "GAME" ) )
	{
		SwitchToSecondaryBehaviorTreeScript( pKeyValues );
	}
	pKeyValues->deleteThis();
}

//-----------------------------------------------------------------------------
template < class BASE_NPC >
void CAI_BehaviorTreeHost<BASE_NPC>::SetScriptedScheduleIgnoreConditions( Interruptability_t interrupt )
{
	// Scripted walks (aiscripted_schedule and the like) run one of these small trees, chosen by how the walk may be
	// interrupted.
	if ( !m_bScheduledFollowPath && !m_bScheduledMoveToGoalEntity )
		return;

	switch ( interrupt )
	{
	case GENERAL_INTERRUPTABILITY:
		SwitchToSecondaryBehaviorTreeScript( "ai/shared/scripted_walk_general.txt" );
		break;

	case DAMAGEORDEATH_INTERRUPTABILITY:
		SwitchToSecondaryBehaviorTreeScript( "ai/shared/scripted_walk_damage.txt" );
		break;

	case DEATH_INTERRUPTABILITY:
		SwitchToSecondaryBehaviorTreeScript( "ai/shared/scripted_walk_death.txt" );
		break;
	}

	m_bScheduledFollowPath = false;
	m_bScheduledMoveToGoalEntity = false;
}

//-----------------------------------------------------------------------------
template < class BASE_NPC >
void CAI_BehaviorTreeHost<BASE_NPC>::Spawn( void )
{
	this->SetState( NPC_STATE_IDLE );
	BaseClass::Spawn();

	LoadMainBehaviorTreeScript( STRING( GetMainBehaviorTreeName() ) );

	// bits_MEMORY_MOVED_FROM_SPAWN
	this->Remember( 0x00040000 );
}

//-----------------------------------------------------------------------------
template < class BASE_NPC >
void CAI_BehaviorTreeHost<BASE_NPC>::TerminateBehaviorTree( void )
{
	if ( m_bScriptedOverride )
		m_pScriptBehaviorTreeNode->Terminate();
	else
		m_pRootBehaviorTreeNode->Terminate();
}

//-----------------------------------------------------------------------------
template < class BASE_NPC >
void CAI_BehaviorTreeHost<BASE_NPC>::Event_Killed( const CTakeDamageInfo &info )
{
	TerminateBehaviorTree();

	BaseClass::Event_Killed( info );
}

//-----------------------------------------------------------------------------
template < class BASE_NPC >
void CAI_BehaviorTreeHost<BASE_NPC>::RunAI( void )
{
	if ( !this->IsAlive() )
		return;

	CAI_Schedule *pSchedule = this->GetCurSchedule();
	if ( pSchedule )
	{
		CAI_ClassScheduleIdSpace *pIdSpace = this->GetClassScheduleIdSpace();
		int iGlobal = pSchedule->GetId();
		int iSchedule = AI_IdIsLocal( iGlobal ) ? iGlobal : ( pIdSpace ? pIdSpace->ScheduleGlobalToLocal( iGlobal ) : AI_RemapFromGlobal( iGlobal ) );

		switch ( iSchedule )
		{
		// Scripted sequences and sleep: stop the tree and run the normal schedule code. Afterwards the tree starts
		// from the top.
		case SCHED_WAIT_FOR_SCRIPT:
		case SCHED_SCRIPTED_WALK:
		case SCHED_SCRIPTED_RUN:
		case SCHED_SCRIPTED_CUSTOM_MOVE:
		case SCHED_SCRIPTED_WAIT:
		case SCHED_SCRIPTED_FACE:
		case SCHED_SLEEP:
			if ( !m_bScriptedScheduleOverride )
			{
				TerminateBehaviorTree();
			}
			m_bScriptedScheduleOverride = true;
			BaseClass::RunAI();
			return;
		}
	}

	if ( m_bScriptedScheduleOverride )
	{
		m_bScriptedScheduleOverride = false;
		this->SetSchedule( SCHED_IDLE_STAND );
	}

	this->GatherConditions();
	this->MaintainActivity();

	if ( m_bScriptedOverride )
	{
		m_pScriptBehaviorTreeNode->Tick();
	}
	else
	{
		if ( m_pScriptBehaviorTreeNode )
		{
			m_pScriptBehaviorTreeNode->Terminate();
#ifdef PLATFORM_64BITS
			m_pScriptBehaviorTreeNode.SafeRelease();
#else
			m_pScriptBehaviorTreeNode->Release();
			m_pScriptBehaviorTreeNode = NULL;
#endif
		}

		m_pRootBehaviorTreeNode->Tick();
	}

	this->MaintainActivity();
	this->ForceDecisionThink();
}

#endif // AI_BEHAVIORTREEHOST_H
