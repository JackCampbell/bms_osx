//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Observer camera positions for the main menu backgrounds, and the
//			generator that moves every player through them for screenshots
//
//=============================================================================//

#include "cbase.h"
#include "player.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CInfoObserverMenu : public CBaseEntity
{
public:
	DECLARE_CLASS( CInfoObserverMenu, CBaseEntity );
	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();

	virtual int UpdateTransmitState();

	int m_iObserverId;
};

LINK_ENTITY_TO_CLASS( info_observer_menu, CInfoObserverMenu );

BEGIN_DATADESC( CInfoObserverMenu )
	DEFINE_KEYFIELD( m_iObserverId, FIELD_INTEGER, "observerid" ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CInfoObserverMenu, DT_InfoObserverMenu )
END_SEND_TABLE()

class CLoadingScreenGenerator : public CBaseEntity
{
public:
	DECLARE_CLASS( CLoadingScreenGenerator, CBaseEntity );
	DECLARE_SERVERCLASS();

	virtual int UpdateTransmitState();

	virtual void Spawn()
	{
		BaseClass::Spawn();

		m_hCurrentMenu = NULL;
		m_nID = -1;

		for ( int i = 0; i < gpGlobals->maxClients; i++ )
		{
			m_iSavedTeam[i] = TEAM_SPECTATOR;

			CBasePlayer *pPlayer = UTIL_PlayerByIndex( i );
			if ( pPlayer && pPlayer->IsPlayer() )
			{
				m_iSavedTeam[i] = pPlayer->GetTeamNumber();
				m_iSavedObserverMode[i] = pPlayer->GetObserverMode();
				m_vecSavedViewOffset[i] = pPlayer->GetViewOffset();
				m_vecSavedOrigin[i] = pPlayer->GetAbsOrigin();
				m_angSavedAngles[i] = pPlayer->GetAbsAngles();

				pPlayer->ChangeTeam( TEAM_SPECTATOR );
				pPlayer->SetObserverMode( OBS_MODE_ROAMING );
				pPlayer->SetViewOffset( vec3_origin );
				pPlayer->AddFlag( FL_FROZEN );
				pPlayer->SetAbsOrigin( m_vecSavedOrigin[i] );
				pPlayer->SetAbsAngles( m_angSavedAngles[i] );
			}
		}

		SetNextThink( gpGlobals->curtime + 0.1f );
	}

	virtual void Think()
	{
		BaseClass::Think();

		m_bSwitch.GetForModify() = !m_bSwitch;

		if ( m_bSwitch )
		{
			m_hCurrentMenu = gEntList.FindEntityByClassname( m_hCurrentMenu, "info_observer_menu" );
			if ( !m_hCurrentMenu )
			{
				Msg( "Done!\n" );
				Warning( "This server instance is now crippled. Restart the server to continue gameplay.\n" );
				Warning( "Only menu images for the current aspect ratio have been generated. Select a different aspect ratio, restart the engine and run \bm_generate_menu_images\" again to complete the menu image set.\n" );
				UTIL_Remove( this );
				return;
			}

			CInfoObserverMenu *pMenu = dynamic_cast< CInfoObserverMenu * >( m_hCurrentMenu.Get() );
			m_nID = pMenu->m_iObserverId;
			m_vPos.Set( pMenu->GetAbsOrigin() );
			m_vAng.Set( pMenu->GetAbsAngles() );

			for ( int i = 0; i < gpGlobals->maxClients; i++ )
			{
				CBasePlayer *pPlayer = UTIL_PlayerByIndex( i );
				if ( pPlayer && pPlayer->IsPlayer() )
				{
					pPlayer->SetAbsOrigin( m_vPos );
					pPlayer->SetAbsAngles( m_vAng );
				}
			}

			Msg( "Moving to info_observer_menu (id = %d)\n", pMenu->m_iObserverId );

			SetNextThink( gpGlobals->curtime + 7.0f );
		}
		else
		{
			SetNextThink( gpGlobals->curtime + 0.5f );
		}
	}

	virtual void UpdateOnRemove()
	{
		for ( int i = 0; i < gpGlobals->maxClients; i++ )
		{
			CBasePlayer *pPlayer = UTIL_PlayerByIndex( i );
			if ( pPlayer && pPlayer->IsPlayer() )
			{
				pPlayer->ChangeTeam( m_iSavedTeam[i] );
				pPlayer->SetObserverMode( m_iSavedObserverMode[i] );
				pPlayer->SetViewOffset( m_vecSavedViewOffset[i] );
				pPlayer->RemoveFlag( FL_FROZEN );
				pPlayer->SetAbsOrigin( m_vecSavedOrigin[i] );
				pPlayer->SetAbsAngles( m_angSavedAngles[i] );
			}
		}

		BaseClass::UpdateOnRemove();
	}

private:
	CNetworkVar( Vector, m_vPos );
	CNetworkVar( QAngle, m_vAng );
	CNetworkVar( int, m_nID );
	CNetworkVar( bool, m_bSwitch );

	EHANDLE m_hCurrentMenu;

	int m_iSavedTeam[MAX_PLAYERS+1];
	int m_iSavedObserverMode[MAX_PLAYERS+1];
	Vector m_vecSavedViewOffset[MAX_PLAYERS+1];
	Vector m_vecSavedOrigin[MAX_PLAYERS+1];
	QAngle m_angSavedAngles[MAX_PLAYERS+1];
};

IMPLEMENT_SERVERCLASS_ST( CLoadingScreenGenerator, DT_LoadingScreenGenerator )
	SendPropVector( SENDINFO( m_vPos ), 32, SPROP_NOSCALE ),
	SendPropVector( SENDINFO( m_vAng ), 32, SPROP_NOSCALE ),
	SendPropInt( SENDINFO( m_nID ) ),
	SendPropBool( SENDINFO( m_bSwitch ) ),
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( blackmesa_loading_screen_generator, CLoadingScreenGenerator );

CON_COMMAND( bm_generate_menu_images, "" )
{
	ConVarRef sv_cheats( "sv_cheats" );
	if ( !sv_cheats.GetBool() )
	{
		Msg( "Enable cheats to use bm_generate_menu_images\n" );
		return;
	}

	CBaseEntity *pGenerator = CreateEntityByName( "blackmesa_loading_screen_generator" );
	DispatchSpawn( pGenerator );
	pGenerator->Activate();
}

int CInfoObserverMenu::UpdateTransmitState()
{
	return FL_EDICT_ALWAYS;
}

int CLoadingScreenGenerator::UpdateTransmitState()
{
	return FL_EDICT_ALWAYS;
}
