//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: GameUI2 yes/no dialog
//
//===========================================================================//

#include "GameUIConfirmationPanel.h"
#include "GameUIRootPanel.h"
#include "HybridButton.h"

#include "vgui/IScheme.h"
#include "vgui_controls/Label.h"
#include "KeyValues.h"
#include "mathlib/vector4d.h"
// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

DECLARE_GAMEUI_PANEL( CGameUIConfirmationPanel, GAMEUI_PANEL_CONFIRMATION, GAMEUI_LAYER_POPUP );

void CGameUIConfirmationPanel::OnActivated()
{
	BaseClass::OnActivated();
	m_bMoveToFront = true;
}

void CGameUIConfirmationPanel::OnLayoutReloaded()
{
	if ( !m_pData )
	{
		Close();
		return;
	}

	const char *pszMessage = m_pData->GetString( "Confirmation/Message", "" );
	m_pMessage->SetVisible( pszMessage[0] != '\0' );
	m_pMessage->SetText( pszMessage );

	const char *pszOk = m_pData->GetString( "Confirmation/OkButton", "" );
	m_pOkButton->SetVisible( pszOk[0] != '\0' );
	m_pOkButton->SetText( pszOk );

	const char *pszCancel = m_pData->GetString( "Confirmation/CancelButton", "" );
	m_pCancelButton->SetVisible( pszCancel[0] != '\0' );
	m_pCancelButton->SetText( pszCancel );

	const char *pszTitle = m_pData->GetString( "Confirmation/Title", "" );
	SetTitle( pszTitle, true );

	int screenWide, screenTall;
	CGameUIRootPanel::Get()->GetSize( screenWide, screenTall );

	int nPadding = scheme()->GetProportionalScaledValueEx( GetProportionalMode(), GetScheme(), 16 );
	int nSpacing = scheme()->GetProportionalScaledValueEx( GetProportionalMode(), GetScheme(), 8 );

	// measure
	int nContentTall = 0;
	if ( m_pTitleLabel->IsVisible() )
	{
		int x, y;
		m_pTitleLabel->GetPos( x, y );
		nContentTall = m_pTitleLabel->GetTall() + y;
	}

	int nContentWide = 0;
	if ( m_pMessage->IsVisible() )
	{
		int wide, tall;
		m_pMessage->GetContentSize( wide, tall );

		int nMaxWide = screenWide - scheme()->GetProportionalScaledValueEx( GetProportionalMode(), GetScheme(), 100 );
		if ( wide > nMaxWide )
		{
			m_pMessage->SetWrap( true );
			m_pMessage->SetWide( nMaxWide );
			m_pMessage->SetTextInset( 0, 0 );
			m_pMessage->GetContentSize( wide, tall );
		}

		nContentWide = wide;
		nContentTall += nContentTall + nSpacing;
	}

	int nButtonWide = 0;
	int nButtonTall = 0;
	int nButtons = 0;
	if ( m_pOkButton->IsVisible() )
	{
		int wide, tall;
		m_pOkButton->GetContentSize( wide, tall );
		nButtonWide = MAX( nButtonWide, wide );
		nButtonTall = MAX( nButtonTall, tall );
		nButtons++;
	}
	if ( m_pCancelButton->IsVisible() )
	{
		int wide, tall;
		m_pCancelButton->GetContentSize( wide, tall );
		nButtonWide = MAX( nButtonWide, wide );
		nButtonTall = MAX( nButtonTall, tall );
		nButtons++;
	}

	int nButtonGaps = nButtons > 0 ? nButtons - 1 : 0;
	int nButtonsWide = nButtonWide + nButtonGaps * nPadding;
	nContentWide = max( nContentWide, nButtonsWide );
	nContentTall = max( nContentTall, nButtonTall + nSpacing );

	// size and centre the dialog
	int wide, tall;
	GetSize( wide, tall );
	int nWide = max( wide, nContentWide + nPadding * 2 );
	int nTall = max( tall + tall, nContentTall );
	SetSize( nWide, nTall );
	SetPos( ( screenWide - nWide ) / 2, ( screenTall - nTall ) / 2 );

	// lay out the contents
	int y = nTall;
	if ( m_pTitleLabel->IsVisible() )
	{
		int titleX, titleY;
		m_pTitleLabel->GetPos( titleX, titleY );
		y += titleY;
		y += m_pTitleLabel->GetTall();
	}
	y = ( y - nContentTall ) / 2;

	if ( m_pMessage->IsVisible() )
	{
		int messageWide, messageTall;
		m_pMessage->GetContentSize( messageWide, messageTall );
		m_pMessage->SetSize( messageWide, messageTall );
		m_pMessage->SetPos( ( nWide - messageWide ) / 2, y );
		y += nSpacing + messageTall;
	}

	int nButton = 0;
	if ( m_pOkButton->IsVisible() )
	{
		m_pOkButton->SetPos( nButton * ( nButtonWide + nPadding ) + ( nWide - nButtonWide * nButtons - ( nButtons - 1 ) * nPadding ) / 2, y );
		m_pOkButton->SetSize( nButtonWide, nButtonTall );
		nButton++;
	}
	if ( m_pCancelButton->IsVisible() )
	{
		m_pCancelButton->SetPos( nButton * ( nButtonWide + nPadding ) + ( nWide - nButtonWide * nButtons - ( nButtons - 1 ) * nPadding ) / 2, y );
		m_pCancelButton->SetSize( nButtonWide, nButtonTall );
	}
}

void CGameUIConfirmationPanel::OnKeyCodeTyped( KeyCode code )
{
	switch ( code )
	{
	case KEY_ENTER:
	case KEY_SPACE:
		OnKeyCodePressed( KEY_XBUTTON_A );
		break;
	case KEY_ESCAPE:
		OnKeyCodePressed( KEY_XBUTTON_B );
		break;
	default:
		BaseClass::OnKeyTyped( code );
		break;
	}
}

void CGameUIConfirmationPanel::OnCommand( const char *command )
{
	if ( !V_stricmp( command, "OK" ) )
	{
		OnKeyCodePressed( KEY_XBUTTON_A );
	}
	else if ( !V_stricmp( command, "cancel" ) )
	{
		OnKeyCodePressed( KEY_XBUTTON_B );
	}
}

CGameUIConfirmationPanel::~CGameUIConfirmationPanel()
{
	if ( m_pData )
	{
		m_pData->deleteThis();
	}
}

void CGameUIConfirmationPanel::OnKeyCodePressed( KeyCode code )
{
	switch ( code )
	{
	case KEY_XBUTTON_A:
		if ( m_pOkButton->IsVisible() )
		{
			m_Callbacks.Dispatch( &IConfirmationCallback::OnConfirm );
			if ( !NavigateBack() )
			{
				Close();
			}
		}
		break;
	case KEY_XBUTTON_B:
		if ( m_pCancelButton->IsVisible() )
		{
			m_Callbacks.Dispatch( &IConfirmationCallback::OnCancel );
			if ( !NavigateBack() )
			{
				Close();
			}
		}
		break;
	}

	BaseClass::OnKeyCodePressed( code );
}

CGameUIConfirmationPanel::CGameUIConfirmationPanel( Panel *pParent, const char *pszName ) : BaseClass( pParent, pszName ),
	m_pMessage( NULL ),
	m_pOkButton( NULL ),
	m_pCancelButton( NULL ),
	m_pData( NULL )
{
	SetProportional( true );
	SetDeleteSelfOnClose( true );
	SetMoveable( false );
	m_bModal = true;

	m_pMessage = new Label( this, "Message", "" );
	m_pOkButton = new HybridButton( this, "OkButton", "", this, "Ok" );
	m_pCancelButton = new HybridButton( this, "CancelButton", "", this, "Cancel" );
}

void CGameUIConfirmationPanel::SetData( KeyValues *pData )
{
	m_Callbacks.RemoveAllHandlers();

	if ( m_pData )
	{
		m_pData->deleteThis();
	}

	if ( pData )
		m_pData = pData ? pData->MakeCopy() : NULL;
	else
		m_pData = NULL;

	if ( m_pData )
	{
		IEventHandler< IConfirmationCallback > *pHandler = (IEventHandler< IConfirmationCallback > *)pData->GetPtr( "Confirmation/ConfirmationCallback" );
		if ( pHandler )
		{
			m_Callbacks.AddHandler( pHandler );
		}
	}
}
