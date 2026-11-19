//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Networked teleport trigger (predicted in multiplayer)
//
//=============================================================================//

#include "cbase.h"

#ifndef CLIENT_DLL
#include "triggers.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifndef CLIENT_DLL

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
	DEFINE_INPUTFUNC( FIELD_STRING, "SetRemoteDestination", InputSetTarget ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( trigger_teleport, CTriggerTeleport );

void CTriggerTeleport::InputSetTarget( inputdata_t &inputdata )
{
	const char *pszTarget = inputdata.value.String();
	m_target = ( pszTarget && pszTarget[0] ) ? MAKE_STRING( pszTarget ) : NULL_STRING;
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
			m_vecLandmarkOrigin = pLandmark->GetAbsOrigin();
		}
	}
}

void CTriggerTeleport::Spawn( void )
{
	InitTrigger();

	m_hTarget = gEntList.FindEntityByName( NULL, m_target );

	CBaseEntity *pTarget = m_hTarget;
	if ( pTarget && g_pGameRules->IsMultiplayer() )
	{
		if ( FClassnameIs( pTarget, "info_target" ) && !pTarget->IsEFlagSet( EFL_FORCE_CHECK_TRANSMIT ) )
		{
			pTarget->SetEFlags( EFL_FORCE_CHECK_TRANSMIT );

			const char *pszName = STRING( GetEntityName() );
			const char *pszTargetName = STRING( pTarget->GetEntityName() );
			Warning( "\"%s\" has trigger_teleport \"%s\" without 'Transmit to client' checked....CHECK IT!!!\n", pszName[0] ? pszName : GetClassname(), pszTargetName[0] ? pszTargetName : "unknown" );
		}
	}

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
