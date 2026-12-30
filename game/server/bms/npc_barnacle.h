//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#ifndef NPC_BARNACLE_H
#define NPC_BARNACLE_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_basenpc.h"
#include "studio.h"
#include "physics_prop_ragdoll.h"

class CNPC_Barnacle;


#define BARNACLE_PULL_SPEED			96					// top speed in units/s; the pull comes in waves that average about 60
#define BARNACLE_KILL_VICTIM_DELAY	5 // how many seconds after pulling prey in to gib them. 

// Tongue
#define BARNACLE_TONGUE_POINTS	8

#define BARNACLE_MIN_PULL_TIME	3.0f					// seconds; players and props close to the mouth are pulled slower

#define NUM_BARNACLE_GIBS	4

// Map spawnflags 65536, 131072, 262144 and 524288
#define	SF_BARNACLE_CHEAP_DEATH	(1<<16)	// Don't spawn as many gibs
#define	SF_BARNACLE_AMBUSH	(1<<17)	// Start with tongue retracted and wait for input.
#define	SF_BARNACLE_TONGUE_HITS_WATER	(1<<18)			// the tongue stops at the water surface
#define	SF_BARNACLE_NO_HEAD_GIB	(1<<19)					// no human skull among the death gibs

// when true, causes the barnacle's visible tongue to offset
// from the physical one when pulling the player.
#define BARNACLE_USE_TONGUE_OFFSET 0


//-----------------------------------------------------------------------------
// Purpose: This is the entity we place at the top & bottom of the tongue, to create a vphysics spring
//-----------------------------------------------------------------------------
class CBarnacleTongueTip : public CBaseAnimating
{
	DECLARE_CLASS( CBarnacleTongueTip, CBaseAnimating );

public:
	DECLARE_DATADESC();

	virtual void Spawn( void );
	virtual void UpdateOnRemove( );
	virtual void VPhysicsUpdate( IPhysicsObject *pPhysics );

	virtual int	UpdateTransmitState( void );
	bool						CreateSpring( CBaseAnimating *pTongueRoot );
	static CBarnacleTongueTip	*CreateTongueTip( CNPC_Barnacle *pBarnacle, CBaseAnimating *pTongueRoot, const Vector &vecOrigin, const QAngle &vecAngles );
	static CBarnacleTongueTip	*CreateTongueRoot( const Vector &vecOrigin, const QAngle &vecAngles );

	IPhysicsSpring			*m_pSpring;

private:
	CHandle<CNPC_Barnacle>	m_hBarnacle;
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CNPC_Barnacle : public CAI_BaseNPC
{
	DECLARE_CLASS( CNPC_Barnacle, CAI_BaseNPC );
public:
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CNPC_Barnacle();
	~CNPC_Barnacle();

	void			Spawn( void );
	virtual void	Activate( void );
	void			Precache( void );
	Class_T			Classify ( void );
	virtual void	ComputeWorldSpaceSurroundingBox( Vector *pVecWorldMins, Vector *pVecWorldMaxs );
	virtual void	HandleAnimEvent( animevent_t *pEvent );
	void			Event_Killed( const CTakeDamageInfo &info );
	int				OnTakeDamage_Alive( const CTakeDamageInfo &info );
	void			PlayerHasIlluminatedNPC( CBasePlayer *pPlayer, float flDot );

	// The tongue's vphysics updated
	void InputTongueTipUpdated( inputdata_t &inputdata );

private:
	void SetAltitude( float flAltitude );
	void SprayBlood();
	void SpawnDeathGibs( void );

	CBaseEntity* TongueTouchEnt ( float *pflLength );
	void BarnacleThink ( void );
	void SwallowPrey( void );
	void WaitTillDead ( void );
 	void AttachTongueToTarget( CBaseEntity *pTouchEnt, Vector vecGrabPos );
	CRagdollProp *AttachRagdollToTongue( CBaseAnimating *pAnimating );
	void RemoveRagdoll( bool bDestroyRagdoll );
	void LostPrey( bool bRemoveRagdoll );
	void BitePrey( void );

	// Updates the tongue length
	void UpdateTongue( void );

	// Spit out the prey; add physics force!
	void SpitPrey();


	// What type of enemy do we have?
	bool IsEnemyAPlayer();
	bool IsEnemyARagdoll();
	bool IsEnemyAPhysicsObject();
	bool IsEnemyAnNPC();

	bool CanPickup( CBaseCombatCharacter *pBCC );

	// Allows the ragdoll to settle before biting it
	bool WaitForRagdollToSettle( float flBiteZOffset );

	// Allows the physics prop to settle before biting it
	bool WaitForPhysicsObjectToSettle( float flBiteZOffset );

	// Play a scream right before biting
	void PlayLiftingScream( float flBiteZOffset );

	// Pulls the prey upward toward the mouth
	void PullEnemyTorwardsMouth( bool bAdjustEnemyOrigin );

	// Lift the prey stuck to our tongue up towards our mouth
	void LiftPrey( void );
	void LiftPlayer( float flBiteZOffset );
	void LiftRagdoll( float flBiteZOffset );
	void LiftPhysicsObject( float flBiteZOffset );
	void LiftNPC( float flBiteZOffset );

	void UpdatePlayerConstraint( void );

	void InputDropTongue( inputdata_t &inputdata );
	void InputSetDropTongueSpeed( inputdata_t &inputdata );
	void DropTongue( void );
	void InitTonguePosition( void );



	void InputLetGo( inputdata_t &inputdata );

	const impactdamagetable_t &GetPhysicsImpactDamageTable( void );

	static const char	*m_szGibNames[NUM_BARNACLE_GIBS];

#if BARNACLE_USE_TONGUE_OFFSET
	// Static because only one barnacle can be holding the player
	// at a time, and because it's not really a big deal if it
	// resets to zero after reload.
	const static Vector				m_svPlayerHeldTipOffset;
#endif

	DEFINE_CUSTOM_AI;

	bool						m_bLiftingPrey;			// 0xe36: true when the prey's on the tongue and being lifted to the mouth
	bool						m_bSwallowingPrey;		// 0xe37: if it's a human, true while the barnacle chews it and swallows it whole.
	bool						m_bPlayedPullSound;		// 0xe38
	bool						m_bPlayerWasStanding;	// 0xe39
	int							m_cGibs;				// 0xe3c: barnacle loads up on gibs each time it kills something.
	int							m_nSpitAttachment;		// 0xe40
	int							m_nBloodColor;			// 0xe44
	int							m_nShakeCount;			// 0xe48
	int							m_iGrabbedBoneIndex;	// 0xe4c
	float						m_flDigestFinish;		// 0xe50: time at which we've finished digesting something we chewed
	float						m_flVictimHeight;		// 0xe54
	float						m_flNextBloodTime;		// 0xe58
	float						m_flBarnaclePullSpeed;	// 0xe5c
	float						m_flLocalTimer;			// 0xe60
	float						m_flRestUnitsAboveGround;	// 0xe64
	float						m_flLastPull;			// 0xe68
	CSimpleSimTimer				m_StuckTimer;			// 0xe6c

	CNetworkVar( float, m_flAltitude );					// 0xe70

	// Tongue spline points
	CNetworkVar( Vector, m_vecRoot );					// 0xe74
	CNetworkVar( Vector, m_vecTip );					// 0xe80
	CNetworkVar( Vector, m_vecTipDrawOffset );			// 0xe8c
	bool						m_bSwallowingBomb;		// 0xe98: unused, kept for the retail layout

	COutputEHANDLE				m_OnGrab;				// 0xe9c
	COutputEHANDLE				m_OnRelease;			// 0xeb4

	EHANDLE						m_hLastSpitEnemy;		// 0xecc

	// Tongue tip & root
	CHandle<CBarnacleTongueTip>	m_hTongueRoot;			// 0xed0
	CHandle<CBarnacleTongueTip>	m_hTongueTip;			// 0xed4
	CHandle<CRagdollProp>		m_hRagdoll;				// 0xed8
	IPhysicsConstraint			*m_pConstraint;			// 0xedc
	matrix3x4_t					m_pRagdollBones[MAXSTUDIOBONES];	// 0xee0

	Vector						m_vecBloodPos;			// 0x26e0
	Vector						m_vLastEnemyPos;		// 0x26ec
	// sizeof 0x26f8
};


//-----------------------------------------------------------------------------
// What type of enemy do we have?
//-----------------------------------------------------------------------------
inline bool CNPC_Barnacle::IsEnemyAPlayer()
{
	return GetEnemy() && GetEnemy()->IsPlayer();
}

inline bool CNPC_Barnacle::IsEnemyARagdoll()
{
	return m_hRagdoll != NULL;
}

inline bool CNPC_Barnacle::IsEnemyAPhysicsObject()
{
	return !m_hRagdoll && GetEnemy() && !GetEnemy()->IsPlayer() && 
		!GetEnemy()->MyNPCPointer() && (GetEnemy()->GetMoveType() == MOVETYPE_VPHYSICS);
}

inline bool CNPC_Barnacle::IsEnemyAnNPC()
{
	return !IsEnemyARagdoll() && (GetEnemy()->MyNPCPointer() != NULL);
}

// enumerate entities that match a set of edict flags into a static array
class CTongueEntitiesEnum : public IPartitionEnumerator
{
public:
	CTongueEntitiesEnum( CBaseEntity **pList, int listMax )
	{
		m_pList = pList;
		m_nListMax = listMax;
		m_nCount = 0;
	}

	// This gets called	by the enumeration methods with each element
	// that passes the test.
	virtual IterationRetval_t EnumElement( IHandleEntity *pHandleEntity )
	{
		CBaseEntity *pEntity = gEntList.GetBaseEntity( pHandleEntity->GetRefEHandle() );
		if ( pEntity )
		{
			if ( !AddToList( pEntity ) )
				return ITERATION_STOP;
		}
		return ITERATION_CONTINUE;
	}
	
	int GetCount() { return m_nCount; }
	bool AddToList( CBaseEntity *pEntity )
	{
		m_pList[m_nCount] = pEntity;
		++m_nCount;
		return ( m_nCount < m_nListMax );
	}
	
private:
	int				m_nListMax;
	int				m_nCount;
	CBaseEntity		**m_pList;
};


#endif // NPC_BARNACLE_H
