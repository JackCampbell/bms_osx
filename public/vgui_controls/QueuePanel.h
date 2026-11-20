//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Shows child panels in a row or column, fading each out after a delay
//			and sliding the rest into its place.
//
//=============================================================================//

#ifndef QUEUEPANEL_H
#define QUEUEPANEL_H

#ifdef _WIN32
#pragma once
#endif

#include <vgui_controls/Panel.h>
#include "tier1/utlvector.h"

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
protected:
	float m_flFadeDelay;
	float m_flFadeTime;
	float m_flShiftTime;
private:
	int m_iTall;
	int m_iWide;
	CUtlVector< Panel * > m_FadingPanels;
};

}

#endif // QUEUEPANEL_H
