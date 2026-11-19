//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa's chat: game/client/hud_chat.h's CHudChat with Steam avatars and
//			developer icons drawn next to the history lines, and a custom-painted frame.
//
//=============================================================================//

#ifndef BMS_HUD_CHAT_H
#define BMS_HUD_CHAT_H
#ifdef _WIN32
#pragma once
#endif

// replaces game/client/hud_chat.h
#define HUD_CHAT_H

#include <hud_basechat.h>
#include "utlmap.h"

class CAvatarImage;

namespace vgui
{
	class Button;
	class ScrollBar;
}

class CHudChat : public CBaseHudChat
{
	DECLARE_CLASS_SIMPLE( CHudChat, CBaseHudChat );

public:
	CHudChat( const char *pElementName );
	~CHudChat();

	virtual void	Init( void );
	virtual void	Reset( void );
	virtual void	ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void	OnTick( void );

	virtual void	StartMessageMode( int iMessageModeType );
	virtual void	StopMessageMode( void );

	void			MsgFunc_SayText( bf_read &msg );
	void			MsgFunc_SayText2( bf_read &msg );
	void			MsgFunc_TextMsg( bf_read &msg );

	virtual Color	GetTextColorForClient( TextColor colorNum, int clientIndex );
	virtual Color	GetClientColor( int clientIndex );

	virtual void	PaintBackground( void );

private:
	struct ChatAvatar_t
	{
		int		m_nTextPos;
		int		m_nIconPos;
		uint32	m_nAccountID;
	};

	Color			GetLocalTeamColor( void );
	void			UpdateChatColors( void );
	void			LayoutChat( void );
	void			ReleaseCursor( void );
	int				GetAvatarSize( void );
	void			UpdateAvatarPositions( void );
	vgui::ScrollBar	*GetScrollBar( void );
	void			PaintScrollBar( float flAlpha, const Color &clrHighlight );
	CAvatarImage	*GetAvatarImage( uint32 nAccountID );
	void			PrintChatLine( int iPlayerIndex, bool bDeveloper, const wchar_t *pwszName, const char *pszText );
	void			PaintAvatars( void );

	vgui::HFont		m_hScoreboardFont;
	vgui::HFont		m_hBmsChatFont;
	bool			m_bCursorOverride;
	CUtlVector< ChatAvatar_t > m_ChatAvatars;
	int				m_nLastTextStreamCount;
	CUtlMap< uint32, CAvatarImage * > m_mapAvatars;
	int				m_nDeveloperIcon;
};

#endif // BMS_HUD_CHAT_H
