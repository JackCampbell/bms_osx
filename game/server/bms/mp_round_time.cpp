//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Overrides and adjusts the warmup and round timers
//
//=============================================================================//

#include "cbase.h"
#include "GameEventListener.h"
#include "bm_mp_gamerules.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CTraceFilterTargetName : public CTraceFilterSimple
{
public:
	CTraceFilterTargetName( const IHandleEntity *passentity, int collisionGroup, const char *pszTargetName )
		: CTraceFilterSimple( passentity, collisionGroup ), m_pszTargetName( pszTargetName )
	{
	}

	virtual bool ShouldHitEntity( IHandleEntity *pHandleEntity, int contentsMask );

private:
	const char *m_pszTargetName;
};

bool CTraceFilterTargetName::ShouldHitEntity( IHandleEntity *pHandleEntity, int contentsMask )
{
	CBaseEntity *pEntity = EntityFromEntityHandle( pHandleEntity );
	if ( !pEntity )
		return false;

	if ( pEntity->NameMatches( m_pszTargetName ) )
		return false;

	return CTraceFilterSimple::ShouldHitEntity( pHandleEntity, contentsMask );
}

class CRoundTime : public CPointEntity, private IGameEventListener2
{
public:
	DECLARE_CLASS( CRoundTime, CPointEntity );
	DECLARE_DATADESC();

	CRoundTime();
	~CRoundTime();

	void InputAddRoundTime( inputdata_t &inputdata );
	void InputRemoveRoundTime( inputdata_t &inputdata );
	void InputAddWarmupTime( inputdata_t &inputdata );
	void InputRemoveWarmupTime( inputdata_t &inputdata );

	virtual void FireGameEvent( IGameEvent *event );

private:
	int m_iWarmupTime;
	int m_iRoundTime;
};

BEGIN_DATADESC( CRoundTime )
	DEFINE_KEYFIELD( m_iWarmupTime, FIELD_INTEGER, "WarmupTime" ),
	DEFINE_KEYFIELD( m_iRoundTime, FIELD_INTEGER, "RoundTime" ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "AddRoundTime", InputAddRoundTime ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "RemoveRoundTime", InputRemoveRoundTime ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "AddWarmupTime", InputAddWarmupTime ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "RemoveWarmupTime", InputRemoveWarmupTime ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( mp_round_time, CRoundTime );

CRoundTime::~CRoundTime()
{
	gameeventmanager->RemoveListener( this );
}

void CRoundTime::InputRemoveRoundTime( inputdata_t &inputdata )
{
	if ( BlackMesaMPGameRules()->GetCurrentState() != BM_MP_STATE_ROUND )
		return;

	int nSeconds = MAX( inputdata.value.Int(), 0 );
	BlackMesaMPGameRules()->GetState( BM_MP_STATE_ROUND )->RemoveTime( nSeconds );
}

void CRoundTime::InputRemoveWarmupTime( inputdata_t &inputdata )
{
	if ( BlackMesaMPGameRules()->GetCurrentState() != BM_MP_STATE_WARMUP )
		return;

	int nSeconds = MAX( inputdata.value.Int(), 0 );
	BlackMesaMPGameRules()->GetState( BM_MP_STATE_WARMUP )->RemoveTime( nSeconds );
}

void CRoundTime::InputAddWarmupTime( inputdata_t &inputdata )
{
	if ( BlackMesaMPGameRules()->GetCurrentState() != BM_MP_STATE_WARMUP )
		return;

	int nSeconds = MAX( inputdata.value.Int(), 0 );
	BlackMesaMPGameRules()->GetState( BM_MP_STATE_WARMUP )->AddTime( nSeconds );
}

void CRoundTime::FireGameEvent( IGameEvent *event )
{
	if ( m_iWarmupTime )
		BlackMesaMPGameRules()->GetState( BM_MP_STATE_WARMUP )->SetTimeLeft( m_iWarmupTime );

	if ( m_iRoundTime == 0 )
		BlackMesaMPGameRules()->GetState( BM_MP_STATE_ROUND )->SetTimeLeft( m_iRoundTime );
}

void CRoundTime::InputAddRoundTime( inputdata_t &inputdata )
{
	if ( BlackMesaMPGameRules()->GetCurrentState() != BM_MP_STATE_ROUND )
		return;

	int nSeconds = MAX( inputdata.value.Int(), 0 );
	BlackMesaMPGameRules()->GetState( BM_MP_STATE_ROUND )->AddTime( nSeconds );
}

CRoundTime::CRoundTime()
{
	m_iWarmupTime = 0;
	m_iRoundTime = 0;
	gameeventmanager->AddListener( this, "warmup_start", true );
}
