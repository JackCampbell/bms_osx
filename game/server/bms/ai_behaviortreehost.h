//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Drives an NPC from a behavior tree instead of schedule selection
//			(HECU marine, Xen grunt, Xontroller).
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

//-----------------------------------------------------------------------------
// Retail layout: 0x44 bytes after BASE_NPC (0x1060-0x10a4 on
// CAI_HazardousEnvironmentCombatUnitBase, 0xe68-0xeac on CAI_XontrollerBase).
// New virtuals in retail vtable order. Bodies are stubs.
//-----------------------------------------------------------------------------
template < class BASE_NPC >
class CAI_BehaviorTreeHost : public BASE_NPC
{
public:
	typedef BASE_NPC BaseClass;
	typedef CAI_BehaviorTreeHost< BASE_NPC > ThisClass;

	DECLARE_DATADESC();

	virtual void	Spawn( void )									{ BaseClass::Spawn(); }
	virtual void	Event_Killed( const CTakeDamageInfo &info )		{ BaseClass::Event_Killed( info ); }
	virtual void	RunAI( void )									{ BaseClass::RunAI(); }
	virtual void	StartTask( const Task_t *pTask )				{ BaseClass::StartTask( pTask ); }
	virtual void	RunTask( const Task_t *pTask )					{ BaseClass::RunTask( pTask ); }
	virtual const Task_t *GetTask( void )							{ return BaseClass::GetTask(); }
	virtual void	TaskFail( AI_TaskFailureCode_t code )			{ BaseClass::TaskFail( code ); }
	virtual void	TaskComplete( bool fIgnoreSetFailedCondition = false ) { BaseClass::TaskComplete( fIgnoreSetFailedCondition ); }
	virtual float	GetTimeTaskStarted() const						{ return m_flTimeTaskStarted; }
	virtual void	SetCondition( int iCondition )					{ BaseClass::SetCondition( iCondition ); }
	virtual bool	HasCondition( int iCondition )					{ return BaseClass::HasCondition( iCondition ); }
	virtual bool	HasCondition( int iCondition, bool bUseIgnoreConditions ) { return BaseClass::HasCondition( iCondition, bUseIgnoreConditions ); }
	virtual void	ClearCondition( int iCondition )				{ BaseClass::ClearCondition( iCondition ); }
	virtual void	ClearConditions( int *pConditions, int nConditions ) { BaseClass::ClearConditions( pConditions, nConditions ); }
	virtual void	Wake( bool bFireOutput = true )					{ BaseClass::Wake( bFireOutput ); }
	virtual void	SetScriptedScheduleIgnoreConditions( Interruptability_t interrupt ) { BaseClass::SetScriptedScheduleIgnoreConditions( interrupt ); }
	virtual bool	ScheduledMoveToGoalEntity( int scheduleType, CBaseEntity *pGoalEntity, Activity movementActivity ) { return BaseClass::ScheduledMoveToGoalEntity( scheduleType, pGoalEntity, movementActivity ); }
	virtual bool	ScheduledFollowPath( int scheduleType, CBaseEntity *pPathStart, Activity movementActivity ) { return BaseClass::ScheduledFollowPath( scheduleType, pPathStart, movementActivity ); }
	virtual bool	UpdateEnemyMemory( CBaseEntity *pEnemy, const Vector &position, CBaseEntity *pInformer = NULL ) { return BaseClass::UpdateEnemyMemory( pEnemy, position, pInformer ); }

	virtual BehaviorResult_e BehaviorTreeNodeInitialize( int iTaskId, float flTaskData, const string_t &strTaskData ) { return BEHAVIOR_INVALID; }
	virtual BehaviorResult_e BehaviorTreeNodeUpdate( int iTaskId, float flTaskData, const string_t &strTaskData ) { return BEHAVIOR_INVALID; }
	virtual void	BehaviorTreeNodeShutdown( int iTaskId, float flTaskData, const string_t &strTaskData, BehaviorResult_e result ) { }
	virtual void	InputAssault( inputdata_t &inputdata )			{ }
	virtual void	InputControlPointClear( inputdata_t &inputdata ) { }
	virtual void	InputControlPointSet( inputdata_t &inputdata )	{ }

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
	EHANDLE							m_hRallyPoint;					// +0x20
	EHANDLE							m_hAssaultPoint;				// +0x24
	CUtlVector< EHANDLE >			m_controlPointsList;			// +0x28
	string_t						m_behaviorTreeNameMain;			// +0x3c
	string_t						m_behaviorTreeNameAssault;		// +0x40
};

//-----------------------------------------------------------------------------
// A behavior tree file's node types, looked up by name while parsing
//-----------------------------------------------------------------------------
struct BehaviorTreeParserCapabilityEntry
{
	const char	*pszName;
	int			nCapability;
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

	CBehaviorTreeNodeNPCRootBase() : m_pOuter( NULL ) {}

	void			SetOuter( HOST *pOuter )	{ m_pOuter = pOuter; }

	CBehaviorTreeNodeBase *TraverseKeyValuesNode( KeyValues *pKeyValues );

protected:
	HOST			*m_pOuter;					// +0x14
};

template < class HOST >
BehaviorTreeNodeFactory_t CBehaviorTreeNodeNPCRootBase< HOST >::GetFactory()
{
	return &CBehaviorTreeNodeNPCRootCreate;
}

// TODO: retail parses "Tree" (loads Path), "Sequence", "Selector", "Interrupter"
// (CheckAgainst, ClearOnInterrupted), the decorators and "Task" nodes (4470 bytes)
template < class HOST >
CBehaviorTreeNodeBase *CBehaviorTreeNodeNPCRootBase< HOST >::TraverseKeyValuesNode( KeyValues *pKeyValues )
{
	return NULL;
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
#define DEFINE_BEHAVIORTREEROOT_FIELDS() \
	DEFINE_FIELD( m_pOuter, FIELD_CLASSPTR ),

#define DEFINE_BEHAVIORTREETASK_FIELDS() \
	DEFINE_FIELD( m_pOuter, FIELD_CLASSPTR ), \
	DEFINE_FIELD( m_iTaskId, FIELD_INTEGER ), \
	DEFINE_FIELD( m_flTaskData, FIELD_FLOAT ), \
	DEFINE_FIELD( m_strTaskData, FIELD_STRING ),

#endif // AI_BEHAVIORTREEHOST_H
