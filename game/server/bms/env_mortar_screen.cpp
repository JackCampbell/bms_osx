//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Airstrike map prop with a VGUI screen; relays "fire_mortar" game
//			events from the screen to its mortar launcher.
//
//=============================================================================//

#include "cbase.h"
#include "props.h"
#include "GameEventListener.h"
#include "vguiscreen.h"
#include "point_camera.h"
#include "eventqueue.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CEnvMortarController : public CDynamicProp, public CGameEventListener
{
	DECLARE_CLASS( CEnvMortarController, CDynamicProp );
	DECLARE_DATADESC();

public:
	CEnvMortarController()
	{
		ListenForGameEvent( "fire_mortar" );
	}

	void Spawn()
	{
		KeyValue( "model", "models/props_st/airstrike_map.mdl" );
		BaseClass::Spawn();
	}

	void Activate()
	{
		g_EventQueue.AddEvent( this, "attachscreen", MAX( gpGlobals->frametime, 1.0f ), this, this );
		BaseClass::Activate();
	}

	void FireGameEvent( IGameEvent *event )
	{
		CPointCamera *pCameraList = GetPointCameraList();
		if ( !m_hMortarLauncher || !pCameraList )
			return;

		if ( Q_strcmp( "fire_mortar", event->GetName() ) )
			return;

		float x = event->GetFloat( "x" );
		float y = event->GetFloat( "y" );
		float z = event->GetFloat( "z", -1.0f );
		Vector vecTarget( x, y, z );
		m_hMortarLauncher->KeyValue( "vtarget", vecTarget );

		variant_t emptyVariant;
		m_hMortarLauncher->AcceptInput( "LaunchDefault", this, this, emptyVariant, 0 );
	}

	void InputAttachScreen( inputdata_t &inputdata )
	{
		m_hMortarLauncher = gEntList.FindEntityByName( NULL, STRING( m_strMortarLauncherName ) );
		if ( !m_hMortarLauncher.IsValid() )
			return;

		if ( m_hVgui )
			return;

		int nLLAttachmentIndex = LookupAttachment( "vgui_ll" );
		int nURAttachmentIndex = LookupAttachment( "vgui_ur" );
		if ( nURAttachmentIndex <= 0 || nLLAttachmentIndex <= 0 )
			return;

		matrix3x4_t	panelToWorld;
		GetAttachment( nLLAttachmentIndex, panelToWorld );

		matrix3x4_t	worldToPanel;
		MatrixInvert( panelToWorld, worldToPanel );

		// Now get the upper right position + transform into panel space
		Vector ur;
		GetAttachment( nURAttachmentIndex, panelToWorld );
		{
			matrix3x4_t urToWorld = panelToWorld;
			MatrixGetColumn( urToWorld, 3, ur );
		}

		Vector urlocal;
		VectorTransform( ur, worldToPanel, urlocal );

		float flWidth = urlocal.x;
		float flHeight = urlocal.y;

		m_hVgui = CreateVGuiScreen( "vgui_screen", "mortar_control_screen", this, this, nLLAttachmentIndex );
		if ( !m_hVgui )
			return;

		m_hVgui->SetActualSize( flWidth, flHeight );
		m_hVgui->SetAcceptsInput( true );
		m_hVgui->SetActive( true );
		m_hVgui->SetTransparency( true );
		m_hVgui->SetOverlayMaterial( "engine/writez" );
	}

private:
	string_t						m_strMortarLauncherName;
	CNetworkHandle( CVGuiScreen,	m_hVgui );
	EHANDLE							m_hMortarLauncher;
	EHANDLE							m_hCamera;
};

BEGIN_DATADESC( CEnvMortarController )
	DEFINE_KEYFIELD( m_strMortarLauncherName, FIELD_STRING, "MortarLauncher" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "attachscreen", InputAttachScreen ),
	DEFINE_FIELD( m_hVgui, FIELD_EHANDLE ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( env_mortar_controller, CEnvMortarController );
