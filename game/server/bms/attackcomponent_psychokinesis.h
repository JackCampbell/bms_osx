//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Lifts physics objects (or summons them through portals) and hurls
//			them at a target
//
//=============================================================================//

#ifndef ATTACKCOMPONENT_PSYCHOKINESIS_H
#define ATTACKCOMPONENT_PSYCHOKINESIS_H
#ifdef _WIN32
#pragma once
#endif

#include "attackcomponent_base.h"
#include "utlvector.h"
#include "vphysics_interface.h"

class CBaseEntity;
class CBaseCombatCharacter;

//-----------------------------------------------------------------------------
// How to use it: select objects with FindAndSelect..., then LaunchSelectedObjects; or LaunchTeleportedObjects to make
// new ones. Every object then waits, is lifted, hangs in the air, and is thrown, each for its own time. The times are
// at least 0.0625 s.
//
// Implemented by entities that want to know when their objects are lifted and thrown
//-----------------------------------------------------------------------------
abstract_class IPsychokinesisEventListener
{
public:
	virtual ~IPsychokinesisEventListener() = default;

	virtual void OnPsychokinesisObjectLifted( CBaseEntity *pObject, bool bSummoned ) = 0;
	virtual void OnPsychokinesisObjectLaunched( CBaseEntity *pObject, bool bSummoned ) = 0;
};

struct PsychokinesisSummonConfiguration
{
	float		m_flWeight;								// chance, compared with the others
	string_t	m_strModelName;
};

struct PsychokinesisSummonPosition
{
	Vector		m_vecPosition;
	QAngle		m_angRotation;
};

struct PsychokinesisAttackConfiguration
{
	PsychokinesisAttackConfiguration() : m_pLaunchTargetEntity( NULL ), m_pPossiblePsychokinesisEventListener( NULL ) {}

	float			m_flDelayTime;
	float			m_flDelayTimeIncrement;				// added once more for every further object, so they don't all rise together
	float			m_flLiftTime;
	Vector			m_vecLiftDirection;
	float			m_flLiftForceStarting;				// all forces are accelerations, the mass doesn't matter
	float			m_flLiftForceEnding;
	float			m_flHoldTime;
	float			m_flHoldTimeIncrement;
	float			m_flLaunchTime;
	float			m_flLaunchForceStarting;
	float			m_flLaunchForceEnding;				// must not be the same as Starting, see STATE_LAUNCH
	CBaseEntity		*m_pLaunchTargetEntity;
	CBaseEntity		*m_pPossiblePsychokinesisEventListener;
	CUtlVector<PsychokinesisSummonPosition>	m_TeleportDestinations;
	CUtlVector<PsychokinesisSummonConfiguration>	m_SummonConfigurations;
};

struct PsychokinesisObjectControllerConfiguration
{
	float					m_flDelayTime;
	float					m_flLiftTime;
	Vector					m_vecLiftDirection;
	float					m_flLiftForceStarting;
	float					m_flLiftForceEnding;
	float					m_flHoldTime;
	float					m_flLaunchTime;
	float					m_flLaunchForceStarting;
	float					m_flLaunchForceEnding;
	CBaseEntity				*m_pPsychokinesisObject;
	CBaseEntity				*m_pLaunchTargetEntity;
	CBaseCombatCharacter	*m_pParentCombatCharacter;
	bool					m_bShouldSummonObject;
	string_t				m_strSummonedObjectModelName;
	Vector					m_vecSummonedObjectPosition;
	QAngle					m_angSummonedObjectRotation;
	CBaseEntity				*m_pPossiblePsychokinesisEventListener;
};

//-----------------------------------------------------------------------------
// Drives one object: delay, lift, hold, launch
//-----------------------------------------------------------------------------
class CPsychokinesisObjectController
{
public:
	DECLARE_CLASS_NOBASE( CPsychokinesisObjectController );
	DECLARE_DATADESC();

	enum State : int
	{
		STATE_INIT = 0,
		STATE_DELAY,
		STATE_LIFT,
		STATE_HOLD,
		STATE_LAUNCH,
		STATE_FINISHED,

		STATE_COUNT
	};

	CPsychokinesisObjectController();
#ifdef BMS_WIN32_SERVER
	virtual ~CPsychokinesisObjectController() = default;
#else
	virtual ~CPsychokinesisObjectController() {}
#endif

	CBaseEntity *GetPsychokinesisObject();
	CBaseEntity *GetPsychokinesisObject() const;
	void ConfigureObjectController( const PsychokinesisObjectControllerConfiguration &config );
	void SetPhysicsMotionController( IPhysicsMotionController *pController );
	void OnRestore();
	bool IsFinished() const;
	Vector ComputeForceVector();
	void Terminate();
	void GotoState( const State &state );
	void OnBeginState( const State &state );
	void OnEndState( const State &state );
	void Tick( float flFrameTime );

	bool ValidateAndUnpackPsychokinesisObject( CBaseEntity **ppObject, IPhysicsObject **ppPhysicsObject );
	bool ValidateAndUnpackPsychokinesisEventListener( IPsychokinesisEventListener **ppListener );

private:
	float							m_ArrayStateTimeTargets[STATE_COUNT];	// 0x4
	CHandle<CBaseEntity>			m_hPsychokinesisObject;					// 0x1c
	CHandle<CBaseEntity>			m_hLaunchTargetEntity;					// 0x20
	CHandle<CBaseCombatCharacter>	m_hParentCombatCharacter;				// 0x24
	IPhysicsMotionController		*m_pPhysicsMotionController;			// 0x28
	float							m_flLiftForceStarting;					// 0x2c
	float							m_flLiftForceEnding;					// 0x30
	float							m_flLaunchForceStarting;				// 0x34
	float							m_flLaunchForceEnding;					// 0x38
	bool							m_bWasGravityEnabledOriginally;			// 0x3c
	bool							m_bWasDragEnabledOriginally;			// 0x3d
	Vector							m_vecLaunchTargetDirection;				// 0x40
	Vector							m_vecDesiredLiftDirection;				// 0x4c
	bool							m_bShouldSummonObject;					// 0x58
	string_t						m_strSummonedObjectModelName;			// 0x5c
	Vector							m_vecSummonedObjectPosition;			// 0x60
	QAngle							m_angSummonedObjectRotation;			// 0x6c
	CHandle<CBaseEntity>			m_hPossiblePsychokinesisEventListener;	// 0x78
	State							m_StateCurrent;							// 0x7c
};

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
class CAttackComponentPsychokinesis : public CAttackComponentBase, public IMotionEvent
{
public:
	DECLARE_CLASS( CAttackComponentPsychokinesis, CAttackComponentBase );
	DECLARE_DATADESC();

	CAttackComponentPsychokinesis() : m_pPhysicsMotionController( NULL ) {}
	virtual ~CAttackComponentPsychokinesis();

	virtual void Tick( float flFrameTime );
	virtual void OnRestore();

	virtual simresult_e Simulate( IPhysicsMotionController *pController, IPhysicsObject *pObject, float deltaTime, Vector &linear, AngularImpulse &angular );

	static bool ForgetSharedPsychokinesisObject( CBaseEntity *pObject );
	static bool IsPsychokinesisObjectValid( const CBaseEntity *pObject );
	static bool ContainsSharedPsychokinesisObject( const CBaseEntity *pObject );
	static bool RememberSharedPsychokinesisObject( CBaseEntity *pObject );

	void EnsurePhysicsMotionControllerReady();
	bool IsMassCenterOfPhysicsObjectVisibleAtOffset( const CBaseEntity *pObject, Vector vecOffset ) const;
	void LaunchTeleportedObjects( const PsychokinesisAttackConfiguration &config );
	void LaunchSelectedObjects( const PsychokinesisAttackConfiguration &config );
	bool SelectPsychokinesisObject( CBaseEntity *pObject );
	bool FindAndSelectPsychokinesisObjectsByQuery( int nMaxObjects, float flMinMass, float flMaxMass, const Vector &vecOrigin, float flRadius, bool bRequireVisibility );
	bool FindAndSelectPsychokinesisObjectsByName( const char *pszName, int nMaxObjects, float flMinMass, float flMaxMass, const Vector &vecOrigin, float flRadius, bool bRequireVisibility );

	static CUtlVector<CBaseEntity *> s_SharedQueuedPsychokinesisObjectsList;

private:
	CUtlVector< CHandle<CBaseEntity> >			m_SelectedPsychokinesisObjectsList;		// 0x10
	CUtlVector< CHandle<CBaseEntity> >			m_LaunchedPsychokinesisObjectsList;		// 0x24
	CUtlVector<CPsychokinesisObjectController>	m_PsychokinesisObjectControllersList;	// 0x38
	IPhysicsMotionController					*m_pPhysicsMotionController;			// 0x4c
};

#endif // ATTACKCOMPONENT_PSYCHOKINESIS_H
