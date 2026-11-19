//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Shows child panels in a row or column, fading each out after a delay
//			and sliding the rest into its place.
//
//=============================================================================//

#include <vgui_controls/Panel.h>
#include <vgui_controls/AnimationController.h>
#include <KeyValues.h>
#include "tier1/utlvector.h"

// memdbgon must be the last include file in a .cpp file!!!
#include <tier0/memdbgon.h>

namespace vgui
{

class QueuePanel : public Panel
{
	DECLARE_CLASS_SIMPLE( QueuePanel, Panel );
public:
	QueuePanel();
	QueuePanel( Panel *parent );
	QueuePanel( Panel *parent, const char *panelName );
	QueuePanel( Panel *parent, const char *panelName, HScheme scheme );
	~QueuePanel();

	virtual void ApplySchemeSettings( IScheme *pScheme );
	virtual void ApplySettings( KeyValues *inResourceData );
	virtual void GetSettings( KeyValues *outResourceData );
	virtual void OnThink();
	virtual void Paint();
	virtual void RemoveAllPanels();
	virtual void AddPanel( Panel *pPanel );

	void RefreshPanel( Panel *pPanel, float flAlpha );

private:
	void LayoutPanels();
	bool IsPanelInside( Panel *pPanel );
	bool ShouldFadePanel( Panel *pPanel );
	void FadePanel( Panel *pPanel );

	bool m_bBestFit;
	bool m_bReverse;
	bool m_bVerticalShift;
	bool m_bFadeOnlyVisible;
	bool m_bFadeOnlyTop;
	float m_flFadeDelay;
	float m_flFadeTime;
	float m_flShiftTime;
	int m_iTall;
	int m_iWide;
	CUtlVector< Panel * > m_FadingPanels;
};

}

using namespace vgui;

QueuePanel::QueuePanel()
{
}

QueuePanel::QueuePanel( Panel *parent ) : Panel( parent )
{
}

QueuePanel::QueuePanel( Panel *parent, const char *panelName ) : Panel( parent, panelName )
{
}

QueuePanel::QueuePanel( Panel *parent, const char *panelName, HScheme scheme ) : Panel( parent, panelName, scheme )
{
}

QueuePanel::~QueuePanel()
{
	RemoveAllPanels();
}

void QueuePanel::RemoveAllPanels()
{
	m_FadingPanels.RemoveAll();

	while ( GetChildCount() )
	{
		Panel *pChild = GetChild( 0 );
		pChild->SetParent( (Panel *)NULL );
		pChild->MarkForDeletion();
	}
}

void QueuePanel::ApplySettings( KeyValues *inResourceData )
{
	BaseClass::ApplySettings( inResourceData );

	m_bBestFit = inResourceData->GetInt( "bestfit", 1 ) != 0;
	m_bVerticalShift = inResourceData->GetInt( "verticalshift", 1 ) != 0;
	m_bReverse = inResourceData->GetInt( "reverse", 0 ) != 0;
	m_flShiftTime = inResourceData->GetFloat( "shifttime", 0.3f );
	m_flFadeDelay = inResourceData->GetFloat( "fadedelay", 1.0f );
	m_flFadeTime = inResourceData->GetFloat( "fadetime", 1.0f );
	m_bFadeOnlyVisible = inResourceData->GetInt( "fadeonlyvisible", 0 ) != 0;
	m_bFadeOnlyTop = inResourceData->GetInt( "fadeonlytop", 0 ) != 0;
}

void QueuePanel::GetSettings( KeyValues *outResourceData )
{
	BaseClass::GetSettings( outResourceData );

	outResourceData->SetInt( "bestfit", m_bBestFit );
	outResourceData->SetInt( "verticalshift", m_bVerticalShift );
	outResourceData->SetInt( "reverse", m_bReverse );
	outResourceData->SetFloat( "shifttime", m_flShiftTime );
	outResourceData->SetFloat( "fadedelay", m_flFadeDelay );
	outResourceData->SetFloat( "fadetime", m_flFadeTime );
	outResourceData->SetInt( "fadeonlyvisible", m_bFadeOnlyVisible );
	outResourceData->SetInt( "fadeonlytop", m_bFadeOnlyTop );
}

void QueuePanel::AddPanel( Panel *pPanel )
{
	if ( GetChildCount() )
	{
		Panel *pLast = GetChild( GetChildCount() - 1 );
		int x, y;
		pLast->GetPos( x, y );

		if ( m_bVerticalShift )
		{
			if ( m_bReverse )
				y -= pPanel->GetTall();
			else
				y += pLast->GetTall();
		}
		else
		{
			if ( m_bReverse )
				x -= pPanel->GetWide();
			else
				x += pLast->GetWide();
		}

		pPanel->SetPos( x, y );
	}
	else if ( m_bReverse )
	{
		if ( m_bVerticalShift )
			pPanel->SetPos( 0, GetTall() - pPanel->GetTall() );
		else
			pPanel->SetPos( GetWide() - pPanel->GetWide(), 0 );
	}

	if ( m_bVerticalShift )
		pPanel->SetWide( GetWide() );
	else
		pPanel->SetTall( GetTall() );

	pPanel->SetParent( this );
}

void QueuePanel::Paint()
{
	int x = 0, y = 0;
	if ( m_bReverse )
	{
		if ( m_bVerticalShift )
			y = GetTall();
		else
			x = GetWide();
	}

	for ( int i = 0; i < GetChildCount(); i++ )
	{
		Panel *pChild = GetChild( i );
		if ( !pChild->GetAlpha() )
		{
			pChild->MarkForDeletion();
			m_FadingPanels.FindAndRemove( pChild );
			continue;
		}

		int px, py;
		pChild->GetPos( px, py );

		if ( m_bVerticalShift )
		{
			if ( m_bReverse )
				y -= pChild->GetTall();

			if ( py != y )
			{
				if ( m_flShiftTime > 0.0f )
					GetAnimationController()->RunAnimationCommand( pChild, "ypos", y, 0.0f, m_flShiftTime, AnimationController::INTERPOLATOR_DEACCEL );
				else
					pChild->SetPos( px, y );
			}

			if ( !m_bReverse )
				y += pChild->GetTall();
		}
		else
		{
			if ( m_bReverse )
				x -= pChild->GetWide();

			if ( px != x )
			{
				if ( m_flShiftTime > 0.0f )
					GetAnimationController()->RunAnimationCommand( pChild, "xpos", x, 0.0f, m_flShiftTime, AnimationController::INTERPOLATOR_DEACCEL );
				else
					pChild->SetPos( x, py );
			}

			if ( !m_bReverse )
				x += pChild->GetWide();
		}
	}
}

bool QueuePanel::IsPanelInside( Panel *pPanel )
{
	int x, y, wide, tall;
	pPanel->GetBounds( x, y, wide, tall );
	return x + wide <= GetWide() && y + tall <= GetTall();
}

bool QueuePanel::ShouldFadePanel( Panel *pPanel )
{
	int x, y;
	pPanel->GetPos( x, y );

	if ( m_bFadeOnlyTop )
		return pPanel == GetChild( 0 );

	if ( !m_bFadeOnlyVisible )
		return true;

	return IsPanelInside( pPanel );
}

void QueuePanel::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	GetSize( m_iWide, m_iTall );

	for ( int i = 0; i < GetChildCount(); i++ )
	{
		if ( m_bVerticalShift )
			GetChild( i )->SetWide( GetWide() );
		else
			GetChild( i )->SetTall( GetTall() );
	}
}

void QueuePanel::FadePanel( Panel *pPanel )
{
	if ( !ShouldFadePanel( pPanel ) )
		return;

	if ( m_FadingPanels.Find( pPanel ) != m_FadingPanels.InvalidIndex() )
		return;

	m_FadingPanels.AddToTail( pPanel );
	GetAnimationController()->RunAnimationCommand( pPanel, "alpha", 0.0f, m_flFadeDelay, m_flFadeTime, AnimationController::INTERPOLATOR_LINEAR );
}

void QueuePanel::RefreshPanel( Panel *pPanel, float flAlpha )
{
	m_FadingPanels.FindAndRemove( pPanel );

	if ( !ShouldFadePanel( pPanel ) )
		return;

	m_FadingPanels.AddToTail( pPanel );
	GetAnimationController()->CancelAnimation( pPanel, "alpha" );
	pPanel->SetAlpha( flAlpha );
	GetAnimationController()->RunAnimationCommand( pPanel, "alpha", 0.0f, m_flFadeDelay, m_flFadeTime, AnimationController::INTERPOLATOR_LINEAR );
}

void QueuePanel::LayoutPanels()
{
	int nBestDiff = 64;
	int nTall = 0, nWide = 0;
	for ( int i = 0; i < GetChildCount(); i++ )
	{
		if ( m_bVerticalShift )
		{
			nTall += GetChild( i )->GetTall();
			int nDiff = abs( nTall - m_iTall );
			if ( nDiff < nBestDiff )
			{
				SetTall( nTall );
				nBestDiff = nDiff;
			}
		}
		else
		{
			nWide += GetChild( i )->GetWide();
			int nDiff = abs( nWide - m_iWide );
			if ( nDiff < nBestDiff )
			{
				SetWide( nWide );
				nBestDiff = nDiff;
			}
		}
	}
}

void QueuePanel::OnThink()
{
	if ( m_bBestFit )
		LayoutPanels();

	for ( int i = 0; i < GetChildCount(); i++ )
	{
		FadePanel( GetChild( i ) );
	}
}
