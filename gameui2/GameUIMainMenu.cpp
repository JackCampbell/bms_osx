//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: GameUI2 main menu
//
//===========================================================================//

#include "GameUIMainMenu.h"
#include "GameUIRootPanel.h"
#include "GameUIBasePanel.h"
#include "HybridButton.h"
#include "EngineInterface.h"

#include "vgui/IScheme.h"
#include "vgui_controls/AnimationController.h"
#include "KeyValues.h"
#include "mathlib/vector4d.h"
// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

#define MAINMENU_ANIM_TIME	0.2f

inline int MainMenuVisibleFlagIndex( const char *pszFlag )
{
	if ( !pszFlag[0] )
		return MAINMENU_FLAG_INVALID;

	if ( !V_stricmp( pszFlag, "InGame" ) )
		return MAINMENU_FLAG_INGAME;

	return MAINMENU_FLAG_INVALID;
}

void CGameUIMainMenu::OnConfirm()
{
	OnCommand( "QuitGame_NoConfirm" );
}

void CGameUIMainMenu::OnCancel()
{
}

void CGameUIMainMenu::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	SetProportional( true );
	SetPaintBorderEnabled( false );
	SetPaintBackgroundEnabled( false );
	LoadControlSettings( m_szResourceFile );
	MakeReadyForUse();
}

void CGameUIMainMenu::OnCommand( const char *command )
{
	if ( !V_stricmp( command, "QuitGame" ) )
	{
		KeyValues *pData = KeyValues::FromString( "Settings", "Confirmation {}" );
		pData->SetString( "Confirmation/Title", "#GameUI_QuitConfirmationTitle" );
		pData->SetString( "Confirmation/Message", "#GameUI_QuitConfirmationText" );
		pData->SetString( "Confirmation/OkButton", "#GameUI_OK" );
		pData->SetString( "Confirmation/CancelButton", "#GameUI_Cancel" );
		pData->SetPtr( "Confirmation/ConfirmationCallback", &m_ConfirmationHandler );
		CGameUIRootPanel::Get()->ShowConfirmation( pData, CGameUIRootPanel::Get()->GetTopPanel() );
	}
	else if ( !V_stricmp( command, "QuitGame_NoConfirm" ) )
	{
		engine->ClientCmd( "quit" );
	}
	else if ( !V_strnicmp( command, "Options", 7 ) )
	{
		CGameUIRootPanel::Get()->ShowPanel( GAMEUI_PANEL_OPTIONS, NULL, NULL, false );
	}
	else if ( !V_stricmp( command, "Resume" ) )
	{
		if ( engine->IsConnected() )
		{
			engine->ClientCmd( "gameui_hide" );
		}
	}
	else
	{
		BaseClass::OnCommand( command );
	}
}

void MainMenuSlot::ApplySettings( KeyValues *inResourceData )
{
	BaseClass::ApplySettings( inResourceData );

	m_pContent = dynamic_cast< EditablePanel * >( FindChildByName( "Content" ) );
	m_pButton = dynamic_cast< HybridButton * >( FindChildByName( "Button" ) );
	m_nContentGap = scheme()->GetProportionalScaledValueEx( GetProportionalMode(), GetScheme(), inResourceData->GetInt( "ContentGap", 0 ) );

	int nFlags = 0;
	const char *pszFlags = inResourceData->GetString( "visibleflags", "" );
	if ( pszFlags && pszFlags[0] )
	{
		char szFlags[128];
		V_strncpy( szFlags, pszFlags, sizeof( szFlags ) );
		szFlags[sizeof( szFlags ) - 1] = '\0';

		for ( char *pszToken = strtok( szFlags, " " ); pszToken; pszToken = strtok( NULL, " " ) )
		{
			nFlags |= 1 << MainMenuVisibleFlagIndex( pszToken );
		}
		nFlags &= ~( 1 << MAINMENU_FLAG_INVALID );
	}
	m_nVisibleFlags = nFlags;
}

DECLARE_BUILD_FACTORY( MainMenuSlot );

CGameUIMainMenu::~CGameUIMainMenu()
{
}

void CGameUIMainMenu::ReloadLayout()
{
	LoadControlSettings( m_szResourceFile );
	InvalidateLayout( false, true );
	MakeReadyForUse();
}

void CGameUIMainMenu::RunFrame( float flFrameTime )
{
}

inline void CGameUIMainMenu::LayoutSlots()
{
	int nCount = m_Slots.Count();
	for ( int i = 0; i < nCount; i++ )
	{
		MainMenuSlot *pSlot = m_Slots[i];
		if ( ( pSlot->m_nVisibleFlags & ( 1 << MAINMENU_FLAG_INGAME ) ) && !engine->IsConnected() )
		{
			pSlot->SetVisible( false );
		}
		else
		{
			pSlot->SetVisible( true );
		}
	}

	m_nActiveSlot = -1;

	int y = 0;
	nCount = m_Slots.Count();
	for ( int i = 0; i < nCount; i++ )
	{
		MainMenuSlot *pSlot = m_Slots[i];
		if ( !pSlot->IsVisible() )
			continue;

		int buttonWide = 0, buttonTall = 0;
		if ( pSlot->m_pButton )
		{
			pSlot->m_pButton->GetSize( buttonWide, buttonTall );
		}

		int contentWide = 0, contentTall = 0;
		if ( pSlot->m_pContent )
		{
			pSlot->m_pContent->GetSize( contentWide, contentTall );
		}

		int wide = buttonWide;
		int tall = buttonTall;

		GetAnimationController()->CancelAnimation( pSlot, "xpos" );
		GetAnimationController()->CancelAnimation( pSlot, "ypos" );
		GetAnimationController()->CancelAnimation( pSlot, "wide" );
		GetAnimationController()->CancelAnimation( pSlot, "tall" );
		GetAnimationController()->CancelAnimation( pSlot, "alpha" );

		pSlot->SetPos( 0, y );
		pSlot->SetSize( wide, tall );

		if ( pSlot->m_pContent )
		{
			pSlot->m_pContent->SetAlpha( 0 );
		}

		y += tall;
		y += pSlot->m_nContentGap;
	}
}

void CGameUIMainMenu::Activate()
{
	SetVisible( true );
	LayoutSlots();
}

void CGameUIMainMenu::Deactivate()
{
	SetVisible( false );
}

void CGameUIMainMenu::ResetSlots()
{
	int nCount = m_Slots.Count();
	for ( int i = 0; i < nCount; i++ )
	{
		MainMenuSlot *pSlot = m_Slots[i];
		if ( ( pSlot->m_nVisibleFlags & ( 1 << MAINMENU_FLAG_INGAME ) ) && !engine->IsConnected() )
		{
			pSlot->SetVisible( false );
		}
		else
		{
			pSlot->SetVisible( true );
		}
	}

	m_nActiveSlot = -1;

	int y = 0;
	nCount = m_Slots.Count();
	for ( int i = 0; i < nCount; i++ )
	{
		MainMenuSlot *pSlot = m_Slots[i];
		if ( !pSlot->IsVisible() )
			continue;

		int buttonWide = 0, buttonTall = 0;
		if ( pSlot->m_pButton )
		{
			pSlot->m_pButton->GetSize( buttonWide, buttonTall );
		}

		int contentWide = 0, contentTall = 0;
		if ( pSlot->m_pContent )
		{
			pSlot->m_pContent->GetSize( contentWide, contentTall );
		}

		int wide = buttonWide;
		int tall = buttonTall;

		GetAnimationController()->CancelAnimation( pSlot, "xpos" );
		GetAnimationController()->CancelAnimation( pSlot, "ypos" );
		GetAnimationController()->CancelAnimation( pSlot, "wide" );
		GetAnimationController()->CancelAnimation( pSlot, "tall" );
		GetAnimationController()->CancelAnimation( pSlot, "alpha" );

		pSlot->SetPos( 0, y );
		pSlot->SetSize( wide, tall );

		if ( pSlot->m_pContent )
		{
			pSlot->m_pContent->SetAlpha( 0 );
		}

		y += tall;
		y += pSlot->m_nContentGap;
	}
}

void CGameUIMainMenu::SetActiveSlot( int nSlot, bool bInstant )
{
	m_nActiveSlot = nSlot;

	int y = 0;
	int nCount = m_Slots.Count();
	for ( int i = 0; i < nCount; i++ )
	{
		MainMenuSlot *pSlot = m_Slots[i];
		if ( !pSlot->IsVisible() )
			continue;

		int buttonWide = 0, buttonTall = 0;
		if ( pSlot->m_pButton )
		{
			pSlot->m_pButton->GetSize( buttonWide, buttonTall );
		}

		int contentWide = 0, contentTall = 0;
		if ( pSlot->m_pContent )
		{
			pSlot->m_pContent->GetSize( contentWide, contentTall );
		}

		int wide, tall;
		if ( i == nSlot )
		{
			wide = MAX( buttonWide, contentWide );
			tall = buttonTall + contentTall;
		}
		else
		{
			wide = buttonWide;
			tall = buttonTall;
		}

		GetAnimationController()->CancelAnimation( pSlot, "xpos" );
		GetAnimationController()->CancelAnimation( pSlot, "ypos" );
		GetAnimationController()->CancelAnimation( pSlot, "wide" );
		GetAnimationController()->CancelAnimation( pSlot, "tall" );
		GetAnimationController()->CancelAnimation( pSlot, "alpha" );

		if ( bInstant )
		{
			pSlot->SetPos( 0, y );
			pSlot->SetSize( wide, tall );
		}
		else
		{
			GetAnimationController()->QueueAnimationCommand( pSlot, "xpos", 0.0f, 0.0f, MAINMENU_ANIM_TIME, AnimationController::INTERPOLATOR_SIMPLESPLINE );
			GetAnimationController()->QueueAnimationCommand( pSlot, "ypos", y, 0.0f, MAINMENU_ANIM_TIME, AnimationController::INTERPOLATOR_SIMPLESPLINE );
			GetAnimationController()->QueueAnimationCommand( pSlot, "wide", wide, 0.0f, MAINMENU_ANIM_TIME, AnimationController::INTERPOLATOR_SIMPLESPLINE );
			GetAnimationController()->QueueAnimationCommand( pSlot, "tall", tall, 0.0f, MAINMENU_ANIM_TIME, AnimationController::INTERPOLATOR_SIMPLESPLINE );
		}

		if ( pSlot->m_pContent )
		{
			if ( i == nSlot )
			{
				if ( bInstant )
				{
					pSlot->m_pContent->SetAlpha( 255 );
				}
				else
				{
					GetAnimationController()->QueueAnimationCommand( pSlot->m_pContent, "alpha", 255.0f, 0.0f, MAINMENU_ANIM_TIME, AnimationController::INTERPOLATOR_ACCEL );
				}
			}
			else
			{
				if ( bInstant )
				{
					pSlot->m_pContent->SetAlpha( 0 );
				}
				else
				{
					GetAnimationController()->QueueAnimationCommand( pSlot->m_pContent, "alpha", 0.0f, 0.0f, MAINMENU_ANIM_TIME, AnimationController::INTERPOLATOR_DEACCEL );
				}
			}
		}

		y += tall;
		y += pSlot->m_nContentGap;
	}
}

void CGameUIMainMenu::OnHybridButtonPressed( HybridButton *pButton )
{
	for ( int i = 0; i < m_Slots.Count(); i++ )
	{
		MainMenuSlot *pSlot = m_Slots[i];
		if ( pSlot->m_pButton == pButton && pSlot->m_pContent )
		{
			SetActiveSlot( i, false );
			return;
		}
	}
}

bool CGameUIMainMenu::IsInGame()
{
	return engine->IsConnected();
}

MainMenuSlot::MainMenuSlot( Panel *pParent, const char *pszName ) : BaseClass( pParent, pszName ),
	m_nContentGap( 0 ),
	m_pButton( NULL ),
	m_pContent( NULL ),
	m_nVisibleFlags( 0 )
{
	SetProportional( true );
}

MainMenuSlot::~MainMenuSlot()
{
}

CGameUIMainMenu::CGameUIMainMenu( Panel *pParent, const char *pszName ) : BaseClass( pParent, pszName ),
	m_nActiveSlot( -1 )
{
	V_snprintf( m_szResourceFile, sizeof( m_szResourceFile ), "resource/gameui/%s.res", pszName );
	SetScheme( "gameui_scheme" );

	m_ConfirmationHandler.m_pTarget = this;
	m_ButtonHandler.m_pTarget = this;
}

void CGameUIMainMenu::LoadControlSettings( const char *dialogResourceName, const char *pathID, KeyValues *pPreloadedKeyValues, KeyValues *pConditions )
{
	BaseClass::LoadControlSettings( dialogResourceName, pathID, pPreloadedKeyValues, pConditions );

	m_ButtonHandler.RemoveAllDispatchers();
	m_Slots.RemoveAll();

	for ( int i = 0; i < GetChildCount(); i++ )
	{
		MainMenuSlot *pSlot = dynamic_cast< MainMenuSlot * >( GetChild( i ) );
		if ( !pSlot )
			continue;

		HybridButton *pButton = pSlot->m_pButton;
		if ( pButton )
		{
			pButton->AddActionSignalTarget( this );
			pButton->AddHandler( &m_ButtonHandler );
		}

		m_Slots.AddToTail( pSlot );
	}

	ResetSlots();
}
