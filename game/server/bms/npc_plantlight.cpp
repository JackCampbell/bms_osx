//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Xen light plant. Retracts when threatened, the stalker variant
//			turns towards the nearest player.
//
//=============================================================================//

#include "cbase.h"
#include "ai_default.h"
#include "ai_task.h"
#include "ai_schedule.h"
#include "ai_basenpc.h"
#include "activitylist.h"
#include "soundent.h"
#include "vstdlib/random.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Lamp plant. Damage and nearby noise make it pull in and go dark for 8 to 13 s. It can't be killed.
// npc_plantlight and npc_plantlight_stalker are the same class: the key planttype (0 or 1) decides which one you get,
// not the entity name.

ConVar xen_plantlight_delay( "xen_plantlight_delay", "8", 0, "Time until the plant extends again after being threatened." );
ConVar xen_plantlight_delay_variance( "xen_plantlight_delay_variance", "5", 0, "Variance range for the plantlight delay." );
ConVar xen_plantlight_track_distance( "xen_plantlight_track_distance", "500", 0, "Maximum distance to track player." );	// Stalker only
// Deg/s when the player is right behind it. Turns more slowly the closer it is to facing the player.
ConVar xen_plantlight_track_speed( "xen_plantlight_track_speed", "150", 0, "Rate of rotation for player tracking." );

Activity ACT_IDLE_EXTEND_1;
Activity ACT_IDLE_EXTEND_2;
Activity ACT_IDLE_EXTEND_3;
Activity ACT_EXTEND_1;
Activity ACT_EXTEND_2;
Activity ACT_EXTEND_3;
Activity ACT_IDLE_RETRACT_1;
Activity ACT_IDLE_RETRACT_2;
Activity ACT_IDLE_RETRACT_3;
Activity ACT_RETRACT_1;
Activity ACT_RETRACT_2;
Activity ACT_RETRACT_3;
Activity ACT_FLINCH_1;
Activity ACT_FLINCH_2;
Activity ACT_FLINCH_3;

#define PLANTLIGHT_MODEL			"models/props_xen/xen_protractinglight.mdl"
#define PLANTLIGHT_STALKER_MODEL	"models/props_xen/xen_plantlightstalker.mdl"

enum
{
	PLANTLIGHT_TYPE_NORMAL = 0,
	PLANTLIGHT_TYPE_STALKER,
};

//=============================================================================
class CNPCPlantLight : public CAI_BaseNPC
{
	DECLARE_CLASS( CNPCPlantLight, CAI_BaseNPC );
	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();
	DEFINE_CUSTOM_AI;

public:
	CNPCPlantLight()
	{
		m_iActivityVariation = RandomInt( 0, 2 );
		m_fTimeFrightenedUntil = 0;
		m_flLastIntensityTime = 0;
	}

	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual void	Think( void );
	virtual void	Event_Killed( const CTakeDamageInfo &info );
	virtual int		OnTakeDamage_Alive( const CTakeDamageInfo &info );
	virtual void	StartTask( const Task_t *pTask );
	virtual bool	QueryHearSound( CSound *pSound );
#ifndef _MSC_VER
	inline
#else
	__declspec(noinline)
#endif
	void			RestoreTargetIntensity( void )
	{
		m_intensityTargeted = m_fLightIndensity;
	}

private:
	Activity		GetIdleExtendActivity( void )
	{
		switch ( m_iActivityVariation )
		{
		case 0:		return ACT_IDLE_EXTEND_1;
		case 1:		return ACT_IDLE_EXTEND_2;
		case 2:		return ACT_IDLE_EXTEND_3;
		}

		return ACT_IDLE_EXTEND_1;
	}

	Activity		GetExtendActivity( void )
	{
		switch ( m_iActivityVariation )
		{
		case 0:		return ACT_EXTEND_1;
		case 1:		return ACT_EXTEND_2;
		case 2:		return ACT_EXTEND_3;
		}

		return ACT_EXTEND_1;
	}

	Activity		GetIdleRetractActivity( void )
	{
		switch ( m_iActivityVariation )
		{
		case 0:		return ACT_IDLE_RETRACT_1;
		case 1:		return ACT_IDLE_RETRACT_2;
		case 2:		return ACT_IDLE_RETRACT_3;
		}

		return ACT_IDLE_RETRACT_1;
	}

	Activity		GetRetractActivity( void )
	{
		switch ( m_iActivityVariation )
		{
		case 0:		return ACT_RETRACT_1;
		case 1:		return ACT_RETRACT_2;
		case 2:		return ACT_RETRACT_3;
		}

		return ACT_RETRACT_1;
	}

	void			Frighten( void )
	{
#ifdef _MSC_VER
		bool bWasFrightened = ( m_fTimeFrightenedUntil > gpGlobals->curtime );

		m_fTimeFrightenedUntil = gpGlobals->curtime + xen_plantlight_delay.GetFloat() + RandomFloat( 0, xen_plantlight_delay_variance.GetFloat() );

		// Already hiding: only the time gets longer
		if ( bWasFrightened )
			return;
#else
		float flCurTime = gpGlobals->curtime;
		float flOldTime = m_fTimeFrightenedUntil;

		m_fTimeFrightenedUntil = flCurTime + xen_plantlight_delay.GetFloat() + RandomFloat( 0, xen_plantlight_delay_variance.GetFloat() );

		if ( flOldTime > flCurTime )
			return;
#endif

		if ( GetActivity() == GetExtendActivity() )
		{
			SetActivity( GetIdleRetractActivity() );
		}
		else
		{
			SetActivity( GetRetractActivity() );
		}
	}

	void			TrackNearestPlayer( void )
	{
		Vector vecOrigin = GetAbsOrigin();
#ifdef _MSC_VER
		CBasePlayer *pNearest = NULL;
		float flMaxDist = xen_plantlight_track_distance.GetFloat();
		float flMaxDistSqr = flMaxDist * flMaxDist;
		float flNearestDistSqr = -1.0f;

		for ( int i = 1; i <= gpGlobals->maxClients; i++ )
		{
			CBasePlayer *pPlayer = UTIL_PlayerByIndex( i );
			if ( !pPlayer || !pPlayer->IsAlive() )
				continue;

			Vector vecPlayerPos = pPlayer->GetAbsOrigin();
			float flDistSqr = vecOrigin.DistToSqr( vecPlayerPos );
			if ( ( flDistSqr < flNearestDistSqr || flNearestDistSqr < 0.0f ) && flDistSqr < flMaxDistSqr )
			{
				pNearest = pPlayer;
				flNearestDistSqr = flDistSqr;
			}
		}

		if ( pNearest )
		{
			Vector vecDir = ( pNearest->GetAbsOrigin() - vecOrigin ).Normalized();

			QAngle angDir;
			Vector vecUp;
			AngleVectors( GetAbsAngles(), NULL, NULL, &vecUp );
			VectorAngles( vecDir, vecUp, angDir );

			float flDiff = AngleDiff( -angDir.y, m_flCurrentYaw ) / 180.0f;
			m_flCurrentYaw = ApproachAngle( -angDir.y, m_flCurrentYaw, gpGlobals->frametime * xen_plantlight_track_speed.GetFloat() * flDiff );
			SetPoseParameter( m_iPoseFollowPlayer, m_flCurrentYaw );
		}
#else
		float flMaxDist = xen_plantlight_track_distance.GetFloat();
		float flMaxDistSqr = flMaxDist * flMaxDist;

		CBasePlayer *pNearest = NULL;
		float flNearestDistSqr = -1.0f;

		for ( int i = 1; i <= gpGlobals->maxClients; i++ )
		{
			CBasePlayer *pPlayer = UTIL_PlayerByIndex( i );
			if ( !pPlayer || !pPlayer->IsAlive() )
				continue;

			float flDistSqr = vecOrigin.DistToSqr( pPlayer->GetAbsOrigin() );
			if ( flNearestDistSqr < 0.0f || flDistSqr < flNearestDistSqr )
			{
				if ( flDistSqr < flMaxDistSqr )
				{
					pNearest = pPlayer;
					flNearestDistSqr = flDistSqr;
				}
			}
		}

		if ( pNearest )
		{
			Vector vecDir = ( pNearest->GetAbsOrigin() - vecOrigin ).Normalized();

			QAngle angDir;
			Vector vecUp;
			AngleVectors( GetAbsAngles(), NULL, NULL, &vecUp );
			VectorAngles( vecDir, vecUp, angDir );

			float flDiff = AngleDiff( -angDir.y, m_flCurrentYaw );
			m_flCurrentYaw = ApproachAngle( -angDir.y, m_flCurrentYaw, xen_plantlight_track_speed.GetFloat() * ( flDiff * gpGlobals->frametime / 180.0f ) );
			SetPoseParameter( GetModelPtr(), m_iPoseFollowPlayer, m_flCurrentYaw );
		}
#endif
	}

	int				m_iActivityVariation;
	CNetworkVar( int, m_iPlantType );
	float			m_fTimeFrightenedUntil;
	float			m_fLightIndensity;					// Key Intensity: full brightness
	float			m_flCurrentYaw;
	bool			m_bITakeDmg;						// Key ICanTakeDamage. Nothing reads it.
	int				m_iPoseFollowPlayer;
	CNetworkVar( float, m_intensityTargeted );
	static const float m_intensitySwitchOnDelay;
	static const float m_intensitySwitchOffDelay;
	float			m_flLastIntensityTime;
	CNetworkVar( float, m_intensityCurrent );
};

// Seconds for the light to fade in and out
const float CNPCPlantLight::m_intensitySwitchOnDelay = 4.0f;
const float CNPCPlantLight::m_intensitySwitchOffDelay = 1.0f;

BEGIN_DATADESC( CNPCPlantLight )
	DEFINE_FIELD( m_iActivityVariation, FIELD_INTEGER ),
	DEFINE_FIELD( m_fTimeFrightenedUntil, FIELD_FLOAT ),
	DEFINE_KEYFIELD( m_iPlantType, FIELD_INTEGER, "planttype" ),
	DEFINE_KEYFIELD( m_fLightIndensity, FIELD_FLOAT, "Intensity" ),
	DEFINE_KEYFIELD( m_bITakeDmg, FIELD_BOOLEAN, "ICanTakeDamage" ),
	DEFINE_FIELD( m_intensityTargeted, FIELD_FLOAT ),
END_DATADESC()

#line 455
AI_BEGIN_CUSTOM_NPC( npc_plantlight, CNPCPlantLight )

	DECLARE_ACTIVITY( ACT_IDLE_EXTEND_1 )
	DECLARE_ACTIVITY( ACT_IDLE_EXTEND_2 )
	DECLARE_ACTIVITY( ACT_IDLE_EXTEND_3 )
	DECLARE_ACTIVITY( ACT_EXTEND_1 )
	DECLARE_ACTIVITY( ACT_EXTEND_2 )
	DECLARE_ACTIVITY( ACT_EXTEND_3 )
	DECLARE_ACTIVITY( ACT_IDLE_RETRACT_1 )
	DECLARE_ACTIVITY( ACT_IDLE_RETRACT_2 )
	DECLARE_ACTIVITY( ACT_IDLE_RETRACT_3 )
	DECLARE_ACTIVITY( ACT_RETRACT_1 )
	DECLARE_ACTIVITY( ACT_RETRACT_2 )
	DECLARE_ACTIVITY( ACT_RETRACT_3 )
	DECLARE_ACTIVITY( ACT_FLINCH_1 )
	DECLARE_ACTIVITY( ACT_FLINCH_2 )
	DECLARE_ACTIVITY( ACT_FLINCH_3 )

AI_END_CUSTOM_NPC()

#line 259
IMPLEMENT_SERVERCLASS_ST( CNPCPlantLight, DT_NPC_PlantLight )
	SendPropFloat( SENDINFO( m_intensityCurrent ), 0 ),
	SendPropFloat( SENDINFO( m_intensityTargeted ), 0 ),
	SendPropInt( SENDINFO( m_iPlantType ), 0 ),
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( npc_plantlight, CNPCPlantLight );
LINK_ENTITY_TO_CLASS( npc_plantlight_stalker, CNPCPlantLight );

//-----------------------------------------------------------------------------
void CNPCPlantLight::Precache( void )
{
	const char *pszModel;
	switch ( m_iPlantType )
	{
	case PLANTLIGHT_TYPE_NORMAL:
		pszModel = PLANTLIGHT_MODEL;
		break;

	case PLANTLIGHT_TYPE_STALKER:
		pszModel = PLANTLIGHT_STALKER_MODEL;
		break;

	default:
		pszModel = PLANTLIGHT_MODEL;
		break;
	}

	PrecacheModel( pszModel );

	BaseClass::Precache();
}

//-----------------------------------------------------------------------------
void CNPCPlantLight::Spawn( void )
{
	m_flLastIntensityTime = gpGlobals->curtime;

	Precache();

	BaseClass::Spawn();

#ifdef _MSC_VER
	const char *pszModel;
	switch ( m_iPlantType )
	{
	case 0:
		pszModel = PLANTLIGHT_MODEL;
		break;
	case PLANTLIGHT_TYPE_STALKER:
		pszModel = PLANTLIGHT_STALKER_MODEL;
		break;
	default:
		pszModel = PLANTLIGHT_MODEL;
		break;
	}
	SetModel( pszModel );
#else
	SetModel( m_iPlantType != PLANTLIGHT_TYPE_STALKER ? PLANTLIGHT_MODEL : PLANTLIGHT_STALKER_MODEL );
#endif

	CapabilitiesClear();
	ClearAllSchedules();

	SetHealth( 200000 );
	m_takedamage = DAMAGE_NO;

	m_iPoseFollowPlayer = LookupPoseParameter( GetModelPtr(), "followplayer" );
	m_flCurrentYaw = 0;

	Vector vecMaxs = GetCollideable()->OBBMaxs();
	Vector vecMins = GetCollideable()->OBBMins();

	NPCInit();

	SetHullType( HULL_MEDIUM );
	SetHullSizeNormal();

	SetSize( vecMins, vecMaxs );

	CollisionProp()->SetSolid( SOLID_BBOX );
	AddSolidFlags( FSOLID_NOT_STANDABLE );
	SetMoveType( MOVETYPE_NONE );
	SetCollisionGroup( COLLISION_GROUP_NPC );
	SetBloodColor( DONT_BLEED );

	SetActivity( GetIdleExtendActivity() );

	m_intensityTargeted = m_intensityCurrent = m_fLightIndensity;
	m_intensityTargeted = m_fLightIndensity;
}

//-----------------------------------------------------------------------------
void CNPCPlantLight::Think( void )
{
	BaseClass::Think();

	bool bFrightened = gpGlobals->curtime < m_fTimeFrightenedUntil;

	Activity activity = GetActivity();
	if ( activity == GetRetractActivity() )
	{
		if ( IsSequenceFinished() )
		{
			SetActivity( GetIdleRetractActivity() );
		}
	}
	else if ( activity == GetExtendActivity() )
	{
		if ( m_iPlantType == PLANTLIGHT_TYPE_STALKER )
		{
			TrackNearestPlayer();
		}

		if ( IsSequenceFinished() )
		{
			SetActivity( GetIdleExtendActivity() );
		}
	}
	else if ( activity == GetIdleRetractActivity() )
	{
		if ( !bFrightened )
		{
			SetActivity( GetExtendActivity() );
		}
	}
	else if ( activity == GetIdleExtendActivity() )
	{
		if ( m_iPlantType == PLANTLIGHT_TYPE_STALKER )
		{
			TrackNearestPlayer();
		}
	}

	if ( bFrightened )
	{
		m_intensityTargeted = 0;
	}
	else
	{
		RestoreTargetIntensity();
	}

	if ( m_intensityCurrent != m_intensityTargeted )
	{
		if ( m_intensityCurrent < m_intensityTargeted )
		{
			m_intensityCurrent += ( gpGlobals->curtime - m_flLastIntensityTime ) * ( m_fLightIndensity / m_intensitySwitchOnDelay );
			if ( m_intensityCurrent > m_intensityTargeted )
			{
				m_intensityCurrent = m_intensityTargeted;
			}
		}
		else
		{
			m_intensityCurrent -= ( gpGlobals->curtime - m_flLastIntensityTime ) * ( m_fLightIndensity / m_intensitySwitchOffDelay );
		}
	}

	m_flLastIntensityTime = gpGlobals->curtime;
}

//-----------------------------------------------------------------------------
bool CNPCPlantLight::QueryHearSound( CSound *pSound )
{
	if ( pSound->IsSoundType( SOUND_PLAYER ) || pSound->IsSoundType( SOUND_BULLET_IMPACT ) || pSound->IsSoundType( SOUND_COMBAT ) || pSound->IsSoundType( SOUND_DANGER ) || pSound->IsSoundType( SOUND_PHYSICS_DANGER ) )
	{
		Frighten();
	}

	// Never remembers the sound, it only gets scared
	return false;
}

//-----------------------------------------------------------------------------
int CNPCPlantLight::OnTakeDamage_Alive( const CTakeDamageInfo &info )
{
	Frighten();
	return 0;
}

//-----------------------------------------------------------------------------
void CNPCPlantLight::Event_Killed( const CTakeDamageInfo &info )
{
	if ( m_NPCState != NPC_STATE_DEAD )
	{
		BaseClass::Event_Killed( info );
		UTIL_Remove( this );
	}
}

//-----------------------------------------------------------------------------
void CNPCPlantLight::StartTask( const Task_t *pTask )
{
}

//-----------------------------------------------------------------------------
#line 474
