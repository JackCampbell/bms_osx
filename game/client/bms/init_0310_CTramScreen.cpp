//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Tram control screen (vgui screen on env_tram_screen). Its button commands are "Level 1" to "Level 5":
//			neutral, slow, medium, fast, back.
//
//=============================================================================//

#include "cbase.h"
#include "c_vguiscreen.h"
#include "fx_interpvalue.h"
#include "vgui_bitmapimage.h"
#include "vgui_bitmapbutton.h"
#include <vgui/IVGui.h>
#include <vgui/ISurface.h>
#include <vgui/IScheme.h>
#include <vgui_controls/Controls.h>
#include <vgui_controls/Label.h>
#include <vgui_controls/Button.h>
#include "ienginevgui.h"
#include "igameevents.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar cl_tram_units( "cl_tram_units", "1", FCVAR_ARCHIVE, "1=KM/H : 2=MI/H", true, 1, true, 2 );

#ifdef PLATFORM_64BITS
#include "c_func_bm_tracktrain.h"
#else
class C_BMS_FuncTrackTrain : public C_BaseEntity
{
public:
#ifdef _MSC_VER
	int		m_pad[4];
	float	m_flSpeed;			// 0x6b0
	float	m_maxSpeed;			// 0x6b4
	float	m_flDesiredSpeed;	// 0x6b8
#else
	int		m_pad[3];
	float	m_flSpeed;			// 0x698
	float	m_maxSpeed;			// 0x69c
	float	m_flDesiredSpeed;	// 0x6a0
#endif
};
#endif

class C_TramScreen : public C_VGuiScreen
{
public:
	DECLARE_CLASS( C_TramScreen, C_VGuiScreen );
	DECLARE_CLIENTCLASS();

	C_BMS_FuncTrackTrain *GetTrain() { return static_cast< C_BMS_FuncTrackTrain * >( m_pFuncTrain.Get() ); }

	EHANDLE	m_pFuncTrain;
};

IMPLEMENT_CLIENTCLASS_DT( C_TramScreen, DT_TramScreen, CTramScreen )
	RecvPropEHandle( RECVINFO( m_pFuncTrain ) ),
END_RECV_TABLE()

enum
{
	TRAM_LEVEL_NEUTRAL = 1,
	TRAM_LEVEL_SLOW,
	TRAM_LEVEL_MEDIUM,
	TRAM_LEVEL_FAST,
	TRAM_LEVEL_BACK,
	TRAM_LEVEL_COUNT,
};

class CTramControlScreen : public CVGuiScreenPanel
{
	DECLARE_CLASS( CTramControlScreen, CVGuiScreenPanel );

public:
	class CTrainButton : public vgui::Button
	{
		typedef vgui::Button BaseClass;
	public:
		CTrainButton( vgui::Panel *pParent, const char *pName, const char *pText ) : BaseClass( pParent, pName, pText )
		{
			SetPaintBackgroundEnabled( false );
			m_bSelected = false;
			m_bImageValid[1] = false;
			m_bImageValid[0] = false;
		}

		virtual void ApplySettings( KeyValues *inResourceData )
		{
			BaseClass::ApplySettings( inResourceData );
			m_bImageValid[0] = InitializeImage( inResourceData, "disabledImage", this, &m_Images[0] );
			m_bImageValid[1] = InitializeImage( inResourceData, "enabledImage", this, &m_Images[1] );
		}

		virtual void Paint()
		{
			if ( m_bImageValid[m_bSelected] )
				m_Images[m_bSelected].DoPaint( GetVPanel() );
			BaseClass::Paint();
		}

		bool		m_bSelected;
		BitmapImage	m_Images[2];
		bool		m_bImageValid[2];
	};

	CTramControlScreen( vgui::Panel *parent, const char *panelName ) : BaseClass( parent, panelName )
	{
		vgui::ivgui()->AddTickSignal( GetVPanel(), 30 );
		m_Fade.SetAbsolute( 0 );
		m_nDisplayedSpeed = 0;
		m_nSpeed = 0;
		m_Fade.Init( 0, 1.0f, 0.1f, INTERP_SPLINE );
		m_nLevel = TRAM_LEVEL_NEUTRAL;
		for ( int i = 0; i < TRAM_LEVEL_COUNT - 1; i++ )
			m_pLevelButtons[i] = NULL;
		m_pTramSpeed = NULL;
		m_pTramOnline = NULL;
		m_bOnline = false;
		m_nScreenX = 0;
		m_nScreenY = 0;
		m_nScreenWide = 0;
		m_nScreenTall = 0;
		m_nStandByX = 0;
		m_nStandByY = 0;
		m_nStandByWide = 0;
		m_nStandByTall = 0;
		m_nCursorImageID = 0;
		m_nStandByImageID = 0;
	}

	virtual bool Init( KeyValues* pKeyValues, VGuiScreenInitData_t* pInitData );
	virtual void OnTick();
	virtual void OnCommand( const char *command );
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void PostChildPaint();
#ifndef _MSC_VER
	inline
#endif
	void UpdateLevel();
	virtual vgui::Panel *CreateControlByName( const char *controlName );
	virtual void OnCursorMoved( int x, int y )
	{
		m_nScreenX = x - m_nScreenTall / 2;
		m_nScreenY = y - m_nScreenY / 2;
	}

private:
	void OnLevelCommand( int nLevel );
	FORCEINLINE void UpdateButtons()
	{
#ifdef PLATFORM_64BITS
		for ( int i = TRAM_LEVEL_NEUTRAL; i < TRAM_LEVEL_COUNT; i++ )
#else
		for ( int i = TRAM_LEVEL_NEUTRAL; i <= TRAM_LEVEL_COUNT; i++ )
#endif
#line 153
		{
			if ( m_pLevelButtons[i - 1] )
				m_pLevelButtons[i - 1]->m_bSelected = ( i == m_nLevel );
		}
	}

	CInterpolatedValue	m_Fade;
	int					m_nLevel;
	int					m_nSpeed;
	int					m_nDisplayedSpeed;
	CTrainButton		*m_pLevelButtons[TRAM_LEVEL_COUNT - 1];
	vgui::Label			*m_pTramSpeed;
	vgui::Label			*m_pTramOnline;
	bool				m_bOnline;
	int					m_nScreenX;
	int					m_nScreenY;
	int					m_nScreenWide;
	int					m_nScreenTall;
	int					m_nStandByX;
	int					m_nStandByY;
	int					m_nStandByWide;
	int					m_nStandByTall;

	CPanelAnimationVarAliasType( int, m_nCursorImageID, "CursorImage", "vgui/screens/mouse", "textureid" );
	CPanelAnimationVarAliasType( int, m_nStandByImageID, "StandByImage", "vgui/screens/tram/standby", "textureid" );
};

DECLARE_VGUI_SCREEN_FACTORY( CTramControlScreen, "tram_control_screen" );

void CTramControlScreen::ApplySchemeSettings( vgui::IScheme *pScheme )
{
	vgui::HScheme hScheme = vgui::scheme()->LoadSchemeFromFileEx( enginevgui->GetPanel( PANEL_CLIENTDLL ), "resource/ClientScheme.res", "ClientScheme" );
	if ( hScheme )
	{
		if ( m_pTramOnline )
		{
			m_pTramOnline->SetFgColor( Color( 16, 220, 64, 255 ) );
			m_pTramOnline->SetFont( vgui::scheme()->GetIScheme( hScheme )->GetFont( "TrainOnline" ) );
		}
		if ( m_pTramSpeed )
			m_pTramSpeed->SetFont( vgui::scheme()->GetIScheme( hScheme )->GetFont( "TrainSpeed" ) );
	}

	m_nScreenWide = m_nScreenTall = RoundFloatToInt( GetWide() * 0.075f );
	m_nScreenX = RoundFloatToInt( ( GetWide() - m_nScreenWide ) * 0.5f );
	m_nScreenY = RoundFloatToInt( ( GetTall() - m_nScreenTall ) * 0.5f );

	m_nScreenWide = RoundFloatToInt( GetWide() * 0.7f );
	m_nScreenTall = RoundFloatToInt( GetTall() * 0.6f );
	m_nScreenX = RoundFloatToInt( ( GetWide() - m_nScreenWide - 124 ) * 0.5f );
	m_nScreenY = RoundFloatToInt( ( GetTall() - m_nScreenTall - 50 ) * 0.5f );

	vgui::Panel::ApplySchemeSettings( pScheme );
}

vgui::Panel *CTramControlScreen::CreateControlByName( const char *controlName )
{
	if ( !Q_strcmp( controlName, "TrainButton" ) )
		return new CTrainButton( NULL, "TrainButton", "" );

	return BaseClass::CreateControlByName( controlName );
}

void CTramControlScreen::UpdateLevel()
{
	C_BMS_FuncTrackTrain *pTrain = static_cast< C_TramScreen * >( GetEntity() )->GetTrain();
	if ( pTrain )
	{
		int nDesired = (int)pTrain->m_flDesiredSpeed;
		int nMaxSpeed = (int)pTrain->m_maxSpeed;
		float flFraction = (float)nDesired / (float)nMaxSpeed;
		int nLevel;
		if ( nDesired < 0 )
			nLevel = TRAM_LEVEL_BACK;
		else if ( nDesired == 0 )
			nLevel = TRAM_LEVEL_NEUTRAL;
		else if ( flFraction < 0.33 )
			nLevel = TRAM_LEVEL_SLOW;
		else if ( flFraction < 0.66 )
			nLevel = TRAM_LEVEL_MEDIUM;
		else
			nLevel = TRAM_LEVEL_FAST;

		if ( m_nLevel != nLevel )
		{
			m_nLevel = nLevel;
			UpdateButtons();
		}
		m_nSpeed = (int)pTrain->m_flSpeed;
	}
}

void CTramControlScreen::OnTick()
{
	BaseClass::OnTick();

	if ( !GetEntity() )
		return;

	UpdateLevel();

	// 2 = SF_TRACKTRAIN_NOCONTROL, the train is locked. Trap: no check for a missing train here, that crashes.
	bool bOnline = !static_cast< C_TramScreen * >( GetEntity() )->GetTrain()->HasSpawnFlags( 2 );
	if ( m_bOnline != bOnline )
	{
		m_bOnline = bOnline;
		if ( m_pTramSpeed )
			m_pTramSpeed->SetVisible( bOnline );
		if ( m_pTramOnline )
		{
			m_pTramOnline->SetText( m_bOnline ? "Online" : "Locked" );
			m_pTramOnline->SetFgColor( m_bOnline ? Color( 16, 220, 64, 255 ) : Color( 220, 16, 64, 255 ) );
		}
		SetMouseInputEnabled( static_cast< C_VGuiScreen * >( GetEntity() )->AcceptsInput() );
	}

	float flAlpha = ( ( sin( ( gpGlobals->curtime * ( 2.0 * M_PI ) ) * 10.0 ) + 1.0 ) * 0.5 ) * 40.0 + 190.0;
	if ( m_pTramSpeed )
	{
		if ( m_nSpeed != m_nDisplayedSpeed )
		{
			m_nDisplayedSpeed = m_nSpeed;
			char buf[20];
			float flSpeed = m_nSpeed;
			int nUnits = cl_tram_units.GetInt();
			if ( nUnits == 1 )
				V_snprintf( buf, sizeof( buf ), "%.2f\nkm/h", ( flSpeed / 12.0f ) * 0.0003048 * 3600.0 );
			else
				V_snprintf( buf, sizeof( buf ), "%.2f\nmi/h", ( flSpeed / 12.0f ) * 0.000189393939 * 3600.0 );
			m_pTramSpeed->SetText( buf );
		}
		m_pTramSpeed->SetAlpha( (int)flAlpha );
	}
	if ( m_pTramOnline )
		m_pTramOnline->SetAlpha( (int)flAlpha );
}

void CTramControlScreen::PostChildPaint()
{
	BaseClass::PostChildPaint();

	// Never visible: the m_nStandBy sizes stay 0.
	if ( !m_bOnline && m_nStandByImageID >= 0 )
	{
		vgui::surface()->DrawSetColor( Color( 255, 255, 255, 255 ) );
		vgui::surface()->DrawSetTexture( m_nStandByImageID );
		vgui::surface()->DrawTexturedRect( m_nStandByX, m_nStandByY, m_nStandByX + m_nStandByWide, m_nStandByY + m_nStandByTall );
	}
}

bool CTramControlScreen::Init( KeyValues* pKeyValues, VGuiScreenInitData_t* pInitData )
{
	if ( !BaseClass::Init( pKeyValues, pInitData ) )
		return false;

	m_pLevelButtons[0] = dynamic_cast< CTrainButton * >( FindChildByName( "Level_NEUTRAL" ) );
	m_pLevelButtons[1] = dynamic_cast< CTrainButton * >( FindChildByName( "Level_SLOW" ) );
	m_pLevelButtons[2] = dynamic_cast< CTrainButton * >( FindChildByName( "Level_MEDIUM" ) );
	m_pLevelButtons[3] = dynamic_cast< CTrainButton * >( FindChildByName( "Level_FAST" ) );
	m_pLevelButtons[4] = dynamic_cast< CTrainButton * >( FindChildByName( "Level_BACK" ) );
	m_pTramSpeed = dynamic_cast< vgui::Label * >( FindChildByName( "TramSpeed" ) );
	m_pTramOnline = dynamic_cast< vgui::Label * >( FindChildByName( "TramOnline" ) );

	if ( m_pLevelButtons[m_nLevel - 1] )
		m_pLevelButtons[m_nLevel - 1]->m_bSelected = true;

	SetPostChildPaintEnabled( true );
	return true;
}

void CTramControlScreen::OnCommand( const char *command )
{
	if ( !GetEntity() )
		return;

	if ( !Q_strcmp( command, "build" ) )
	{
		ActivateBuildMode();
	}
	else if ( !Q_strncmp( command, "Level ", 6 ) )
	{
		OnLevelCommand( atoi( command + 5 ) );
	}
	else
	{
		BaseClass::OnCommand( command );
	}
}

inline void CTramControlScreen::OnLevelCommand( int nLevel )
{
	C_BMS_FuncTrackTrain *pTrain = static_cast< C_TramScreen * >( GetEntity() )->GetTrain();
	if ( pTrain )
	{
		if ( pTrain->HasSpawnFlags( 2 ) )
			return;
		// 4 = forward only. That also refuses every slower level, so this screen can't slow or stop such a train.
		if ( pTrain->HasSpawnFlags( 4 ) && ( nLevel < m_nLevel || nLevel == TRAM_LEVEL_BACK ) )
			return;
	}

	IGameEvent *event = gameeventmanager->CreateEvent( "tram_accelerate" );
	if ( event )
	{
		event->SetInt( "entindex", GetEntity()->entindex() );
		event->SetInt( "level", nLevel );
		gameeventmanager->FireEvent( event );
	}
}

#if defined( LINUX ) && !defined( PLATFORM_64BITS )
static_assert( offsetof( C_BMS_FuncTrackTrain, m_flSpeed ) == 0x698, "DT_BMS_FuncTrackTrain" );
#endif
#if defined( LINUX ) && !defined( PLATFORM_64BITS )
static_assert( sizeof( C_TramScreen ) == 0x724, "retail C_BaseEntity::operator new size" );
#endif
#if defined( LINUX ) && !defined( PLATFORM_64BITS )
static_assert( sizeof( CTramControlScreen ) == 0x204, "retail operator new size" );
#endif
