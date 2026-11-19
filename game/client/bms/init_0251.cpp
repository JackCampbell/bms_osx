//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: intro credits: the server sends localization tokens that are queued as labels,
//			or the queue's fade-in, hold and fade-out times.
//
//=============================================================================//

#include "cbase.h"
#include "hud.h"
#include "hudelement.h"
#include "hud_macros.h"
#include "iclientmode.h"
#include "igamesystem.h"
#include "vgui/ILocalize.h"
#include "vgui_controls/Controls.h"
#include "vgui_controls/Label.h"
#include "vgui_queuepanel.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

static void __MsgFunc_CHudIntroCredits_IntroCredits( bf_read &msg );

class CHudIntroCredits : public CHudElement, public vgui::QueuePanel, public CAutoGameSystem
{
	DECLARE_CLASS_SIMPLE( CHudIntroCredits, vgui::QueuePanel );
public:
	CHudIntroCredits( const char *pElementName ) : CHudElement( pElementName ), BaseClass( g_pClientMode->GetViewport(), "CHudIntroCredits" )
	{
		HOOK_HUD_MESSAGE( CHudIntroCredits, IntroCredits );
		UnregisterForRenderGroup( "nopostprocess" );
	}

	virtual bool IsVisible()
	{
		return true;
	}

	virtual void Reset()
	{
		RemoveAllPanels();
	}

	virtual void AddPanel( Panel *pPanel )
	{
		if ( gHUD.m_pHudLayout )
		{
			pPanel->ApplySettings( gHUD.m_pHudLayout->FindKey( "CHudIntroCreditsLabel" ) );
		}
		BaseClass::AddPanel( pPanel );
	}

	void MsgFunc_IntroCredits( bf_read &msg )
	{
		g_pVGuiLocalize->AddFile( "resource/credits_%language%.txt", "GAME", true );

		if ( msg.ReadByte() )
		{
			m_flFadeInTime = msg.ReadFloat();
			m_flHoldTime = msg.ReadFloat();
			m_flFadeOutTime = msg.ReadFloat();
			return;
		}

		char szToken[128];
		char szUnused[128];
		msg.ReadString( szToken, sizeof( szToken ) );
		msg.ReadString( szUnused, sizeof( szUnused ) );
		AddPanel( new vgui::Label( this, "", g_pVGuiLocalize->Find( szToken ) ) );
	}
};

DECLARE_HUDELEMENT( CHudIntroCredits );
DECLARE_HUD_MESSAGE( CHudIntroCredits, IntroCredits );
