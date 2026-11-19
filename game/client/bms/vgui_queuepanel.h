//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: declaration of Crowbar's vgui_controls QueuePanel (retail vgui_controls code, not
//			rebuilt here) as the client HUD elements use it.
//
//=============================================================================//

#ifndef VGUI_QUEUEPANEL_H
#define VGUI_QUEUEPANEL_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Panel.h"

namespace vgui
{

// Shows queued child panels one after another, each fading in, holding and fading out.
class QueuePanel : public Panel
{
	DECLARE_CLASS_SIMPLE( QueuePanel, Panel );
public:
	QueuePanel( Panel *parent, const char *panelName );
	~QueuePanel();

	virtual void ApplySchemeSettings( IScheme *pScheme );
	virtual void ApplySettings( KeyValues *inResourceData );
	virtual void GetSettings( KeyValues *outResourceData );
	virtual void OnThink();
	virtual void Paint();
	virtual void RemoveAllPanels();
	virtual void AddPanel( Panel *pPanel );

	// Shows a queued panel again at the given alpha.
	void RefreshPanel( Panel *pPanel, float flAlpha );

private:
	unsigned char m_QueueData0[0x160 - sizeof( Panel )];
public:
	float m_flFadeInTime;
	float m_flHoldTime;
	float m_flFadeOutTime;
private:
	unsigned char m_QueueData1[0x1c];
};

}

#endif // VGUI_QUEUEPANEL_H
