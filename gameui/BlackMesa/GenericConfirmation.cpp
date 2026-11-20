//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa's confirmation box (from Portal 2's BaseModUI GenericConfirmation)
//
//=============================================================================//

#include "GenericConfirmation.h"
#include "BlackMesaBasePanel.h"

#include "vgui/IPanel.h"
#include "vgui/IScheme.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/Label.h"
#include "KeyValues.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

//=============================================================================
GenericConfirmation::~GenericConfirmation()
{
}

//=============================================================================
void GenericConfirmation::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	LoadLayout();
}

//=============================================================================
void GenericConfirmation::ApplySettings( KeyValues *pInResourceData )
{
	BaseClass::ApplySettings( pInResourceData );

	m_nMinWide = vgui::scheme()->GetProportionalScaledValue( GetProportionalMode(), pInResourceData->GetInt( "minWide", 0 ) );
	m_nMinTall = vgui::scheme()->GetProportionalScaledValue( GetProportionalMode(), pInResourceData->GetInt( "minTall", 0 ) );
}

//=============================================================================
void GenericConfirmation::OnOpen()
{
	BaseClass::OnOpen();

	m_bNeedsMoveToFront = true;
}

//=============================================================================
void GenericConfirmation::LoadLayout()
{
	BaseClass::LoadLayout();

	SetPaintBackgroundEnabled( true );

	int nBorder = vgui::scheme()->GetProportionalScaledValueEx( GetProportionalMode(), GetScheme(), 8 );

	int screenWide, screenTall;
	CBlackMesaBasePanel::GetSingleton().GetSize( screenWide, screenTall );

	int buttonWide = 0, buttonTall = 0;

	vgui::Button *pOkButton = dynamic_cast< vgui::Button * >( FindChildByName( "BtnOk" ) );
	vgui::Button *pCancelButton = dynamic_cast< vgui::Button * >( FindChildByName( "BtnCancel" ) );

	int dialogWide = 0;
	vgui::Label *pLblTitle = dynamic_cast< vgui::Label * >( FindChildByName( "LblTitle" ) );
	if ( pLblTitle )
	{
		int titleWide, titleTall;
		pLblTitle->GetContentSize( titleWide, titleTall );
		int w = titleWide + vgui::scheme()->GetProportionalScaledValueEx( GetProportionalMode(), GetScheme(), 90 );
		if ( w > dialogWide )
			dialogWide = w;
	}

	int dialogTall = 0;
	if ( m_pLblMessage )
	{
		int msgWide, msgTall;
		m_pLblMessage->GetContentSize( msgWide, msgTall );
		if ( msgWide >= screenWide - 99 )
		{
			m_pLblMessage->SetWrap( true );
			m_pLblMessage->SetWide( screenWide - 100 );
			m_pLblMessage->SetTextInset( 0, 0 );
			m_pLblMessage->GetContentSize( msgWide, msgTall );
		}

		int padWide = vgui::scheme()->GetProportionalScaledValueEx( GetProportionalMode(), GetScheme(), 80 );
		int padTall = vgui::scheme()->GetProportionalScaledValueEx( GetProportionalMode(), GetScheme(), 50 );
		dialogWide = Max( dialogWide, msgWide + padWide );
		int h = msgTall + padTall;
		if ( h > dialogTall )
			dialogTall = h;
		dialogTall += nBorder;
	}

	int wide = Max( m_nMinWide, dialogWide );
	int tall = Max( m_nMinTall, dialogTall );

	SetPos( ( screenWide - dialogWide ) / 2, ( screenTall - dialogTall ) / 2 );
	SetSize( wide, tall );

	if ( m_pLblMessage )
	{
		int msgWide, msgTall;
		m_pLblMessage->GetContentSize( msgWide, msgTall );
		m_pLblMessage->SetPos( ( wide - msgWide ) / 2, ( tall - msgTall ) / 2 - nBorder );
		m_pLblMessage->SetSize( msgWide, msgTall );
	}

	if ( pOkButton )
	{
		pOkButton->SetVisible( m_data.bOkButtonEnabled );
	}

	if ( pCancelButton )
	{
		pCancelButton->SetVisible( m_data.bCancelButtonEnabled );
	}

	if ( m_data.bCancelButtonEnabled )
	{
		if ( m_data.bOkButtonEnabled )
		{
			pCancelButton->GetSize( buttonWide, buttonTall );

			if ( wide > m_nMinWide )
			{
				int x = wide - nBorder - vgui::scheme()->GetProportionalScaledValueEx( GetProportionalMode(), GetScheme(), 40 ) - pCancelButton->GetWide();
				pCancelButton->SetPos( x, tall - nBorder - buttonTall );
				x -= nBorder;
				x -= pOkButton->GetWide();
				pOkButton->SetPos( x, tall - nBorder - buttonTall );
			}
			else
			{
				pOkButton->SetPos( wide / 2 - buttonWide - nBorder / 2, tall - nBorder - buttonTall );
				pCancelButton->SetPos( wide / 2 + nBorder / 2, tall - nBorder - buttonTall );
			}
		}
		else
		{
			pCancelButton->GetSize( buttonWide, buttonTall );
			pCancelButton->SetPos( ( wide - buttonWide ) / 2, tall - nBorder - buttonTall );
		}
	}
	else if ( m_data.bOkButtonEnabled )
	{
		pOkButton->GetSize( buttonWide, buttonTall );
		pOkButton->SetPos( ( wide - buttonWide ) / 2, tall - nBorder - buttonTall );
	}
}

//=============================================================================
void GenericConfirmation::PaintBackground()
{
	BaseClass::PaintBackground();

	int wide, tall;
	GetSize( wide, tall );
	CBlackMesaBasePanel::DrawBorderedRect( BORDER_INNER, 0, 0, wide, tall );

	if ( m_bNeedsMoveToFront )
	{
		vgui::ipanel()->MoveToFront( GetVPanel() );
		m_bNeedsMoveToFront = false;
	}
}

//=============================================================================
void GenericConfirmation::OnCommand( const char *command )
{
	if ( !V_stricmp( "Ok", command ) )
	{
		if ( m_data.bOkButtonEnabled )
		{
			if ( !NavigateBack() )
			{
				Close();
			}

			if ( m_data.pfnOkCallback )
			{
				m_data.pfnOkCallback();
			}
		}
	}
	else if ( !V_stricmp( "Cancel", command ) )
	{
		if ( m_data.bCancelButtonEnabled )
		{
			if ( !NavigateBack() )
			{
				Close();
			}

			if ( m_data.pfnCancelCallback )
			{
				m_data.pfnCancelCallback();
			}
		}
	}
}

//=============================================================================
GenericConfirmation::GenericConfirmation( vgui::Panel *parent, const char *panelName, WINDOW_TYPE windowType, WINDOW_PRIORITY windowPriority ) :
	BaseClass( parent, panelName, windowType, windowPriority ),
	m_bNeedsMoveToFront( true ),
	m_nMinWide( 0 ),
	m_nMinTall( 0 )
{
	SetProportional( true );
	SetDeleteSelfOnClose( true );

	m_bModalInputFocus = true;

	m_pLblMessage = new vgui::Label( this, "LblMessage", "" );
}

//=============================================================================
void GenericConfirmation::SetUsageData( const Data_t &data )
{
	SetTitle( data.pWindowTitle, false );
	m_pLblMessage->SetText( data.pMessageText );

	m_data = data;

	LoadLayout();
}
