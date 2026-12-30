//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Pulls "puppet" entities through a chain of destinations. "Manipulate <name>" sends an entity
//			through target01 to target16 in order; a name shared by several entities adds them all.
//			Pull speed goes from "outerpullspeed" at the outer radius to "innerpullspeed" at the inner one.
//			Within the inner radius the destination counts as reached.
//
//=============================================================================//

#include "cbase.h"
#include "saverestore_utlvector.h"
#include "saverestore_utlmap.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define MARIONETTIST_MAX_DESTINATIONS	16

struct MarionettistPuppetData
{
	DECLARE_SIMPLE_DATADESC();

	MarionettistPuppetData() : destinationIndex( 0 ), originalMoveType( 0 ), originalMoveCollide( 0 ) {}

	int destinationIndex;
	int originalMoveType;
	int originalMoveCollide;
};

BEGIN_SIMPLE_DATADESC( MarionettistPuppetData )
	DEFINE_FIELD( destinationIndex, FIELD_INTEGER ),
	DEFINE_FIELD( originalMoveType, FIELD_INTEGER ),
	DEFINE_FIELD( originalMoveCollide, FIELD_INTEGER ),
END_DATADESC()

class CMiscMarionettist : public CPointEntity
{
public:
	DECLARE_CLASS( CMiscMarionettist, CPointEntity );
	DECLARE_DATADESC();

	CMiscMarionettist();

	virtual void Spawn( void );
	virtual void Activate( void );

	void MarionettistThink( void );

	void InputManipulate( inputdata_t &inputdata );
	void InputSetInnerDestinationRadius( inputdata_t &inputdata );
	void InputSetInnerPullSpeed( inputdata_t &inputdata );
	void InputSetOuterDestinationRadius( inputdata_t &inputdata );
	void InputSetOuterPullSpeed( inputdata_t &inputdata );

	float GetInterpolatedInnerDestinationRadius( float flTime ) const;
	float GetInterpolatedInnerPullSpeed( float flTime ) const;
	float GetInterpolatedOuterDestinationRadius( float flTime ) const;
	float GetInterpolatedOuterPullSpeed( float flTime ) const;

	void ParseTimeValuePair( const char *pszString, float *pflTime, float *pflValue ) const;

private:
	string_t			m_iszDestinationsNames[MARIONETTIST_MAX_DESTINATIONS];
	CUtlVector<EHANDLE>	m_destinationsList;

	string_t	m_iszSoundScriptStart;
	string_t	m_iszSoundScriptLoop;
	string_t	m_iszSoundScriptEnd;

	float		m_flInnerDestinationRadiusPrevious;
	float		m_flInnerDestinationRadiusNext;
	float		m_flInnerDestinationRadiusInterpolationStart;
	float		m_flInnerDestinationRadiusInterpolationEnd;

	float		m_flInnerPullSpeedPrevious;
	float		m_flInnerPullSpeedNext;
	float		m_flInnerPullSpeedInterpolationStart;
	float		m_flInnerPullSpeedInterpolationEnd;

	float		m_flOuterDestinationRadiusPrevious;
	float		m_flOuterDestinationRadiusNext;
	float		m_flOuterDestinationRadiusInterpolationStart;
	float		m_flOuterDestinationRadiusInterpolationEnd;

	float		m_flOuterPullSpeedPrevious;
	float		m_flOuterPullSpeedNext;
	float		m_flOuterPullSpeedInterpolationStart;
	float		m_flOuterPullSpeedInterpolationEnd;

	bool		m_bIgnoreCollisions;

	CUtlMap< EHANDLE, MarionettistPuppetData, unsigned short > m_dataPayloadPerPuppet;
};

void CMiscMarionettist::Activate( void )
{
	BaseClass::Activate();

	if ( m_iszSoundScriptStart != NULL_STRING )
		PrecacheScriptSound( STRING( m_iszSoundScriptStart ) );

	if ( m_iszSoundScriptLoop != NULL_STRING )
		PrecacheScriptSound( STRING( m_iszSoundScriptLoop ) );

	if ( m_iszSoundScriptEnd != NULL_STRING )
		PrecacheScriptSound( STRING( m_iszSoundScriptEnd ) );

	int nCount = m_dataPayloadPerPuppet.Count();
	for ( int i = nCount - 1; i >= 0; i-- )
	{
		EHANDLE hPuppet = m_dataPayloadPerPuppet.Key( i );
		CBaseEntity *pPuppet = hPuppet;
		if ( m_iszSoundScriptLoop != NULL_STRING )
			pPuppet->EmitSound( STRING( m_iszSoundScriptLoop ) );
	}
}

float CMiscMarionettist::GetInterpolatedInnerDestinationRadius( float flTime ) const
{
	return RemapValClamped( flTime, m_flInnerDestinationRadiusInterpolationStart, m_flInnerDestinationRadiusInterpolationEnd, m_flInnerDestinationRadiusPrevious, m_flInnerDestinationRadiusNext );
}

float CMiscMarionettist::GetInterpolatedInnerPullSpeed( float flTime ) const
{
	return RemapValClamped( flTime, m_flInnerPullSpeedInterpolationStart, m_flInnerPullSpeedInterpolationEnd, m_flInnerPullSpeedPrevious, m_flInnerPullSpeedNext );
}

float CMiscMarionettist::GetInterpolatedOuterDestinationRadius( float flTime ) const
{
	return RemapValClamped( flTime, m_flOuterDestinationRadiusInterpolationStart, m_flOuterDestinationRadiusInterpolationEnd, m_flOuterDestinationRadiusPrevious, m_flOuterDestinationRadiusNext );
}

float CMiscMarionettist::GetInterpolatedOuterPullSpeed( float flTime ) const
{
	return RemapValClamped( flTime, m_flOuterPullSpeedInterpolationStart, m_flOuterPullSpeedInterpolationEnd, m_flOuterPullSpeedPrevious, m_flOuterPullSpeedNext );
}

//-----------------------------------------------------------------------------
// Parses "Time : <seconds> Value : <value>": the Set... inputs blend to the new value over that time
//-----------------------------------------------------------------------------
void CMiscMarionettist::ParseTimeValuePair( const char *pszString, float *pflTime, float *pflValue ) const
{
	char szToken[1024];
	float flTime = 0.0f;
	float flValue = 0.0f;

	pszString = engine->ParseFile( pszString, szToken, sizeof( szToken ) );

	if ( !V_stricmp( "Time", szToken ) )
	{
		pszString = engine->ParseFile( pszString, szToken, sizeof( szToken ) );
		V_stricmp( szToken, ":" );
		pszString = engine->ParseFile( pszString, szToken, sizeof( szToken ) );
		flTime = V_atof( szToken );
	}

	pszString = engine->ParseFile( pszString, szToken, sizeof( szToken ) );

	if ( !V_stricmp( "Value", szToken ) )
	{
		pszString = engine->ParseFile( pszString, szToken, sizeof( szToken ) );
		V_stricmp( szToken, ":" );
		pszString = engine->ParseFile( pszString, szToken, sizeof( szToken ) );
		flValue = V_atof( szToken );
	}

	*pflTime = flTime;
	*pflValue = flValue;
}

void CMiscMarionettist::InputSetInnerDestinationRadius( inputdata_t &inputdata )
{
	const char *pszValue = inputdata.value.String();
	float flCurTime = gpGlobals->curtime;
	float flTime, flValue;
	ParseTimeValuePair( pszValue, &flTime, &flValue );

	m_flInnerDestinationRadiusPrevious = GetInterpolatedInnerDestinationRadius( flCurTime );
	m_flInnerDestinationRadiusInterpolationStart = flCurTime;
	m_flInnerDestinationRadiusNext = flValue;
	m_flInnerDestinationRadiusInterpolationEnd = flCurTime + flTime;
}

void CMiscMarionettist::InputSetInnerPullSpeed( inputdata_t &inputdata )
{
	const char *pszValue = inputdata.value.String();
	float flCurTime = gpGlobals->curtime;
	float flTime, flValue;
	ParseTimeValuePair( pszValue, &flTime, &flValue );

	m_flInnerPullSpeedPrevious = GetInterpolatedInnerPullSpeed( flCurTime );
	m_flInnerPullSpeedInterpolationStart = flCurTime;
	m_flInnerPullSpeedNext = flValue;
	m_flInnerPullSpeedInterpolationEnd = flCurTime + flTime;
}

void CMiscMarionettist::InputSetOuterDestinationRadius( inputdata_t &inputdata )
{
	const char *pszValue = inputdata.value.String();
	float flCurTime = gpGlobals->curtime;
	float flTime, flValue;
	ParseTimeValuePair( pszValue, &flTime, &flValue );

	m_flOuterDestinationRadiusPrevious = GetInterpolatedOuterDestinationRadius( flCurTime );
	m_flOuterDestinationRadiusInterpolationStart = flCurTime;
	m_flOuterDestinationRadiusNext = flValue;
	m_flOuterDestinationRadiusInterpolationEnd = flCurTime + flTime;
}

void CMiscMarionettist::InputSetOuterPullSpeed( inputdata_t &inputdata )
{
	const char *pszValue = inputdata.value.String();
	float flCurTime = gpGlobals->curtime;
	float flTime, flValue;
	ParseTimeValuePair( pszValue, &flTime, &flValue );

	m_flOuterPullSpeedPrevious = GetInterpolatedOuterPullSpeed( flCurTime );
	m_flOuterPullSpeedInterpolationStart = flCurTime;
	m_flOuterPullSpeedNext = flValue;
	m_flOuterPullSpeedInterpolationEnd = flCurTime + flTime;
}

BEGIN_DATADESC( CMiscMarionettist )
	DEFINE_FUNCTION( MarionettistThink ),
	DEFINE_INPUTFUNC( FIELD_STRING, "Manipulate", InputManipulate ),
	DEFINE_INPUTFUNC( FIELD_STRING, "SetInnerDestinationRadius", InputSetInnerDestinationRadius ),
	DEFINE_INPUTFUNC( FIELD_STRING, "SetInnerPullSpeed", InputSetInnerPullSpeed ),
	DEFINE_INPUTFUNC( FIELD_STRING, "SetOuterDestinationRadius", InputSetOuterDestinationRadius ),
	DEFINE_INPUTFUNC( FIELD_STRING, "SetOuterPullSpeed", InputSetOuterPullSpeed ),
	DEFINE_KEYFIELD( m_iszSoundScriptStart, FIELD_STRING, "soundscriptstart" ),
	DEFINE_KEYFIELD( m_iszSoundScriptLoop, FIELD_STRING, "soundscriptloop" ),
	DEFINE_KEYFIELD( m_iszSoundScriptEnd, FIELD_STRING, "soundscriptend" ),
	DEFINE_KEYFIELD( m_iszDestinationsNames[ 0 ], FIELD_STRING, "target01" ),
	DEFINE_KEYFIELD( m_iszDestinationsNames[ 1 ], FIELD_STRING, "target02" ),
	DEFINE_KEYFIELD( m_iszDestinationsNames[ 2 ], FIELD_STRING, "target03" ),
	DEFINE_KEYFIELD( m_iszDestinationsNames[ 3 ], FIELD_STRING, "target04" ),
	DEFINE_KEYFIELD( m_iszDestinationsNames[ 4 ], FIELD_STRING, "target05" ),
	DEFINE_KEYFIELD( m_iszDestinationsNames[ 5 ], FIELD_STRING, "target06" ),
	DEFINE_KEYFIELD( m_iszDestinationsNames[ 6 ], FIELD_STRING, "target07" ),
	DEFINE_KEYFIELD( m_iszDestinationsNames[ 7 ], FIELD_STRING, "target08" ),
	DEFINE_KEYFIELD( m_iszDestinationsNames[ 8 ], FIELD_STRING, "target09" ),
	DEFINE_KEYFIELD( m_iszDestinationsNames[ 9 ], FIELD_STRING, "target10" ),
	DEFINE_KEYFIELD( m_iszDestinationsNames[ 10 ], FIELD_STRING, "target11" ),
	DEFINE_KEYFIELD( m_iszDestinationsNames[ 11 ], FIELD_STRING, "target12" ),
	DEFINE_KEYFIELD( m_iszDestinationsNames[ 12 ], FIELD_STRING, "target13" ),
	DEFINE_KEYFIELD( m_iszDestinationsNames[ 13 ], FIELD_STRING, "target14" ),
	DEFINE_KEYFIELD( m_iszDestinationsNames[ 14 ], FIELD_STRING, "target15" ),
	DEFINE_KEYFIELD( m_iszDestinationsNames[ 15 ], FIELD_STRING, "target16" ),
	DEFINE_KEYFIELD( m_flInnerDestinationRadiusPrevious, FIELD_FLOAT, "innerdestinationradius" ),
	DEFINE_KEYFIELD( m_flInnerPullSpeedPrevious, FIELD_FLOAT, "innerpullspeed" ),
	DEFINE_FIELD( m_flInnerDestinationRadiusNext, FIELD_FLOAT ),
	DEFINE_FIELD( m_flInnerPullSpeedNext, FIELD_FLOAT ),
	DEFINE_KEYFIELD( m_flOuterDestinationRadiusPrevious, FIELD_FLOAT, "outerdestinationradius" ),
	DEFINE_KEYFIELD( m_flOuterPullSpeedPrevious, FIELD_FLOAT, "outerpullspeed" ),
	DEFINE_FIELD( m_flOuterDestinationRadiusNext, FIELD_FLOAT ),
	DEFINE_FIELD( m_flOuterPullSpeedNext, FIELD_FLOAT ),
	DEFINE_KEYFIELD( m_bIgnoreCollisions, FIELD_BOOLEAN, "ignorecollisions" ),
	DEFINE_FIELD( m_flInnerDestinationRadiusInterpolationStart, FIELD_TIME ),
	DEFINE_FIELD( m_flInnerDestinationRadiusInterpolationEnd, FIELD_TIME ),
	DEFINE_FIELD( m_flInnerPullSpeedInterpolationStart, FIELD_TIME ),
	DEFINE_FIELD( m_flInnerPullSpeedInterpolationEnd, FIELD_TIME ),
	DEFINE_FIELD( m_flOuterDestinationRadiusInterpolationStart, FIELD_TIME ),
	DEFINE_FIELD( m_flOuterDestinationRadiusInterpolationEnd, FIELD_TIME ),
	DEFINE_FIELD( m_flOuterPullSpeedInterpolationStart, FIELD_TIME ),
	DEFINE_FIELD( m_flOuterPullSpeedInterpolationEnd, FIELD_TIME ),
	DEFINE_UTLVECTOR( m_destinationsList, FIELD_EHANDLE ),
	DEFINE_UTLMAP( m_dataPayloadPerPuppet, FIELD_EHANDLE, FIELD_EMBEDDED ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( misc_marionettist, CMiscMarionettist );

CMiscMarionettist::CMiscMarionettist() : BaseClass()
{
	m_dataPayloadPerPuppet.SetLessFunc( DefLessFunc( EHANDLE ) );
}

void CMiscMarionettist::Spawn( void )
{
	BaseClass::Spawn();

#ifdef _MSC_VER
	for ( int i = 0; i < MARIONETTIST_MAX_DESTINATIONS; i++ )
	{
		if ( m_iszDestinationsNames[i] == NULL_STRING )
			continue;

		CBaseEntity *pDestination = NULL;
		while ( ( pDestination = gEntList.FindEntityByName( pDestination, STRING( m_iszDestinationsNames[i] ) ) ) != NULL )
		{
			m_destinationsList.AddToTail( pDestination );
		}
	}
#else
	for ( string_t *pName = m_iszDestinationsNames; pName != &m_iszDestinationsNames[MARIONETTIST_MAX_DESTINATIONS]; pName++ )
	{
		if ( *pName == NULL_STRING )
			continue;

		CBaseEntity *pLast = NULL;
		while ( CBaseEntity *pDestination = gEntList.FindEntityByName( pLast, STRING( *pName ) ) )
		{
			m_destinationsList.AddToTail( pDestination );
			pLast = pDestination;
		}
	}
#endif

	// Destinations are looked up once, here. If none was found, Manipulate reads past the empty list.
	m_flInnerDestinationRadiusNext = m_flInnerDestinationRadiusPrevious;
	m_flInnerPullSpeedNext = m_flInnerPullSpeedPrevious;
	m_flOuterDestinationRadiusNext = m_flOuterDestinationRadiusPrevious;
	m_flOuterPullSpeedNext = m_flOuterPullSpeedPrevious;

	float flCurTime = gpGlobals->curtime;
	m_flInnerDestinationRadiusInterpolationStart = flCurTime;
	m_flInnerDestinationRadiusInterpolationEnd = flCurTime;
	m_flInnerPullSpeedInterpolationStart = flCurTime;
	m_flInnerPullSpeedInterpolationEnd = flCurTime;
	m_flOuterDestinationRadiusInterpolationStart = flCurTime;
	m_flOuterDestinationRadiusInterpolationEnd = flCurTime;
	m_flOuterPullSpeedInterpolationStart = flCurTime;
	m_flOuterPullSpeedInterpolationEnd = flCurTime;

	SetThink( &CMiscMarionettist::MarionettistThink );
	SetNextThink( TICK_NEVER_THINK );
}

void CMiscMarionettist::MarionettistThink( void )
{
	int nCount = m_dataPayloadPerPuppet.Count();
	if ( nCount == 0 )
	{
		SetNextThink( TICK_NEVER_THINK );
		return;
	}

	float flCurTime = gpGlobals->curtime;
	float flInnerRadius = GetInterpolatedInnerDestinationRadius( flCurTime );
	float flInnerSpeed = GetInterpolatedInnerPullSpeed( flCurTime );
	float flOuterRadius = GetInterpolatedOuterDestinationRadius( flCurTime );
	float flOuterSpeed = GetInterpolatedOuterPullSpeed( flCurTime );

	for ( int i = nCount - 1; i >= 0; i-- )
	{
		EHANDLE hPuppet = m_dataPayloadPerPuppet.Key( i );
		if ( !hPuppet.IsValid() )
		{
			m_dataPayloadPerPuppet.RemoveAt( i );
			continue;
		}

		CBaseEntity *pPuppet = hPuppet;
		if ( !pPuppet )
		{
			m_dataPayloadPerPuppet.RemoveAt( i );
			continue;
		}

		MarionettistPuppetData &data = m_dataPayloadPerPuppet[i];
		CBaseEntity *pDestination = m_destinationsList[data.destinationIndex];

		Vector vecPuppet = pPuppet->GetAbsOrigin();
		Vector vecDestination = pDestination->GetAbsOrigin();
		float flDist = vecPuppet.DistTo( vecDestination );
		if ( flDist < flInnerRadius )
		{
			data.destinationIndex++;
			if ( data.destinationIndex >= m_destinationsList.Count() )
			{
				if ( m_bIgnoreCollisions )
				{
					pPuppet->SetMoveType( (MoveType_t)data.originalMoveType, (MoveCollide_t)data.originalMoveCollide );

					IPhysicsObject *pPhysics = pPuppet->VPhysicsGetObject();
					if ( pPhysics )
					{
						pPhysics->SetPosition( pPuppet->GetAbsOrigin(), pPuppet->GetAbsAngles(), true );
						pPhysics->Wake();
					}
				}

				if ( m_iszSoundScriptLoop != NULL_STRING )
					pPuppet->StopSound( STRING( m_iszSoundScriptLoop ) );

				if ( m_iszSoundScriptEnd != NULL_STRING )
					pPuppet->EmitSound( STRING( m_iszSoundScriptEnd ) );

				m_dataPayloadPerPuppet.RemoveAt( i );
			}
			continue;
		}

		Vector vecDir = ( vecDestination - vecPuppet ).Normalized();

		float flSpeed = RemapValClamped( flDist, flInnerRadius, flOuterRadius, flInnerSpeed, flOuterSpeed );
		Vector vecVelocity = vecDir * flSpeed;

		if ( pPuppet->GetMoveType() == MOVETYPE_VPHYSICS )
		{
			IPhysicsObject *pPhysics = pPuppet->VPhysicsGetObject();
			if ( pPhysics )
			{
				pPhysics->SetVelocityInstantaneous( &vecVelocity, NULL );
			}
		}
		else
		{
			pPuppet->SetAbsVelocity( vecVelocity );
		}
	}

	SetNextThink( flCurTime );
}

void CMiscMarionettist::InputManipulate( inputdata_t &inputdata )
{
	const char *pszName = inputdata.value.String();
	CBaseEntity *pPuppet = gEntList.FindEntityByName( NULL, pszName, this, inputdata.pActivator, inputdata.pCaller );
	if ( !pPuppet )
		return;

	float flCurTime = gpGlobals->curtime;

	MarionettistPuppetData data;
	data.destinationIndex = 0;
	data.originalMoveType = pPuppet->GetMoveType();
	data.originalMoveCollide = pPuppet->GetMoveCollide();

	m_dataPayloadPerPuppet.Insert( pPuppet, data );

	if ( m_bIgnoreCollisions )
	{
		IPhysicsObject *pPhysics = pPuppet->VPhysicsGetObject();
		if ( pPhysics )
		{
			pPhysics->Sleep();
		}

		// "ignorecollisions": goes through everything until it reaches the last destination.
		pPuppet->SetMoveType( MOVETYPE_NOCLIP );
	}

	if ( m_iszSoundScriptStart != NULL_STRING )
		pPuppet->EmitSound( STRING( m_iszSoundScriptStart ) );

	if ( m_iszSoundScriptLoop != NULL_STRING )
		pPuppet->EmitSound( STRING( m_iszSoundScriptLoop ) );

	SetNextThink( flCurTime );
}
