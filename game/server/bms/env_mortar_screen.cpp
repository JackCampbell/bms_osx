//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: env_mortar_controller: airstrike map prop with a clickable screen; relays "fire_mortar" game
//			events from the screen to the env_mortar_launcher named in "MortarLauncher".
//			The map also needs a point_camera, or clicks do nothing. The model is fixed.
//
//=============================================================================//

#include "cbase.h"
#include <algorithm>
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
		g_EventQueue.AddEvent( this, "attachscreen", (std::max)( gpGlobals->frametime, 1.0f ), this, this );
		BaseClass::Activate();
	}

	void FireGameEvent( IGameEvent *event )
	{
		CPointCamera *pCameraList = GetPointCameraList();
		if ( !m_hMortarLauncher || !pCameraList )
			return;

		// The event does not say which screen was clicked, so every controller in the map fires.
		if ( Q_strcmp( "fire_mortar", event->GetName() ) == 0 )
		{
			float x = event->GetFloat( "x" );
			float y = event->GetFloat( "y" );
			float z = event->GetFloat( "z", -1.0f );
			Vector vecTarget( x, y, z );
			m_hMortarLauncher->KeyValue( "vtarget", vecTarget );

			m_hMortarLauncher->AcceptInput( "LaunchDefault", this, this, variant_t(), 0 );
		}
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
		if ( nLLAttachmentIndex <= 0 )
			return;
		if ( nURAttachmentIndex <= 0 )
			return;

		matrix3x4_t	panelToWorld;
		GetAttachment( nLLAttachmentIndex, panelToWorld );

		matrix3x4_t	worldToPanel;
		MatrixInvert( panelToWorld, worldToPanel );

		// Now get the upper right position + transform into panel space
		Vector ur;
		GetAttachment( nURAttachmentIndex, panelToWorld );
		MatrixGetColumn( panelToWorld, 3, &ur );

		Vector urlocal;
		VectorTransform( ur, worldToPanel, urlocal );

		m_hVgui = CreateVGuiScreen( "vgui_screen", "mortar_control_screen", this, this, nLLAttachmentIndex );
		if ( m_hVgui.Get() == NULL )
			return;

		m_hVgui->SetActualSize( urlocal.x, urlocal.y );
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
