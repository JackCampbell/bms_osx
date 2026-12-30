//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Networked teleport trigger (predicted in multiplayer)
//			With "landmark": keeps the offset from the landmark, the view angles and the speed.
//			Without: lands on the target, takes its angles and stops dead.
//			The target has to exist when the map starts. In multiplayer whoever stands there is killed.
//
//=============================================================================//

#include "cbase.h"

#ifndef CLIENT_DLL
#include "triggers.h"
#else
#include "c_triggers.h"
#endif
#line 12

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifndef CLIENT_DLL

// Trap: the same bit is SF_TRIGGER_ONLY_CLIENTS_IN_VEHICLES (triggers.h), so with this flag players on foot are
// not teleported at all.
const int SF_TELEPORT_PRESERVE_ANGLES = 0x20;	// Preserve angles even when a local landmark is not specified

class CTriggerTeleport : public CBaseTrigger
{
public:
	DECLARE_CLASS( CTriggerTeleport, CBaseTrigger );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CTriggerTeleport();

	virtual void	Spawn( void );
	virtual void	OnRestore( void );
	virtual int		UpdateTransmitState( void );
	virtual void	Touch( CBaseEntity *pOther );

	void			InputSetTarget( inputdata_t &inputdata );
	void			TelefragEntities( const Vector &vecOrigin, CBaseEntity *pTeleported );

private:
	CNetworkHandle( CBaseEntity, m_hTarget );
	CNetworkVector( m_vecLandmarkOrigin );
	string_t		m_iLandmark;
};

IMPLEMENT_SERVERCLASS_ST( CTriggerTeleport, DT_TriggerTeleport )
	SendPropEHandle( SENDINFO( m_hTarget ) ),
	SendPropVector( SENDINFO( m_vecLandmarkOrigin ) ),
END_SEND_TABLE()

BEGIN_DATADESC( CTriggerTeleport )
	DEFINE_KEYFIELD( m_iLandmark, FIELD_STRING, "landmark" ),
	// Trap: this only changes the stored name. The target is looked up at map start and when a save is loaded,
	// so until then the old destination stays in use.
	DEFINE_INPUTFUNC( FIELD_STRING, "SetRemoteDestination", InputSetTarget ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( trigger_teleport, CTriggerTeleport );

void CTriggerTeleport::InputSetTarget( inputdata_t &inputdata )
{
	const char *pszTarget = inputdata.value.String();
#ifdef _MSC_VER
	if ( pszTarget && pszTarget[0] )
		m_target = MAKE_STRING( pszTarget );
	else
		m_target = NULL_STRING;
#else
	m_target = ( pszTarget && pszTarget[0] ) ? MAKE_STRING( pszTarget ) : NULL_STRING;
#endif
}

int CTriggerTeleport::UpdateTransmitState( void )
{
	return SetTransmitState( FL_EDICT_PVSCHECK );
}

void CTriggerTeleport::OnRestore( void )
{
	BaseClass::OnRestore();

	m_hTarget = gEntList.FindEntityByName( NULL, m_target );

	if ( m_iLandmark != NULL_STRING )
	{
		CBaseEntity *pLandmark = gEntList.FindEntityByName( NULL, m_iLandmark );
		if ( pLandmark )
		{
			// A landmark at exactly 0 0 0 counts as no landmark.
			m_vecLandmarkOrigin = pLandmark->GetAbsOrigin();
		}
	}
}

void CTriggerTeleport::Spawn( void )
{
	InitTrigger();

	m_hTarget = gEntList.FindEntityByName( NULL, m_target );

	CBaseEntity *pTarget = m_hTarget;
	if ( pTarget )
	{
		if ( g_pGameRules->IsMultiplayer() )
		{
			if ( FClassnameIs( pTarget, "info_target" ) && !( pTarget->GetEFlags() & EFL_FORCE_CHECK_TRANSMIT ) )
			{
				pTarget->SetEFlags( EFL_FORCE_CHECK_TRANSMIT );

				const char *pszName = STRING( GetEntityName() );
#ifdef _MSC_VER
				Warning( "\"%s\" has trigger_teleport \"%s\" without 'Transmit to client' checked....CHECK IT!!!\n",
					( pszName && pszName[0] ) ? pszName : GetClassname(),
					( pTarget->GetEntityName() != NULL_STRING && STRING( pTarget->GetEntityName() )[0] ) ? STRING( pTarget->GetEntityName() ) : "unknown" );
#else
				const char *pszTargetName = STRING( pTarget->GetEntityName() );
				Warning( "\"%s\" has trigger_teleport \"%s\" without 'Transmit to client' checked....CHECK IT!!!\n", pszName[0] ? pszName : GetClassname(), pszTargetName[0] ? pszTargetName : "unknown" );
#endif
			}
		}
	}
#line 103

	if ( m_iLandmark != NULL_STRING )
	{
		CBaseEntity *pLandmark = gEntList.FindEntityByName( NULL, m_iLandmark );
		if ( pLandmark )
		{
			m_vecLandmarkOrigin = pLandmark->GetAbsOrigin();
		}
	}
}

CTriggerTeleport::CTriggerTeleport()
{
	if ( g_pGameRules->IsMultiplayer() )
	{
		SetPredictionEligible( true );
	}

	m_hTarget = NULL;
	m_vecLandmarkOrigin.GetForModify().Zero();
}

void CTriggerTeleport::TelefragEntities( const Vector &vecOrigin, CBaseEntity *pTeleported )
{
	CTakeDamageInfo info( this, pTeleported, 1000.0f, DMG_ALWAYSGIB );

	Vector vecMins = pTeleported->GetCollideable()->OBBMins() * 1.25f + vecOrigin;
	Vector vecMaxs = pTeleported->GetCollideable()->OBBMaxs() * 1.25f + vecOrigin;

	CBaseEntity *pList[32];
	CFlaggedEntitiesEnum enumerator( pList, 32, FL_CLIENT | FL_FAKECLIENT | FL_NPC );
	int count = UTIL_EntitiesInBox( vecMins, vecMaxs, &enumerator );
	for ( int i = 0; i < count; i++ )
	{
		if ( pList[i]->MyCombatCharacterPointer() )
		{
			pList[i]->TakeDamage( info );
		}
	}
}

void CTriggerTeleport::Touch( CBaseEntity *pOther )
{
	if ( !m_hTarget )
		return;

	if ( !PassesTriggerFilters( pOther ) )
		return;

	Vector vecLandmarkOffset( 0, 0, 0 );
	if ( !m_vecLandmarkOrigin.Get().IsZero() )
	{
		vecLandmarkOffset = pOther->GetAbsOrigin() - m_vecLandmarkOrigin;
	}

	pOther->SetGroundEntity( NULL );

	Vector tmp = m_hTarget->GetAbsOrigin();

	if ( m_vecLandmarkOrigin.Get().IsZero() && pOther->IsPlayer() )
	{
		// make origin adjustments in case the teleportee is a player. (origin in center, not at feet)
		tmp.z -= pOther->CollisionProp()->OBBMins().z;
	}

	const QAngle *pAngles = NULL;
	const Vector *pVelocity = NULL;

	if ( m_vecLandmarkOrigin.Get().IsZero() && !HasSpawnFlags( SF_TELEPORT_PRESERVE_ANGLES ) )
	{
		pAngles = &m_hTarget->GetAbsAngles();
		pVelocity = &vec3_origin;
	}

	tmp += vecLandmarkOffset;

	if ( g_pGameRules && g_pGameRules->IsMultiplayer() )
	{
		TelefragEntities( tmp, pOther );
	}

	pOther->Teleport( &tmp, pAngles, pVelocity );
}

#endif // !CLIENT_DLL

#ifdef CLIENT_DLL

extern ConVar cl_predicttriggers;

const int SF_TELEPORT_PRESERVE_ANGLES = 0x20;	// Preserve angles even when a local landmark is not specified

class C_TriggerTeleport : public C_BaseTrigger
{
public:
	DECLARE_CLASS( C_TriggerTeleport, C_BaseTrigger );
	DECLARE_CLIENTCLASS();
	DECLARE_PREDICTABLE();
	DECLARE_DATADESC();

	C_TriggerTeleport();

	virtual void	Spawn( void );
	virtual bool	PredictionErrorShouldResetLatchedForAllPredictables( void );
	virtual void	Touch( C_BaseEntity *pOther );
	virtual bool	ShouldPredict( void );
	virtual C_BasePlayer *GetPredictionOwner( void );
	virtual void	UpdatePartitionListEntry( void );

private:
	CNetworkHandle( C_BaseEntity, m_hTarget );
	CNetworkVector( m_vecLandmarkOrigin );
};

IMPLEMENT_CLIENTCLASS( C_TriggerTeleport, DT_TriggerTeleport, CTriggerTeleport )

BEGIN_RECV_TABLE( C_TriggerTeleport, DT_TriggerTeleport )
	RecvPropEHandle( RECVINFO( m_hTarget ) ),
	RecvPropVector( RECVINFO( m_vecLandmarkOrigin ) ),
END_RECV_TABLE()

#define CTriggerTeleport C_TriggerTeleport

BEGIN_DATADESC( CTriggerTeleport )
END_DATADESC()

BEGIN_PREDICTION_DATA( CTriggerTeleport )
END_PREDICTION_DATA()
#undef CTriggerTeleport

LINK_ENTITY_TO_CLASS( trigger_teleport, C_TriggerTeleport );

void C_TriggerTeleport::Spawn( void )
{
}

bool C_TriggerTeleport::PredictionErrorShouldResetLatchedForAllPredictables( void )
{
	return false;
}

void C_TriggerTeleport::Touch( C_BaseEntity *pOther )
{
	if ( !m_hTarget )
		return;

	if ( !GetPredictable() || !pOther->GetPredictable() || !cl_predicttriggers.GetBool() )
		return;

	Vector vecLandmarkOffset( 0, 0, 0 );
	if ( !m_vecLandmarkOrigin.Get().IsZero() )
	{
		vecLandmarkOffset = pOther->GetAbsOrigin() - m_vecLandmarkOrigin;
	}

	pOther->SetGroundEntity( NULL );

	Vector tmp = m_hTarget->GetAbsOrigin();

	if ( m_vecLandmarkOrigin.Get().IsZero() && pOther->IsPlayer() )
	{
		tmp.z -= pOther->WorldAlignMins().z;
	}

	const QAngle *pAngles = NULL;
	const Vector *pVelocity = NULL;

	if ( m_vecLandmarkOrigin.Get().IsZero() && !HasSpawnFlags( SF_TELEPORT_PRESERVE_ANGLES ) )
	{
		pAngles = &m_hTarget->GetAbsAngles();
		pVelocity = &vec3_origin;
	}

	tmp += vecLandmarkOffset;

	pOther->Teleport( &tmp, pAngles, pVelocity );
}

bool C_TriggerTeleport::ShouldPredict( void )
{
	if ( g_pGameRules->IsMultiplayer() )
	{
		C_BasePlayer *pOwner = GetPredictionOwner();
		if ( pOwner && pOwner->IsLocalPlayer() )
			return true;
	}

	return BaseClass::ShouldPredict();
}

C_BasePlayer *C_TriggerTeleport::GetPredictionOwner( void )
{
	if ( g_pGameRules->IsMultiplayer() )
		return C_BasePlayer::GetLocalPlayer();

	return NULL;
}

void C_TriggerTeleport::UpdatePartitionListEntry( void )
{
	if ( g_pGameRules->IsMultiplayer() )
	{
		partition->RemoveAndInsert( PARTITION_CLIENT_SOLID_EDICTS | PARTITION_CLIENT_RESPONSIVE_EDICTS | PARTITION_CLIENT_NON_STATIC_EDICTS, PARTITION_CLIENT_TRIGGER_ENTITIES, CollisionProp()->GetPartitionHandle() );
		return;
	}

	BaseClass::UpdatePartitionListEntry();
}

C_TriggerTeleport::C_TriggerTeleport()
{
	if ( g_pGameRules->IsMultiplayer() )
	{
		SetPredictionEligible( true );
	}

	m_hTarget = NULL;
	m_vecLandmarkOrigin.GetForModify().Zero();
}

#endif // CLIENT_DLL
