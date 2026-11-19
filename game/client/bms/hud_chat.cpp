//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose:
//
//=============================================================================//

#include "cbase.h"
#include "bms_hud_chat.h"
#include "hud_macros.h"
#include "text_message.h"
#include "vguicenterprint.h"
#include "hud_basechat.h"
#include <vgui/ILocalize.h>
#include <vgui/IInput.h>
#include <vgui/IScheme.h>
#include <vgui/ISurface.h>
#include <vgui/ISystem.h>
#include <vgui_controls/Button.h>
#include <vgui_controls/RichText.h>
#include <vgui_controls/ScrollBar.h>
#include <vgui_controls/ScrollBarSlider.h>
#include "c_playerresource.h"
#include "vgui_avatarimage.h"
#include "steam/steam_api.h"
#include "bm_mp_teamplay_gamerules.h"
#include "bms_ui_helpers.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// TU 283 (bms-ccl-world-a)
extern Color g_clrBmsUIOrange;
extern Color g_clrBmsUIBackground;
Color BmsUI_GetTeamColorKeepAlpha( const Color &clrDefault, int iTeam );

DECLARE_HUDELEMENT( CHudChat );

static Color s_clrChatButtonBg( 0, 0, 0, 90 );
static Color s_clrChatScrollTrack( 255, 255, 255, 24 );
static Color s_clrChatText( 255, 255, 255, 150 );
static Color s_clrChatFilterBg( 0, 0, 0, 180 );
static Color s_clrChatTransparent( 0, 0, 0, 0 );

//-----------------------------------------------------------------------------
// Purpose: Overrides base reset to not cancel chat at round restart
//-----------------------------------------------------------------------------
void CHudChat::Reset( void )
{
}

DECLARE_HUD_MESSAGE( CHudChat, SayText );
DECLARE_HUD_MESSAGE( CHudChat, SayText2 );
DECLARE_HUD_MESSAGE( CHudChat, TextMsg );

static inline Color ScaleAlpha( const Color &clr, float flAlpha )
{
	return Color( clr.r(), clr.g(), clr.b(), clr.a() * flAlpha );
}

//=====================
//CHudChat
//=====================

void CHudChat::Init( void )
{
	BaseClass::Init();

	HOOK_HUD_MESSAGE( CHudChat, SayText );
	HOOK_HUD_MESSAGE( CHudChat, SayText2 );
	HOOK_HUD_MESSAGE( CHudChat, TextMsg );
}

Color CHudChat::GetTextColorForClient( TextColor colorNum, int clientIndex )
{
	return BaseClass::GetTextColorForClient( colorNum, clientIndex );
}

void CHudChat::ApplySchemeSettings( vgui::IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	SetPaintBackgroundType( 0 );
	SetPaintBorderEnabled( false );

	vgui::IScheme *pClientScheme = vgui::scheme()->GetIScheme( vgui::scheme()->GetScheme( "ClientScheme" ) );
	m_hScoreboardFont = pClientScheme ? pClientScheme->GetFont( "BmsScoreboardSmall", true ) : 0;
	m_hBmsChatFont = pScheme->GetFont( "ChatFont" );

	if ( m_nDeveloperIcon == -1 )
	{
		m_nDeveloperIcon = vgui::surface()->CreateNewTextureID();
		vgui::surface()->DrawSetTextureFile( m_nDeveloperIcon, "vgui/icons/icon_developer", true, false );
	}
}

static void StyleChatButton( vgui::Button *pButton, const Color &fgColor, const Color &bgColor )
{
	if ( pButton->Panel::GetBorder() )
	{
		pButton->SetDefaultBorder( NULL );
		pButton->SetDepressedBorder( NULL );
		pButton->SetKeyFocusBorder( NULL );
	}

	pButton->SetDefaultColor( s_clrChatText, s_clrChatTransparent );
	pButton->SetArmedColor( fgColor, bgColor );
	pButton->SetDepressedColor( fgColor, bgColor );
}

void CHudChat::StartMessageMode( int iMessageModeType )
{
	BaseClass::StartMessageMode( iMessageModeType );

	if ( GetChatHistory() )
	{
		GetChatHistory()->SetPaintBorderEnabled( false );
	}
	m_pChatInput->SetPaintBorderEnabled( false );

	CHudChatHistory *pHistory = GetChatHistory();
	if ( pHistory )
	{
		int x = pHistory->GetWide() / 2;
		int y = pHistory->GetTall() / 2;
		pHistory->LocalToScreen( x, y );
		vgui::input()->SetCursorPos( x, y );
	}

	vgui::input()->SetCursorOveride( vgui::dc_arrow );
	m_bCursorOverride = true;
}

Color CHudChat::GetClientColor( int clientIndex )
{
	if ( clientIndex == 0 ) // console msg
	{
		return g_ColorGreen;
	}
	else if ( g_PR )
	{
		int iTeam = g_PR->GetTeam( clientIndex );
		CBM_MP_Teamplay_GameRules *pRules = BlackMesaMPTeamplayGameRules();
		if ( pRules )
		{
			Color clrTeam;
			pRules->GetTeamColor( iTeam, clrTeam );
			return clrTeam;
		}
	}

	return g_ColorYellow;
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *pszName - 
//			iSize - 
//			*pbuf - 
//-----------------------------------------------------------------------------
void CHudChat::MsgFunc_SayText( bf_read &msg )
{
	char szString[256];

	msg.ReadByte(); // client ID
	msg.ReadString( szString, sizeof(szString) );
	Printf( CHAT_FILTER_NONE, "%s", szString );
}

// Message handler for text messages
// displays a string, looking them up from the titles.txt file, which can be localised
// parameters:
//   byte:   message direction  ( HUD_PRINTCONSOLE, HUD_PRINTNOTIFY, HUD_PRINTCENTER, HUD_PRINTTALK )
//   string: message 
// optional parameters:
//   string: message parameter 1
//   string: message parameter 2
//   string: message parameter 3
//   string: message parameter 4
// any string that starts with the character '#' is a message name, and is used to look up the real message in titles.txt
// the next (optional) one to four strings are parameters for that string (which can also be message names if they begin with '#')
void CHudChat::MsgFunc_TextMsg( bf_read &msg )
{
	char szString[2048];
	int msg_dest = msg.ReadByte();
	static char szBuf[6][256];

	msg.ReadString( szString, sizeof(szString) );
	char *msg_text = hudtextmessage->LookupString( szString, &msg_dest );
	Q_strncpy( szBuf[0], msg_text, sizeof( szBuf[0] ) );
	msg_text = szBuf[0];

	// keep reading strings and using C format strings for subsituting the strings into the localised text string
	msg.ReadString( szString, sizeof(szString) );
	char *sstr1 = hudtextmessage->LookupString( szString );
	Q_strncpy( szBuf[1], sstr1, sizeof( szBuf[1] ) );
	sstr1 = szBuf[1];

	StripEndNewlineFromString( sstr1 );  // these strings are meant for subsitution into the main strings, so cull the automatic end newlines
	msg.ReadString( szString, sizeof(szString) );
	char *sstr2 = hudtextmessage->LookupString( szString );
	Q_strncpy( szBuf[2], sstr2, sizeof( szBuf[2] ) );
	sstr2 = szBuf[2];
	
	StripEndNewlineFromString( sstr2 );
	msg.ReadString( szString, sizeof(szString) );
	char *sstr3 = hudtextmessage->LookupString( szString );
	Q_strncpy( szBuf[3], sstr3, sizeof( szBuf[3] ) );
	sstr3 = szBuf[3];

	StripEndNewlineFromString( sstr3 );
	msg.ReadString( szString, sizeof(szString) );
	char *sstr4 = hudtextmessage->LookupString( szString );
	Q_strncpy( szBuf[4], sstr4, sizeof( szBuf[4] ) );
	sstr4 = szBuf[4];
	
	StripEndNewlineFromString( sstr4 );
	char *psz = szBuf[5];

	if ( !cl_showtextmsg.GetInt() )
		return;

	switch ( msg_dest )
	{
	case HUD_PRINTCENTER:
		Q_snprintf( psz, sizeof( szBuf[5] ), msg_text, sstr1, sstr2, sstr3, sstr4 );
		internalCenterPrint->Print( ConvertCRtoNL( psz ) );
		break;

	case HUD_PRINTNOTIFY:
		psz[0] = 1;  // mark this message to go into the notify buffer
		Q_snprintf( psz+1, sizeof( szBuf[5] ) - 1, msg_text, sstr1, sstr2, sstr3, sstr4 );
		Msg( "%s", ConvertCRtoNL( psz ) );
		break;

	case HUD_PRINTTALK:
		Q_snprintf( psz, sizeof( szBuf[5] ), msg_text, sstr1, sstr2, sstr3, sstr4 );
		Printf( CHAT_FILTER_NONE, "%s", ConvertCRtoNL( psz ) );
		break;

	case HUD_PRINTCONSOLE:
		Q_snprintf( psz, sizeof( szBuf[5] ), msg_text, sstr1, sstr2, sstr3, sstr4 );
		Msg( "%s", ConvertCRtoNL( psz ) );
		break;
	}
}

void CHudChat::StopMessageMode( void )
{
	BaseClass::StopMessageMode();

	ReleaseCursor();
}

Color CHudChat::GetLocalTeamColor( void )
{
	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	return BmsUI_GetTeamColorKeepAlpha( g_clrBmsUIOrange, pPlayer ? pPlayer->GetTeamNumber() : 0 );
}

void CHudChat::UpdateChatColors( void )
{
	Color clrTeam = GetLocalTeamColor();

	CHudChatHistory *pHistory = GetChatHistory();
	if ( pHistory )
	{
		pHistory->SetBgColor( s_clrChatTransparent );
		pHistory->SetPaintBorderEnabled( false );

		vgui::ScrollBar *pScrollBar = GetScrollBar();
		if ( pScrollBar )
		{
			int nWide = BmsUI_YRes( 16 );
			if ( nWide != pScrollBar->GetWide() )
			{
				pScrollBar->SetWide( nWide );
				pHistory->InvalidateLayout();
			}

			pScrollBar->SetPaintBackgroundEnabled( false );
			if ( pScrollBar->GetSlider() )
			{
				pScrollBar->GetSlider()->SetPaintEnabled( false );
				pScrollBar->GetSlider()->SetPaintBackgroundEnabled( false );
			}

			for ( int i = 0; i < 2; i++ )
			{
				vgui::Button *pButton = pScrollBar->GetButton( i );
				if ( !pButton )
					continue;

				StyleChatButton( pButton, s_clrChatTransparent, s_clrChatTransparent );

				wchar_t wszText[4];
				pButton->GetText( wszText, sizeof( wszText ) );
				if ( wszText[0] )
				{
					pButton->SetText( L"" );
				}
			}
		}
	}

	m_pChatInput->SetPaintBorderEnabled( false );
	m_pChatInput->SetPaintBackgroundEnabled( false );
	m_pChatInput->GetPrompt()->SetPaintBackgroundEnabled( false );
	m_pChatInput->GetPrompt()->SetFgColor( clrTeam );
	m_pChatInput->GetInputPanel()->SetBgColor( s_clrChatTransparent );

	if ( m_pFiltersButton )
	{
		StyleChatButton( m_pFiltersButton, clrTeam, s_clrChatButtonBg );
		if ( m_hScoreboardFont && m_pFiltersButton->GetFont() != m_hScoreboardFont )
		{
			m_pFiltersButton->SetFont( m_hScoreboardFont );
		}
	}

	CHudChatFilterPanel *pFilterPanel = GetChatFilterPanel();
	if ( pFilterPanel && pFilterPanel->IsVisible() )
	{
		pFilterPanel->SetPaintBackgroundType( 0 );
		pFilterPanel->SetPaintBorderEnabled( false );
		pFilterPanel->SetPaintBackgroundEnabled( true );
		pFilterPanel->SetBgColor( s_clrChatFilterBg );

		if ( m_pFiltersButton )
		{
			int x = 0;
			int y = m_pFiltersButton->GetTall();
			m_pFiltersButton->LocalToScreen( x, y );
			pFilterPanel->SetPos( x + m_pFiltersButton->GetWide() - pFilterPanel->GetWide(), y + BmsUI_YRes( 4 ) );
		}
	}
}

void CHudChat::LayoutChat( void )
{
	int wide, tall;
	GetSize( wide, tall );

	int nInset = BmsUI_YRes( 12 );
	int nGap = BmsUI_YRes( 5 );
	int nInputTall = m_iFontHeight;
	int nInputY = tall - nInset - ( nInputTall + nGap * 2 );
	int nHistoryY = nInset;

	if ( m_pFiltersButton && m_pFiltersButton->GetFont() )
	{
		wchar_t wszText[64];
		m_pFiltersButton->GetText( wszText, sizeof( wszText ) );

		int nTextWide, nTextTall;
		vgui::surface()->GetTextSize( m_pFiltersButton->GetFont(), wszText, nTextWide, nTextTall );

		int nTextInset = BmsUI_YRes( 10 );
		int nButtonWide = nTextWide + nTextInset * 2 + BmsUI_YRes( 4 ) * 2 + BmsUI_YRes( 6 );
		int nButtonTall = nTextTall + BmsUI_YRes( 4 ) * 2;
		int nButtonY = BmsUI_YRes( 6 );

		int ix, iy;
		m_pFiltersButton->GetTextInset( &ix, &iy );
		if ( nTextInset != ix )
		{
			m_pFiltersButton->SetContentAlignment( vgui::Label::a_west );
			m_pFiltersButton->SetTextInset( nTextInset, 0 );
		}

		m_pFiltersButton->SetBounds( wide - nInset - nButtonWide, nButtonY, nButtonWide, nButtonTall );
		nHistoryY = nButtonY + nButtonTall + BmsUI_YRes( 2 );
	}

	m_pChatInput->SetBounds( nInset + nGap, nInputY + nGap, wide - nInset * 2 - nGap * 2, nInputTall );

	if ( GetChatHistory() )
	{
		GetChatHistory()->SetBounds( nInset, nHistoryY, wide - nInset * 2, nInputY - BmsUI_YRes( 8 ) - nHistoryY );
	}
}

void CHudChat::ReleaseCursor( void )
{
	if ( !m_bCursorOverride )
		return;

	if ( vgui::input()->GetCursorOveride() == vgui::dc_arrow )
	{
		vgui::input()->SetCursorOveride( 0 );
	}
	m_bCursorOverride = false;
}

int CHudChat::GetAvatarSize( void )
{
	if ( !m_hBmsChatFont )
		return 0;

	return MAX( 8, vgui::surface()->GetFontTall( m_hBmsChatFont ) - BmsUI_YRes( 2 ) );
}

void CHudChat::UpdateAvatarPositions( void )
{
	CHudChatHistory *pHistory = GetChatHistory();
	if ( !pHistory )
		return;

	int nCount = pHistory->GetTextStreamCount();
	if ( nCount < m_nLastTextStreamCount )
	{
		// the history culled the first half of its text
		int nCulled = pHistory->GetMaxCharCount() / 2;
		for ( int i = m_ChatAvatars.Count() - 1; i >= 0; i-- )
		{
			ChatAvatar_t &avatar = m_ChatAvatars[i];
			avatar.m_nTextPos -= nCulled;
			if ( avatar.m_nIconPos >= 0 )
			{
				avatar.m_nIconPos -= nCulled;
			}
			if ( avatar.m_nTextPos < 0 )
			{
				m_ChatAvatars.Remove( i );
			}
		}
	}

	m_nLastTextStreamCount = nCount;
}

void CHudChat::OnTick( void )
{
	BaseClass::OnTick();

	UpdateAvatarPositions();

	if ( m_bCursorOverride && !GetMessageMode() )
	{
		ReleaseCursor();
	}

	LayoutChat();
	UpdateChatColors();
}

vgui::ScrollBar *CHudChat::GetScrollBar( void )
{
	CHudChatHistory *pHistory = GetChatHistory();
	if ( pHistory )
	{
		vgui::Panel *pChild = pHistory->FindChildByName( "ScrollBar" );
		if ( pChild )
			return dynamic_cast< vgui::ScrollBar * >( pChild );
	}

	return NULL;
}

void CHudChat::PaintScrollBar( float flAlpha, const Color &clrHighlight )
{
	vgui::ScrollBar *pScrollBar = GetScrollBar();
	if ( !pScrollBar || !pScrollBar->IsVisible() )
		return;

	int hx, hy;
	GetChatHistory()->GetPos( hx, hy );
	int sx, sy;
	pScrollBar->GetPos( sx, sy );
	int cx = pScrollBar->GetWide() / 2 + hx + sx;

	for ( int i = 0; i < 2; i++ )
	{
		vgui::Button *pButton = pScrollBar->GetButton( i );
		if ( !pButton || !pButton->IsVisible() )
			continue;

		int bx, by, bw, bt;
		pButton->GetBounds( bx, by, bw, bt );
		bx += hx + sx;
		by += hy + sy;

		if ( pButton->IsEnabled() && ( pButton->IsArmed() || pButton->IsDepressed() ) )
		{
			vgui::surface()->DrawSetColor( ScaleAlpha( s_clrChatButtonBg, flAlpha ) );
			vgui::surface()->DrawFilledRect( bx, by, bx + bw, by + bt );
			vgui::surface()->DrawSetColor( ScaleAlpha( clrHighlight, flAlpha ) );
		}
		else
		{
			vgui::surface()->DrawSetColor( ScaleAlpha( s_clrChatText, flAlpha ) );
		}

		int nSize = BmsUI_YRes( 4 ) + 1;
		int y = by + bt / 2 - nSize / 2;
		if ( i == 0 )
		{
			for ( int j = 0; j < nSize; j++ )
			{
				vgui::surface()->DrawFilledRect( cx - j, y + j, cx + j + 1, y + j + 1 );
			}
		}
		else
		{
			for ( int j = 0; j < nSize; j++ )
			{
				int w = nSize - 1 - j;
				vgui::surface()->DrawFilledRect( cx - w, y + j, cx + w + 1, y + j + 1 );
			}
		}
	}

	vgui::ScrollBarSlider *pSlider = pScrollBar->GetSlider();
	if ( pSlider )
	{
		int px, py;
		pSlider->GetPos( px, py );
		int y = hy + sy + py;

		int nTrackWide = BmsUI_YRes( 2 );
		vgui::surface()->DrawSetColor( ScaleAlpha( s_clrChatScrollTrack, flAlpha ) );
		int x = cx - nTrackWide / 2;
		vgui::surface()->DrawFilledRect( x, y, x + BmsUI_YRes( 2 ), y + pSlider->GetTall() );

		if ( pSlider->IsSliderVisible() )
		{
			int nMin, nMax;
			pSlider->GetNobPos( nMin, nMax );
			int nNobWide = BmsUI_YRes( 4 );
			x = cx - nNobWide / 2;
			vgui::surface()->DrawSetColor( ScaleAlpha( clrHighlight, flAlpha ) );
			vgui::surface()->DrawFilledRect( x, y + nMin, x + nNobWide, y + nMax );
		}
	}
}

CHudChat::CHudChat( const char *pElementName ) : BaseClass( pElementName )
{
	m_hScoreboardFont = 0;
	m_hBmsChatFont = 0;
	m_bCursorOverride = false;
	m_nLastTextStreamCount = 0;
	m_nDeveloperIcon = -1;
	m_mapAvatars.SetLessFunc( DefLessFunc( uint32 ) );
}

CHudChat::~CHudChat()
{
	FOR_EACH_MAP_FAST( m_mapAvatars, i )
	{
		delete m_mapAvatars[i];
	}
}

CAvatarImage *CHudChat::GetAvatarImage( uint32 nAccountID )
{
	int i = m_mapAvatars.Find( nAccountID );
	if ( i != m_mapAvatars.InvalidIndex() )
		return m_mapAvatars[i];

	if ( !steamapicontext || !steamapicontext->SteamUtils() )
		return NULL;

	CAvatarImage *pImage = new CAvatarImage();
	pImage->SetDrawFriend( false );
	pImage->SetAvatarSteamID( CSteamID( nAccountID, 1, steamapicontext->SteamUtils()->GetConnectedUniverse(), k_EAccountTypeIndividual ) );
	m_mapAvatars.Insert( nAccountID, pImage );
	return pImage;
}

void CHudChat::PrintChatLine( int iPlayerIndex, bool bDeveloper, const wchar_t *pwszName, const char *pszText )
{
	CHudChatHistory *pHistory = GetChatHistory();
	player_info_t pi;
	if ( !pHistory || !engine->GetPlayerInfo( iPlayerIndex, &pi ) || !pi.friendsID || !m_hBmsChatFont || !GetAvatarSize() )
	{
		ChatPrintf( iPlayerIndex, CHAT_FILTER_NONE, "%s", pszText );
		return;
	}

	UpdateAvatarPositions();

	int nStart = pHistory->GetTextStreamCount();
	pHistory->InsertIndentChange( GetAvatarSize() + BmsUI_YRes( 6 ) );
	ChatPrintf( iPlayerIndex, CHAT_FILTER_NONE, "%s", pszText );
	pHistory->InsertIndentChange( 0 );

	if ( pHistory->GetTextStreamCount() < nStart )
	{
		nStart -= pHistory->GetMaxCharCount() / 2;
	}

	UpdateAvatarPositions();

	if ( nStart < 0 || nStart + 1 >= pHistory->GetTextStreamCount() )
		return;

	uint32 nAccountID = pi.friendsID;
	int nTextPos = nStart + 1;
	int nIconPos = -1;
	if ( bDeveloper )
	{
		wchar_t wszLine[512];
		pHistory->GetText( nTextPos, wszLine, sizeof( wszLine ) );
		wchar_t *pName = wcsstr( wszLine, pwszName );
		if ( pName )
		{
			nIconPos = nTextPos + ( pName - wszLine ) + wcslen( pwszName );
		}
	}

	ChatAvatar_t avatar;
	avatar.m_nTextPos = nTextPos;
	avatar.m_nIconPos = nIconPos;
	avatar.m_nAccountID = nAccountID;
	m_ChatAvatars.AddToTail( avatar );

	if ( m_ChatAvatars.Count() > 256 )
	{
		m_ChatAvatars.Remove( 0 );
	}

	GetAvatarImage( nAccountID );
}

//-----------------------------------------------------------------------------
// Purpose: Reads in a player's Chat text from the server
//-----------------------------------------------------------------------------
void CHudChat::MsgFunc_SayText2( bf_read &msg )
{
	int client = msg.ReadByte();
	bool bWantsToChat = msg.ReadByte();

	wchar_t szBuf[6][256];
	char untranslated_msg_text[256];
	wchar_t *msg_text = ReadLocalizedString( msg, szBuf[0], sizeof( szBuf[0] ), false, untranslated_msg_text, sizeof( untranslated_msg_text ) );

	// keep reading strings and using C format strings for subsituting the strings into the localised text string
	ReadChatTextString ( msg, szBuf[1], sizeof( szBuf[1] ) );		// player name
	ReadChatTextString ( msg, szBuf[2], sizeof( szBuf[2] ) );		// chat text
	ReadLocalizedString( msg, szBuf[3], sizeof( szBuf[3] ), true );
	ReadLocalizedString( msg, szBuf[4], sizeof( szBuf[4] ), true );

	g_pVGuiLocalize->ConstructString( szBuf[5], sizeof( szBuf[5] ), msg_text, 4, szBuf[1], szBuf[2], szBuf[3], szBuf[4] );

	char ansiString[512];
	g_pVGuiLocalize->ConvertUnicodeToANSI( ConvertCRtoNL( szBuf[5] ), ansiString, sizeof( ansiString ) );

	const char *pszToken = untranslated_msg_text[0] == '#' ? &untranslated_msg_text[1] : untranslated_msg_text;
	if ( client && !V_strnicmp( pszToken, "BMS_Chat_", 9 ) )
	{
		if ( bWantsToChat )
		{
			Msg( "%s\n", RemoveColorMarkup( ansiString ) );
		}

		bool bDeveloper = false;
		if ( BmsUI_IsDeveloper( client ) && m_hBmsChatFont )
		{
			// leave room for the developer icon after the name
			int nSpaceWide = MAX( 1, vgui::surface()->GetCharacterWidth( m_hBmsChatFont, ' ' ) );
			int nIconWide = GetAvatarSize() + BmsUI_YRes( 4 ) * 2;

			wchar_t wszName[256];
			V_wcsncpy( wszName, szBuf[1], sizeof( wszName ) );
			for ( int x = 0; x < nIconWide; x += nSpaceWide )
			{
				V_wcsncat( wszName, L" ", ARRAYSIZE( wszName ) );
			}

			g_pVGuiLocalize->ConstructString( szBuf[5], sizeof( szBuf[5] ), msg_text, 4, wszName, szBuf[2], szBuf[3], szBuf[4] );
			g_pVGuiLocalize->ConvertUnicodeToANSI( ConvertCRtoNL( szBuf[5] ), ansiString, sizeof( ansiString ) );
			bDeveloper = true;
		}

		PrintChatLine( client, bDeveloper, szBuf[1], ansiString );
		return;
	}

	if ( bWantsToChat )
	{
		// print raw chat text
		ChatPrintf( client, CHAT_FILTER_NONE, "%s", ansiString );

		Msg( "%s\n", RemoveColorMarkup( ansiString ) );
	}
	else
	{
		// print raw chat text
		ChatPrintf( client, CHAT_FILTER_NONE, "%s", ansiString );
	}
}

void CHudChat::PaintAvatars( void )
{
	CHudChatHistory *pHistory = GetChatHistory();
	if ( !pHistory || !pHistory->IsVisible() || !m_ChatAvatars.Count() )
		return;

	UpdateAvatarPositions();

	int hx, hy;
	pHistory->GetPos( hx, hy );
	int nAvatarSize = GetAvatarSize();
	int nFontTall = vgui::surface()->GetFontTall( m_hBmsChatFont );
	int nIconOffset = nAvatarSize + BmsUI_YRes( 6 );
	int nHistoryTall = pHistory->GetTall();
	float flTime = vgui::system()->GetCurrentTime();

	for ( int i = 0; i < m_ChatAvatars.Count(); i++ )
	{
		ChatAvatar_t &avatar = m_ChatAvatars[i];

		int cx, cy;
		if ( !pHistory->GetTextStreamPosPixel( avatar.m_nTextPos, cx, cy ) || cy < 0 || cy + nFontTall > nHistoryTall )
			continue;

		float flFade = pHistory->GetTextStreamPosFade( avatar.m_nTextPos, flTime );
		if ( flFade <= 0.0f )
			continue;

		Color clr( 255, 255, 255, flFade * 255.0f );
		int y = hy + cy + ( nFontTall - nAvatarSize ) / 2;

		CAvatarImage *pImage = GetAvatarImage( avatar.m_nAccountID );
		if ( pImage )
		{
			pImage->SetAvatarSize( nAvatarSize, nAvatarSize );
			pImage->SetPos( hx + cx, y );
			pImage->SetColor( clr );
			pImage->Paint();
		}

		if ( avatar.m_nIconPos >= 0 && m_nDeveloperIcon != -1 )
		{
			int ix, iy;
			if ( pHistory->GetTextStreamPosPixel( avatar.m_nIconPos, ix, iy ) && iy == cy )
			{
				int x = hx + ix + nIconOffset + BmsUI_YRes( 4 );
				vgui::surface()->DrawSetTexture( m_nDeveloperIcon );
				vgui::surface()->DrawSetColor( clr );
				vgui::surface()->DrawTexturedRect( x, y, x + nAvatarSize, y + nAvatarSize );
			}
		}
	}
}

void CHudChat::PaintBackground( void )
{
	if ( BmsUI_IsFading() )
		return;

	Color clrBg = GetBgColor();
	float flAlpha = clamp( clrBg.a() * ( 1.0f / 127.0f ), 0.0f, 1.0f );
	if ( flAlpha > 0.0f )
	{
		Color clrTeam = GetLocalTeamColor();

		vgui::surface()->DrawSetColor( ScaleAlpha( g_clrBmsUIBackground, flAlpha ) );
		vgui::surface()->DrawFilledRect( 0, 0, GetWide(), GetTall() );

		if ( m_pChatInput->IsVisible() )
		{
			int nMargin = BmsUI_YRes( 5 );
			int x, y, w, t;
			m_pChatInput->GetBounds( x, y, w, t );
			int x0 = x - nMargin;
			int x1 = x + w + nMargin;
			int y1 = y + t + nMargin;

			vgui::surface()->DrawSetColor( ScaleAlpha( s_clrChatButtonBg, flAlpha ) );
			vgui::surface()->DrawFilledRect( x0, y - nMargin, x1, y1 );
			vgui::surface()->DrawSetColor( ScaleAlpha( clrTeam, flAlpha ) );
			vgui::surface()->DrawFilledRect( x0, y1 - BmsUI_YRes( 2 ), x1, y1 );
		}

		PaintScrollBar( flAlpha, clrTeam );

		if ( m_pFiltersButton && m_pFiltersButton->IsVisible() )
		{
			int x, y, w, t;
			m_pFiltersButton->GetBounds( x, y, w, t );

			bool bOpen = GetChatFilterPanel() && GetChatFilterPanel()->IsVisible();
			const Color &clrArrow = ( bOpen || m_pFiltersButton->IsArmed() || m_pFiltersButton->IsDepressed() ) ? clrTeam : s_clrChatText;
			int nSize = BmsUI_YRes( 4 );
			vgui::surface()->DrawSetColor( ScaleAlpha( clrArrow, flAlpha ) );

			int cx = x + w - BmsUI_YRes( 10 ) - nSize;
			int cy = y + t / 2 - ( nSize + 1 ) / 2;
			if ( bOpen )
			{
				for ( int j = 0; j <= nSize; j++ )
				{
					vgui::surface()->DrawFilledRect( cx - j, cy + j, cx + j + 1, cy + j + 1 );
				}
			}
			else
			{
				for ( int j = 0; j <= nSize; j++ )
				{
					int hw = nSize - j;
					vgui::surface()->DrawFilledRect( cx - hw, cy + j, cx + hw + 1, cy + j + 1 );
				}
			}
		}
	}

	PaintAvatars();
}
