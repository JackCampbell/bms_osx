//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Mortar control screen (vgui screen: click on the sky camera's view to aim, then fire).
//			It aims through the first point_camera it finds and sends the spot as a "fire_mortar" event.
//
//=============================================================================//

#include "cbase.h"
#include "c_vguiscreen.h"
#include "c_point_camera.h"
#include "vgui_bitmapbutton.h"
#include "debugoverlay_shared.h"
#include "igameevents.h"
#include "mathlib/vmatrix.h"
#include <vgui/IVGui.h>
#include <vgui/ISurface.h>
#include <vgui_controls/Controls.h>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// The point camera (c_point_camera.cpp) adds eight virtuals after C_BaseEntity's;
// the sixth returns its view-projection matrix
class C_BMS_PointCamera : public C_PointCamera
{
public:
	virtual void Unknown241();
	virtual bool Unknown242();
	virtual void Unknown243();
	virtual void Unknown244();
	virtual bool Unknown245();
	virtual const VMatrix &GetViewProjectionMatrix();
	virtual void Unknown247();
	virtual void Unknown248();
};

ConVar cl_debug_mortar_screen( "cl_debug_mortar_screen", "0", FCVAR_DEVELOPMENTONLY );

enum
{
	MORTAR_SCREEN_READY = 0,
	MORTAR_SCREEN_BUSY,									// never set
	MORTAR_SCREEN_INOPERATIVE,
};

static Color s_MortarScreenStateColors[] =
{
	Color( 96, 96, 96, 255 ),
	Color( 255, 128, 0, 255 ),
	Color( 255, 0, 0, 255 ),
};

class CMortarControlScreen : public CVGuiScreenPanel
{
	DECLARE_CLASS( CMortarControlScreen, CVGuiScreenPanel );

public:
	class CMortarControlButton : public CBitmapButton
	{
	public:
		CMortarControlButton( vgui::Panel *pParent, const char *pName, const char *pText ) : CBitmapButton( pParent, pName, pText )
		{
		}
	};

	CMortarControlScreen( vgui::Panel *parent, const char *panelName );
	~CMortarControlScreen();

	virtual bool Init( KeyValues* pKeyValues, VGuiScreenInitData_t* pInitData );
	virtual void OnCursorMoved( int x, int y );
	virtual void OnMouseReleased( vgui::MouseCode code );
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void OnMousePressed( vgui::MouseCode code );
	virtual void Paint();
	virtual void OnCommand( const char *command );

	void DrawFullScreenTexture( int nTextureID );
	void DrawTextureAt( int nTextureID, int x, int y );
	void DrawFireButtonBackground( const Color &clr );
	bool GetTargetPosition( Vector *pTarget );
	void FireMortar();

private:
	int m_nGridTextureID;
	int m_nPingTextureID;
	int m_nCrosshairTextureID;
	int m_nBorderTextureID;
	int m_nCursorX;
	int m_nCursorY;
	int m_nPingX;
	int m_nPingY;
	CMortarControlButton *m_pFireButton;
	int m_nState;
};

DECLARE_VGUI_SCREEN_FACTORY( CMortarControlScreen, "mortar_control_screen" );

CMortarControlScreen::~CMortarControlScreen()
{
	if ( m_nGridTextureID != -1 )
	{
		vgui::surface()->DestroyTextureID( m_nGridTextureID );
		m_nGridTextureID = -1;
	}
	if ( m_nPingTextureID != -1 )
	{
		vgui::surface()->DestroyTextureID( m_nPingTextureID );
		m_nPingTextureID = -1;
	}
	if ( m_nCrosshairTextureID != -1 )
	{
		vgui::surface()->DestroyTextureID( m_nCrosshairTextureID );
		m_nCrosshairTextureID = -1;
	}
	if ( m_nBorderTextureID != -1 )
	{
		vgui::surface()->DestroyTextureID( m_nBorderTextureID );
		m_nBorderTextureID = -1;
	}
	delete m_pFireButton;
	m_pFireButton = NULL;
}

bool CMortarControlScreen::Init( KeyValues* pKeyValues, VGuiScreenInitData_t* pInitData )
{
	m_pFireButton = new CMortarControlButton( this, "FireButton", "Fire" );
	m_pFireButton->AddActionSignalTarget( this );
	vgui::ivgui()->AddTickSignal( GetVPanel() );

	if ( !BaseClass::Init( pKeyValues, pInitData ) )
		return false;

	if ( m_nGridTextureID == -1 )
	{
		m_nGridTextureID = vgui::surface()->CreateNewTextureID();
		vgui::surface()->DrawSetTextureFile( m_nGridTextureID, "vgui/screens/mortar/vgui_mortar_grid", true, false );
	}
	if ( m_nPingTextureID == -1 )
	{
		m_nPingTextureID = vgui::surface()->CreateNewTextureID();
		vgui::surface()->DrawSetTextureFile( m_nPingTextureID, "vgui/screens/mortar/icon_mortar_ping", true, false );
	}
	if ( m_nCrosshairTextureID == -1 )
	{
		m_nCrosshairTextureID = vgui::surface()->CreateNewTextureID();
		vgui::surface()->DrawSetTextureFile( m_nCrosshairTextureID, "vgui/screens/mortar/xhair", true, false );
	}
	if ( m_nBorderTextureID == -1 )
	{
		m_nBorderTextureID = vgui::surface()->CreateNewTextureID();
		vgui::surface()->DrawSetTextureFile( m_nBorderTextureID, "vgui/screens/mortar/border", true, false );
	}
	return true;
}

void CMortarControlScreen::OnCursorMoved( int x, int y )
{
	BaseClass::OnCursorMoved( x, y );
	m_nCursorX = x;
	m_nCursorY = y;
}

void CMortarControlScreen::OnMouseReleased( vgui::MouseCode code )
{
	m_pFireButton->ForceDepressed( false );
	BaseClass::OnMouseReleased( code );
}

void CMortarControlScreen::ApplySchemeSettings( vgui::IScheme *pScheme )
{
	vgui::Panel::ApplySchemeSettings( pScheme );
}

void CMortarControlScreen::OnMousePressed( vgui::MouseCode code )
{
	if ( m_nState != MORTAR_SCREEN_READY )
		return;

	int nWide, nTall;
	vgui::surface()->DrawGetTextureSize( m_nPingTextureID, nWide, nTall );
	nWide /= 2;
	nTall /= 2;

	if ( m_pFireButton->IsWithin( m_nCursorX - nWide, m_nCursorY - nTall ) ||
		m_pFireButton->IsWithin( m_nCursorX + nWide, m_nCursorY + nTall ) )
	{
		m_pFireButton->FireActionSignal();
		m_pFireButton->ForceDepressed( true );
	}
	else
	{
		m_nPingX = m_nCursorX;
		m_nPingY = m_nCursorY;
	}

	BaseClass::OnMousePressed( code );
}

CMortarControlScreen::CMortarControlScreen( vgui::Panel *parent, const char *panelName ) : BaseClass( parent, panelName )
{
	m_nGridTextureID = -1;
	m_nPingTextureID = -1;
	m_nCrosshairTextureID = -1;
	m_nBorderTextureID = -1;
	m_nCursorX = 0;
	m_nCursorY = 0;
	m_nPingX = 0;
	m_nPingY = 0;
	m_pFireButton = NULL;
	m_nState = MORTAR_SCREEN_READY;
}

void CMortarControlScreen::DrawFullScreenTexture( int nTextureID )
{
	vgui::surface()->DrawSetColor( 255, 255, 255, 255 );
	vgui::surface()->DrawSetTexture( nTextureID );
	vgui::surface()->DrawTexturedRect( 0, 0, GetWide(), GetTall() );
}

void CMortarControlScreen::DrawTextureAt( int nTextureID, int x, int y )
{
	int nWide = 0, nTall = 0;
	vgui::surface()->DrawSetColor( 255, 255, 255, 255 );
	vgui::surface()->DrawGetTextureSize( nTextureID, nWide, nTall );
	vgui::surface()->DrawSetTexture( nTextureID );
	vgui::surface()->DrawTexturedRect( x, y, x + nWide, y + nTall );
}

void CMortarControlScreen::DrawFireButtonBackground( const Color &clr )
{
	int x, y, wide, tall;
	m_pFireButton->GetBounds( x, y, wide, tall );
	vgui::surface()->DrawSetColor( clr );
	vgui::surface()->DrawFilledRect( x, y, x + wide, y + tall );
}

void CMortarControlScreen::Paint()
{
	DrawFullScreenTexture( m_nGridTextureID );
	DrawTextureAt( m_nCrosshairTextureID, m_nCursorX, m_nCursorY );
	DrawTextureAt( m_nPingTextureID, m_nPingX, m_nPingY );
	DrawFireButtonBackground( s_MortarScreenStateColors[m_nState] );
	vgui::Panel::Paint();
}

static inline void UnprojectPoint( const VMatrix &mat, const Vector &v, Vector &dst )
{
	float w = 1.0f / ( mat[3][0] * v[0] + mat[3][1] * v[1] + mat[3][2] * v[2] + mat[3][3] );
	dst.x = ( mat[0][0] * v[0] + mat[0][1] * v[1] + mat[0][2] * v[2] + mat[0][3] ) * w;
	dst.y = ( mat[1][0] * v[0] + mat[1][1] * v[1] + mat[1][2] * v[2] + mat[1][3] ) * w;
	dst.z = ( mat[2][0] * v[0] + mat[2][1] * v[1] + mat[2][2] * v[2] + mat[2][3] ) * w;
}

bool CMortarControlScreen::GetTargetPosition( Vector *pTarget )
{
	int nWide, nTall;
	vgui::surface()->DrawGetTextureSize( m_nPingTextureID, nWide, nTall );
	nWide /= 2;
	nTall /= 2;

	float x = 2.0f * ( m_nPingX + nWide ) / GetWide() - 1.0f;
	float y = 2.0f * ( m_nPingY + nTall ) / GetTall() - 1.0f;
	y = -y;

	C_BMS_PointCamera *pCamera = static_cast< C_BMS_PointCamera * >( GetPointCameraList() );
	if ( !pCamera )
	{
		Warning( "Sky camera not valid -- mortar control screen inoperative.\n" );
		// Nothing sets it back, so the screen ignores clicks from now on.
		m_nState = MORTAR_SCREEN_INOPERATIVE;
		return false;
	}

	VMatrix matViewProj = pCamera->GetViewProjectionMatrix();
	VMatrix matInverse;
	MatrixInverseGeneral( matViewProj, matInverse );

	Vector vecStart, vecEnd;
	UnprojectPoint( matInverse, Vector( x, y, 0.0f ), vecStart );
	UnprojectPoint( matInverse, Vector( x, y, 1.0f ), vecEnd );

	Ray_t ray;
	ray.Init( vecStart, vecEnd );
	trace_t tr;
	UTIL_TraceRay( ray, MASK_PLAYERSOLID, NULL, COLLISION_GROUP_PLAYER_MOVEMENT, &tr );

	if ( cl_debug_mortar_screen.GetBool() )
	{
		debugoverlay->AddLineOverlay( tr.startpos, tr.endpos, 255, 0, 0, false, 10.0f );
		debugoverlay->AddBoxOverlay( tr.endpos, Vector( -4, -4, -4 ), Vector( 4, 4, 4 ), vec3_angle, 255, 0, 255, 255, 10.0f );
	}

	*pTarget = tr.endpos;
	return true;
}

void CMortarControlScreen::FireMortar()
{
	Vector vecTarget;
	if ( !GetTargetPosition( &vecTarget ) )
		return;

	if ( cl_debug_mortar_screen.GetBool() )
		debugoverlay->AddBoxOverlay( vecTarget, Vector( -4, -4, -4 ), Vector( 4, 4, 4 ), vec3_angle, 255, 0, 255, 255, 10.0f );

	IGameEvent *event = gameeventmanager->CreateEvent( "fire_mortar" );
	if ( event )
	{
		event->SetFloat( "x", vecTarget.x );
		event->SetFloat( "y", vecTarget.y );
		event->SetFloat( "z", vecTarget.z );
		gameeventmanager->FireEvent( event );
	}
}

void CMortarControlScreen::OnCommand( const char *command )
{
	if ( !Q_strcmp( command, "FireMortar" ) )
	{
		FireMortar();
		return;
	}

	BaseClass::OnCommand( command );
}

#if defined( LINUX ) && !defined( PLATFORM_64BITS )
static_assert( sizeof( CMortarControlScreen ) == 0x1bc, "retail operator new size" );
#endif
