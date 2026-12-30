//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa multiplayer scoreboard. All of it is drawn in Paint(), so there is no .res file to edit:
//			fonts are the BmsScoreboard* entries of resource/clientscheme.res, colours are the s_clr* values
//			below, sizes are BmsUI_YRes() units (pixels at a screen height of 1080). Team rows and names use
//			the team colour from the game rules.
//
//=============================================================================//

#include "cbase.h"
#include "iclientmode.h"
#include "game/client/iviewport.h"
#include "GameEventListener.h"
#include "igameresources.h"
#include "voice_status.h"
#include "inputsystem/iinputsystem.h"
#include "vgui_avatarimage.h"
#include "vgui_controls/Panel.h"
#include "vgui_controls/EditablePanel.h"
#include "vgui/ISurface.h"
#include "vgui/IScheme.h"
#include "vgui/ILocalize.h"
#include "bm_mp_gamerules.h"
#include "hud_bms_player.h"
#include "bms_ui_helpers.h"
#include "clientmode_bmsnormal.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;


enum
{
	TEAM_HECU = 2,
	TEAM_HEV,
};

// Red, green, blue, alpha
static Color s_clrBackground( 0, 0, 0, 170 );			// 0xc82a14
static Color s_clrSeparator( 255, 255, 255, 40 );		// 0xc82a10
static Color s_clrRowShade( 0, 0, 0, 70 );				// 0xc82a0c
static Color s_clrHighlight( 253, 150, 1, 255 );		// 0xc82a08
static Color s_clrRowLocal( 255, 255, 255, 60 );		// 0xc82a04
static Color s_clrText( 255, 255, 255, 235 );			// 0xc82a00
static Color s_clrTextDim( 255, 255, 255, 150 );		// 0xc829fc
static Color s_clrTextFaint( 255, 255, 255, 100 );		// 0xc829f8
static Color s_clrDead( 255, 70, 50, 200 );			// 0xc829f4

class CBlackMesaScoreboardDialog;

struct ScoreboardPlayer_t
{
	int		m_iIndex;
	int		m_iTeam;
	int		m_iScore;
	int		m_iDeaths;
	int		m_iPing;
	int		m_iRank;
	bool	m_bFakePlayer;
	bool	m_bAlive;
	bool	m_bLocalPlayer;
	bool	m_bDeveloper;
	int		m_iStatusIcon;
	wchar_t	m_wszName[32];
};

struct ScoreboardColumns_t
{
	int		m_iRank;
	int		m_iAvatar;
	int		m_iName;
	int		m_iNameEnd;
	int		m_iScore;
	int		m_iDeaths;
	int		m_iPing;
	int		m_iVoice;
};

class CBlackMesaScoreboardList : public Panel
{
	DECLARE_CLASS_SIMPLE( CBlackMesaScoreboardList, Panel );
public:
	CBlackMesaScoreboardList( CBlackMesaScoreboardDialog *pDialog );

	virtual void Paint();

private:
	CBlackMesaScoreboardDialog *m_pDialog;
};

class CBlackMesaScoreboardDialog : public vgui::EditablePanel, public IViewPortPanel, public CGameEventListener
{
	DECLARE_CLASS_SIMPLE( CBlackMesaScoreboardDialog, vgui::EditablePanel );

public:
	CBlackMesaScoreboardDialog( IViewPort *pViewPort );
	~CBlackMesaScoreboardDialog();

	virtual const char *GetName( void ) { return PANEL_SCOREBOARD; }
	virtual void SetData( KeyValues *data ) {}
	virtual void Reset();
	virtual void Update();
	virtual bool NeedsUpdate( void );
	virtual bool HasInputElements( void ) { return true; }
	virtual void ShowPanel( bool bShow );

	vgui::VPANEL GetVPanel( void ) { return BaseClass::GetVPanel(); }
	virtual bool IsVisible() { return BaseClass::IsVisible(); }
	virtual void SetParent( vgui::VPANEL parent ) { BaseClass::SetParent( parent ); }

	virtual void FireGameEvent( IGameEvent *event );
	virtual GameActionSet_t GetPreferredActionSet() { return GAME_ACTION_SET_NONE; }

	bool OnMouseWheel( int delta );
	int PaintRows( bool bPaint, int wide );

protected:
	MESSAGE_FUNC_INT( OnPollHideCode, "PollHideCode", code );

	virtual void OnThink();
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void PerformLayout();
	virtual void Paint();

private:
	void UpdatePlayerInfo();
	void UpdateLayout();
	void ScrollToLocalPlayer();
	void GetColumns( int wide, ScoreboardColumns_t &cols );
	int GetHeaderTall();
	int PaintTeamHeader( bool bPaint, int iTeam, int y, int wide, ScoreboardColumns_t &cols );
	int PaintPlayerRow( bool bPaint, ScoreboardPlayer_t *pPlayer, int iRow, int y, int wide, ScoreboardColumns_t &cols );
	int PaintSpectators( bool bPaint, int y, int wide, ScoreboardColumns_t &cols );
	void PaintScrollBar();
	void DrawAvatar( int iPlayerIndex, int x, int y, int size, float flAlpha );

	CBlackMesaScoreboardList *m_pPlayerList;
	IViewPort		*m_pViewPort;
	ButtonCode_t	m_nCloseKey;
	float			m_fNextUpdateTime;
	int				m_HLTVSpectators;
	CUtlVector< ScoreboardPlayer_t > m_Players;
	CUtlVector< int > m_Spectators;
	int				m_iTeamOrder[2];
	int				m_iNumTeamSections;
	bool			m_bIntermission;
	int				m_iScrollOffset;
	int				m_iContentTall;
	int				m_iLocalPlayerY;
	wchar_t			m_wszServerName[128];
	wchar_t			m_wszMapName[64];

	vgui::HFont		m_hTitleFont;
	vgui::HFont		m_hTeamFont;
	vgui::HFont		m_hRowFont;
	vgui::HFont		m_hSmallFont;
	vgui::HFont		m_hLabelFont;
	vgui::HFont		m_hSubtitleFont;

	int				m_iTexLambda;
	int				m_iTexHECU;
	int				m_iTexDeveloper;
	int				m_iTexDominated;
	int				m_iTexNemesis;
	int				m_iTexVoice;
	int				m_iTexPlacement[3];

	CUtlMap< CSteamID, CAvatarImage * > m_mapAvatars;
};

inline CBlackMesaScoreboardList::CBlackMesaScoreboardList( CBlackMesaScoreboardDialog *pDialog ) : Panel( pDialog, "PlayerList" )
{
	m_pDialog = pDialog;
	SetPaintBackgroundEnabled( false );
	SetMouseInputEnabled( false );
	SetKeyBoardInputEnabled( false );
}

static int LoadScoreboardTexture( const char *pszTexture )
{
	int id = surface()->CreateNewTextureID();
	surface()->DrawSetTextureFile( id, pszTexture, true, false );
	return id;
}

static
#ifdef _MSC_VER
__declspec(noinline)
#endif
void DrawScoreboardIcon( int iTexture, const Color &clr, int x, int y, int size )
{
	if ( iTexture == -1 )
		return;

	surface()->DrawSetTexture( iTexture );
	surface()->DrawSetColor( BmsUI_FadeColor( clr ) );
	surface()->DrawTexturedRect( x, y, x + size, y + size );
}

static int ScoreboardPlayerSortFunc( const ScoreboardPlayer_t *p1, const ScoreboardPlayer_t *p2 )
{
	if ( p1->m_iScore != p2->m_iScore )
		return p2->m_iScore - p1->m_iScore;
	if ( p1->m_iDeaths != p2->m_iDeaths )
		return p1->m_iDeaths - p2->m_iDeaths;
	return p1->m_iIndex - p2->m_iIndex;
}

//-----------------------------------------------------------------------------
// Purpose: the key that opened the scoreboard. OnThink() closes the scoreboard once it is released.
//-----------------------------------------------------------------------------
void CBlackMesaScoreboardDialog::OnPollHideCode( int code )
{
	m_nCloseKey = (ButtonCode_t)code;
}

void CBlackMesaScoreboardDialog::Reset()
{
	m_Players.RemoveAll();
	m_Spectators.RemoveAll();
	m_iNumTeamSections = 0;
	m_iScrollOffset = 0;
	m_fNextUpdateTime = 0;
}

bool CBlackMesaScoreboardDialog::NeedsUpdate( void )
{
	return ( m_fNextUpdateTime < gpGlobals->curtime );
}

void CBlackMesaScoreboardDialog::FireGameEvent( IGameEvent *event )
{
	const char *type = event->GetName();

	if ( Q_strcmp( type, "hltv_status" ) == 0 )
	{
		// spectators = clients - proxies
		m_HLTVSpectators = event->GetInt( "clients" );
		m_HLTVSpectators -= event->GetInt( "proxies" );
	}
	else if ( Q_strcmp( type, "server_spawn" ) == 0 )
	{
		g_pVGuiLocalize->ConvertANSIToUnicode( event->GetString( "hostname" ), m_wszServerName, sizeof( m_wszServerName ) );
	}
	else if ( Q_strcmp( type, "nextlevel" ) == 0 )
	{
		g_pVGuiLocalize->ConvertANSIToUnicode( event->GetString( "mapname" ), m_wszMapName, sizeof( m_wszMapName ) );
	}

	if ( IsVisible() )
		Update();
}

void CBlackMesaScoreboardDialog::OnThink()
{
	BaseClass::OnThink();

	if ( m_nCloseKey != BUTTON_CODE_INVALID )
	{
		if ( !g_pInputSystem->IsButtonDown( m_nCloseKey ) )
		{
			m_nCloseKey = BUTTON_CODE_INVALID;
			gViewPortInterface->ShowPanel( PANEL_SCOREBOARD, false );
			GetClientVoiceMgr()->StopSquelchMode();
		}
	}
}

void CBlackMesaScoreboardDialog::ShowPanel( bool bShow )
{
	if ( !m_hRowFont )
		InvalidateLayout( true, true );

	if ( !bShow )
		m_nCloseKey = BUTTON_CODE_INVALID;

	if ( BaseClass::IsVisible() == bShow )
		return;

	if ( bShow )
	{
		Reset();
		Update();
		ScrollToLocalPlayer();
		SetVisible( true );
		MoveToFront();
	}
	else
	{
		BaseClass::SetVisible( false );
		SetMouseInputEnabled( false );
		SetKeyBoardInputEnabled( false );
	}
}

void CBlackMesaScoreboardDialog::ScrollToLocalPlayer()
{
	int listTall = m_pPlayerList->GetTall();
	m_iScrollOffset = 0;
	if ( m_iLocalPlayerY < 0 || m_iContentTall <= listTall )
		return;

	m_iScrollOffset = clamp( m_iLocalPlayerY - ( listTall - BmsUI_YRes( 32 ) ) / 2, 0, m_iContentTall - listTall );
}

bool CBlackMesaScoreboardDialog::OnMouseWheel( int delta )
{
	int maxScroll = m_iContentTall - m_pPlayerList->GetTall();
	if ( !IsVisible() || maxScroll <= 0 )
		return false;

	m_iScrollOffset = clamp( m_iScrollOffset - BmsUI_YRes( 32 ) * delta * 3, 0, maxScroll );
	return true;
}

void CBlackMesaScoreboardDialog::GetColumns( int wide, ScoreboardColumns_t &cols )
{
	int x = BmsUI_YRes( 32 );
	int right = wide - BmsUI_YRes( 32 );
	cols.m_iVoice = right - BmsUI_YRes( 20 );
	cols.m_iPing = right - BmsUI_YRes( 40 );
	cols.m_iDeaths = cols.m_iPing - BmsUI_YRes( 100 );
	cols.m_iScore = cols.m_iDeaths - BmsUI_YRes( 100 );
	// Columns are laid out from the right edge. Names get whatever is left over.
	int nameEnd = cols.m_iScore - BmsUI_YRes( 100 ) + BmsUI_YRes( 20 );
	cols.m_iRank = x;
	cols.m_iNameEnd = nameEnd;
	bool bTeamplay = g_pGameRules && g_pGameRules->IsTeamplay();
	if ( !bTeamplay )
		x += BmsUI_YRes( 40 );
	cols.m_iAvatar = x;
#ifdef _MSC_VER
	cols.m_iName = BmsUI_YRes( 38 ) + BmsUI_YRes( 14 ) + cols.m_iAvatar;
#else
	cols.m_iName = x + BmsUI_YRes( 38 ) + BmsUI_YRes( 14 );
#endif
}

static
#ifdef _MSC_VER
__declspec(noinline)
#endif
bool IsScoreboardTeamplay()
{
	return g_pGameRules && g_pGameRules->IsTeamplay();
}

static
#ifdef _MSC_VER
__declspec(noinline)
#endif
void DrawScoreboardTextRight( vgui::HFont font, int x, int y, const Color &clr, const wchar_t *pszText )
{
	Color clrText = BmsUI_IsFading() ? Color( clr.r(), clr.g(), clr.b(), clr.a() * 0.5f ) : clr;
	BmsUI_DrawText( font, x - BmsUI_GetTextWide( font, pszText ), y, clrText, pszText );
}

static inline Color FadeScoreboardColor( const Color &clr )
{
	return BmsUI_IsFading() ? Color( clr.r(), clr.g(), clr.b(), clr.a() * 0.5f ) : clr;
}

FORCEINLINE void DrawScoreboardHeaderText( vgui::HFont font, int x, int y, const Color &clr, const wchar_t *pszText, bool bRightAlign = false )
{
	if ( bRightAlign )
	{
		DrawScoreboardTextRight( font, x, y, clr, pszText );
		return;
	}
	BmsUI_DrawText( font, x, y, FadeScoreboardColor( clr ), pszText );
}

inline void DrawScoreboardText( vgui::HFont font, int x, int y, const Color &clr, const wchar_t *pszText, bool bRightAlign = false )
{
#ifdef _MSC_VER
	if ( bRightAlign )
		BmsUI_DrawText( font, x - BmsUI_GetTextWide( font, pszText ), y, BmsUI_FadeColor( clr ), pszText );
	else
		BmsUI_DrawText( font, x, y, BmsUI_FadeColor( clr ), pszText );
#else
	Color clrText = BmsUI_FadeColor( clr );
	if ( bRightAlign )
		x -= BmsUI_GetTextWide( font, pszText );
	BmsUI_DrawText( font, x, y, clrText, pszText );
#endif
}

static
#ifdef _MSC_VER
__declspec(noinline)
#endif
void DrawScoreboardNumberNoInline( vgui::HFont font, int x, int y, const Color &clr, int nValue )
{
	wchar_t szText[16];
	V_snwprintf( szText, ARRAYSIZE( szText ), L"%d", nValue );
	BmsUI_DrawText( font, x - BmsUI_GetTextWide( font, szText ), y, BmsUI_FadeColor( clr ), szText );
}

static
#ifdef _MSC_VER
__declspec(noinline)
#endif
void DrawScoreboardTextRightFade( vgui::HFont font, int x, int y, const Color &clr, const wchar_t *pszText )
{
	BmsUI_DrawText( font, x - BmsUI_GetTextWide( font, pszText ), y, BmsUI_FadeColor( clr ), pszText );
}

static
#ifdef _MSC_VER
__declspec(noinline)
#endif
void DrawScoreboardRect( const Color &clr, int x0, int y0, int x1, int y1 )
{
	surface()->DrawSetColor( BmsUI_FadeColor( clr ) );
	surface()->DrawFilledRect( x0, y0, x1, y1 );
}

static
#ifdef _MSC_VER
__declspec(noinline)
#endif
void FormatTeamPlayerCount( int nPlayers, wchar_t *pszOut, int nOutBytes )
{
	wchar_t szCount[16];
	V_snwprintf( szCount, ARRAYSIZE( szCount ), L"%d", nPlayers );

	const wchar_t *pszFormat = g_pVGuiLocalize->Find( nPlayers == 1 ? "#ScoreBoard_Player" : "#ScoreBoard_Players" );
	if ( !pszFormat )
	{
		V_wcsncpy( pszOut, szCount, nOutBytes );
		return;
	}

	wchar_t szPlayers[128];
	g_pVGuiLocalize->ConstructString( szPlayers, sizeof( szPlayers ), pszFormat, 2, L"", szCount );

	const wchar_t *p = szPlayers;
	while ( *p == L' ' || *p == L'-' || *p == 0x2013 || *p == 0x2014 )
		p++;
	V_wcsncpy( pszOut, p, nOutBytes );
}

static
#ifdef _MSC_VER
__declspec(noinline)
#endif
void ToUpperScoreboardText( wchar_t *pText )
{
	for ( wchar_t *p = pText; *p; p++ )
		*p = towupper( *p );
}

static inline void DrawScoreboardLine( int x0, int y0, int x1, int y1, const Color &clr )
{
	surface()->DrawSetColor( BmsUI_FadeColor( clr ) );
	surface()->DrawFilledRect( x0, y0, x1, y1 );
}

inline void DrawScoreboardNumber( vgui::HFont font, int x, int y, const Color &clr, int nValue, bool bRightAlign = true )
{
	wchar_t szText[16];
	V_snwprintf( szText, ARRAYSIZE( szText ), L"%d", nValue );
	DrawScoreboardText( font, x, y, clr, szText, bRightAlign );
}

#ifdef _MSC_VER
static inline void TruncateScoreboardText( vgui::HFont font, wchar_t *wszText, size_t nBufBytes, int maxWide )
{
	if ( BmsUI_GetTextWide( font, wszText ) <= maxWide )
		return;
	int nBufChars = nBufBytes / sizeof( wchar_t );
	int maxLen = nBufChars - 4;
	const wchar_t *pszEllipsis = L"...";
	int ellipsisWide = BmsUI_GetTextWide( font, pszEllipsis );
	int len = MIN( V_wcslen( wszText ), maxLen );
	wszText[len] = 0;
	while ( len > 0 && BmsUI_GetTextWide( font, wszText ) + ellipsisWide > maxWide )
		wszText[--len] = 0;
	V_wcsncat( wszText, pszEllipsis, nBufChars );
}
#else
static inline void TruncateScoreboardText( vgui::HFont font, wchar_t *wszText, int nBufChars, int maxWide )
{
	if ( BmsUI_GetTextWide( font, wszText ) <= maxWide )
		return;
	const wchar_t *pszEllipsis = L"...";
	int ellipsisWide = BmsUI_GetTextWide( font, pszEllipsis );
	int len = MIN( V_wcslen( wszText ), nBufChars - 4 );
	wszText[len] = 0;
	while ( len > 0 && BmsUI_GetTextWide( font, wszText ) + ellipsisWide > maxWide )
		wszText[--len] = 0;
	V_wcsncat( wszText, pszEllipsis, nBufChars );
}
#endif

struct ScoreboardLabel_t
{
	const char		*m_pszToken;
	const wchar_t	*m_pszDefault;
	int				m_x;
	bool			m_bRightAlign;
};

void CBlackMesaScoreboardDialog::Paint()
{
	if ( !m_hRowFont )
		return;

	int wide = GetWide();
	int tall = GetTall();
	int left = BmsUI_YRes( 32 );
	int right = wide - BmsUI_YRes( 32 );
	surface()->DrawSetColor( s_clrBackground );
	surface()->DrawFilledRect( 0, 0, wide, tall );

	int y = BmsUI_YRes( 22 );
	wchar_t szTitle[128];
	V_wcsncpy( szTitle, m_wszServerName, sizeof( szTitle ) );
	if ( !szTitle[0] && GetClientModeBlackMesaNormal() )
		V_wcsncpy( szTitle, GetClientModeBlackMesaNormal()->GetServerName(), sizeof( szTitle ) );

#ifdef _MSC_VER
	TruncateScoreboardText( m_hTitleFont, szTitle, sizeof( szTitle ), right - left );
	DrawScoreboardHeaderText( m_hTitleFont, left, y, s_clrHighlight, szTitle );

	int titleTall = surface()->GetFontTall( m_hTitleFont );
	int subtitleY = BmsUI_YRes( 2 ) + titleTall + y;

	wchar_t szSubtitle[256];
	szSubtitle[0] = 0;
	if ( g_pGameRules && !g_pGameRules->IsCoOp() )
	{
		bool bTeam = IsScoreboardTeamplay();
		const wchar_t *pszMode = g_pVGuiLocalize->Find( bTeam ? "#ScoreBoard_TeamDeathmatch" : "#ScoreBoard_Deathmatch" );
		const wchar_t *pszDefault = bTeam ? L"Team Deathmatch" : L"Deathmatch";
		V_wcsncpy( szSubtitle, pszMode ? pszMode : pszDefault, sizeof( szSubtitle ) );
	}
#else
	TruncateScoreboardText( m_hTitleFont, szTitle, ARRAYSIZE( szTitle ), right - left );
	DrawScoreboardHeaderText( m_hTitleFont, left, y, s_clrHighlight, szTitle );

	int subtitleY = y + surface()->GetFontTall( m_hTitleFont ) + BmsUI_YRes( 2 );

	wchar_t szSubtitle[256];
	szSubtitle[0] = 0;
	if ( g_pGameRules && !g_pGameRules->IsCoOp() )
	{
		const char *pszToken = "#ScoreBoard_Deathmatch";
		const wchar_t *pszDefault = L"Deathmatch";
		if ( g_pGameRules && g_pGameRules->IsTeamplay() )
		{
			pszToken = "#ScoreBoard_TeamDeathmatch";
			pszDefault = L"Team Deathmatch";
		}

		const wchar_t *pszMode = g_pVGuiLocalize->Find( pszToken );
		V_wcsncpy( szSubtitle, pszMode ? pszMode : pszDefault, sizeof( szSubtitle ) );
	}
#endif

	char szMap[96];
	// The map's file name, there is no display name
	V_FileBase( engine->GetLevelName(), szMap, sizeof( szMap ) );

	if ( szMap[0] )
	{
		wchar_t wszMap[96];
		g_pVGuiLocalize->ConvertANSIToUnicode( szMap, wszMap, sizeof( wszMap ) );
		if ( szSubtitle[0] )
			V_wcsncat( szSubtitle, L" / ", ARRAYSIZE( szSubtitle ) );
		V_wcsncat( szSubtitle, wszMap, ARRAYSIZE( szSubtitle ) );
	}

#ifdef _MSC_VER
	int subtitleRight = right;
	if ( m_wszMapName[0] )
	{
		const wchar_t *pszNextMap = L"Next map: ";
		int mapWide = BmsUI_GetTextWide( m_hSubtitleFont, m_wszMapName );
		int nextMapWide = mapWide + BmsUI_GetTextWide( m_hSubtitleFont, pszNextMap );
		DrawScoreboardTextRight( m_hSubtitleFont, right - mapWide, subtitleY, s_clrRowLocal, pszNextMap );
		DrawScoreboardTextRight( m_hSubtitleFont, right, subtitleY, s_clrHighlight, m_wszMapName );
		subtitleRight = right - nextMapWide - BmsUI_YRes( 32 );
	}

	TruncateScoreboardText( m_hSubtitleFont, szSubtitle, sizeof( szSubtitle ), subtitleRight - left );
#else
	int subtitleRight = right;
	if ( m_wszMapName[0] )
	{
		const wchar_t *pszNextMap = L"Next map: ";
		int mapWide = BmsUI_GetTextWide( m_hSubtitleFont, m_wszMapName );
		int nextMapWide = mapWide + BmsUI_GetTextWide( m_hSubtitleFont, pszNextMap );
		DrawScoreboardHeaderText( m_hSubtitleFont, right - mapWide, subtitleY, s_clrRowLocal, pszNextMap, true );
		DrawScoreboardHeaderText( m_hSubtitleFont, right, subtitleY, s_clrHighlight, m_wszMapName, true );
		subtitleRight = right - nextMapWide - BmsUI_YRes( 32 );
	}

	TruncateScoreboardText( m_hSubtitleFont, szSubtitle, ARRAYSIZE( szSubtitle ), subtitleRight - left );
#endif

	int x = left;
	for ( wchar_t *p = szSubtitle; *p; )
	{
		bool bSeparator = ( *p == L'/' );
		wchar_t *pEnd = p + 1;
		if ( !bSeparator )
		{
			while ( *pEnd && *pEnd != L'/' )
				pEnd++;
		}
		wchar_t szSegment[256];
		V_wcsncpy( szSegment, p, ( pEnd - p + 1 ) * sizeof( wchar_t ) );

		DrawScoreboardHeaderText( m_hSubtitleFont, x, subtitleY, bSeparator ? s_clrRowLocal : s_clrHighlight, szSegment );
		x += BmsUI_GetTextWide( m_hSubtitleFont, szSegment );
		p = pEnd;
	}

#ifdef _MSC_VER
	int subtitleTall = surface()->GetFontTall( m_hSubtitleFont );
	int labelY = ( BmsUI_YRes( 22 ) + subtitleTall ) + subtitleY;
#else
	int labelY = subtitleY + surface()->GetFontTall( m_hSubtitleFont ) + BmsUI_YRes( 22 );
#endif

	ScoreboardColumns_t cols;
	GetColumns( wide, cols );

	const ScoreboardLabel_t labels[] =
	{
		{ "#PlayerName", L"Name", cols.m_iName, false },
		{ "#PlayerScore", L"Score", cols.m_iScore, true },
		{ "#PlayerDeath", L"Deaths", cols.m_iDeaths, true },
		{ "#PlayerPing", L"Ping", cols.m_iPing, true },
	};

	for ( int i = 0; i < ARRAYSIZE( labels ); i++ )
	{
		wchar_t szLabel[64];
		const wchar_t *pszDefault = labels[i].m_pszDefault;
		const wchar_t *pszLabel = g_pVGuiLocalize->Find( labels[i].m_pszToken );
		V_wcsncpy( szLabel, pszLabel ? pszLabel : pszDefault, sizeof( szLabel ) );
		for ( wchar_t *p = szLabel; *p; p++ )
			*p = towupper( *p );

#ifdef _MSC_VER
		vgui::HFont hFont = m_hLabelFont;
		if ( labels[i].m_bRightAlign )
			BmsUI_DrawText( hFont, labels[i].m_x - BmsUI_GetTextWide( hFont, szLabel ), labelY, BmsUI_FadeColor( s_clrTextFaint ), szLabel );
		else
			BmsUI_DrawText( hFont, labels[i].m_x, labelY, BmsUI_FadeColor( s_clrTextFaint ), szLabel );
#else
		if ( labels[i].m_bRightAlign )
			DrawScoreboardText( m_hLabelFont, labels[i].m_x, labelY, s_clrTextFaint, szLabel, true );
		else
			DrawScoreboardText( m_hLabelFont, labels[i].m_x, labelY, s_clrTextFaint, szLabel );
#endif
	}

#ifdef _MSC_VER
	int labelTall = surface()->GetFontTall( m_hLabelFont );
	int lineY = ( BmsUI_YRes( 8 ) + labelTall ) + labelY;
	DrawScoreboardLine( BmsUI_YRes( 16 ), lineY, wide - BmsUI_YRes( 16 ), lineY + 1, s_clrSeparator );
#else
	int lineY = labelY + surface()->GetFontTall( m_hLabelFont ) + BmsUI_YRes( 8 );
	int lineRight = wide - BmsUI_YRes( 16 );
	int lineLeft = BmsUI_YRes( 16 );
	surface()->DrawSetColor( BmsUI_FadeColor( s_clrSeparator ) );
	surface()->DrawFilledRect( lineLeft, lineY, lineRight, lineY + 1 );
#endif
}

int CBlackMesaScoreboardDialog::GetHeaderTall()
{
#ifdef _MSC_VER
	int y = BmsUI_YRes( 22 );
	int titleTall = surface()->GetFontTall( m_hTitleFont );
	int subtitleY = BmsUI_YRes( 2 ) + titleTall + y;
	int subtitleTall = surface()->GetFontTall( m_hSubtitleFont );
	int labelY = BmsUI_YRes( 22 ) + subtitleTall + subtitleY;
	int labelTall = surface()->GetFontTall( m_hLabelFont );
	int lineY = BmsUI_YRes( 8 ) + labelTall + labelY;
	return lineY + 1;
#else
	return BmsUI_YRes( 22 ) + surface()->GetFontTall( m_hTitleFont ) + BmsUI_YRes( 2 ) + surface()->GetFontTall( m_hSubtitleFont )
		+ BmsUI_YRes( 22 ) + surface()->GetFontTall( m_hLabelFont ) + BmsUI_YRes( 8 ) + 1;
#endif
}

int CBlackMesaScoreboardDialog::PaintSpectators( bool bPaint, int y, int wide, ScoreboardColumns_t &cols )
{
	IGameResources *gr = GameResources();
#ifdef _MSC_VER
	int nHLTV = m_HLTVSpectators;
	if ( nHLTV < 0 )
		nHLTV = 0;
	int nSpectators = m_Spectators.Count() + nHLTV;
#else
	int nSpectators = Max( m_HLTVSpectators, 0 ) + m_Spectators.Count();
#endif
	if ( !gr || !nSpectators )
		return 0;

	int left = BmsUI_YRes( 32 );
	int right = wide - BmsUI_YRes( 32 );
#ifdef _MSC_VER
	vgui::HFont hSmallFont = m_hSmallFont;
	int smallTall = surface()->GetFontTall( hSmallFont );
	int lineTall = BmsUI_YRes( 4 ) + smallTall;
	int startY = y;
	y += BmsUI_YRes( 18 );
#else
	int lineTall = surface()->GetFontTall( m_hSmallFont ) + BmsUI_YRes( 4 );
	int labelY = y + BmsUI_YRes( 18 );
#endif

	wchar_t szLabel[64];
	const wchar_t *pszLabel = g_pVGuiLocalize->Find( "#Spectators" );
	V_wcsncpy( szLabel, pszLabel ? pszLabel : L"Spectators", sizeof( szLabel ) );
#ifdef _MSC_VER
	ToUpperScoreboardText( szLabel );
#else
	for ( wchar_t *p = szLabel; *p; p++ )
		*p = towupper( *p );
#endif

	wchar_t szCount[16];
	V_snwprintf( szCount, ARRAYSIZE( szCount ), L"  %d", nSpectators );
	V_wcsncat( szLabel, szCount, ARRAYSIZE( szLabel ) );

#ifdef _MSC_VER
	if ( bPaint )
		DrawScoreboardText( m_hLabelFont, left, y, s_clrTextFaint, szLabel );

	int labelTall = surface()->GetFontTall( m_hLabelFont );
	y += BmsUI_YRes( 4 ) + labelTall;
#else
	if ( bPaint )
		DrawScoreboardText( m_hLabelFont, left, labelY, s_clrTextFaint, szLabel );

	int nameY = labelY + ( surface()->GetFontTall( m_hLabelFont ) + BmsUI_YRes( 4 ) );
#endif
	const wchar_t *pszSeparator = L",  ";
	int separatorWide = BmsUI_GetTextWide( m_hSmallFont, pszSeparator );
	int x = left;
	for ( int i = 0; i < m_Spectators.Count(); i++ )
	{
		char szName[32];
		wchar_t wszName[36];
		UTIL_MakeSafeName( gr->GetPlayerName( m_Spectators[i] ), szName, sizeof( szName ) );
		g_pVGuiLocalize->ConvertANSIToUnicode( szName, wszName, sizeof( wszName ) );
#ifdef _MSC_VER
		TruncateScoreboardText( m_hSmallFont, wszName, sizeof( wszName ), right - left );
#else
		TruncateScoreboardText( m_hSmallFont, wszName, ARRAYSIZE( wszName ), right - left );
#endif

		int nameWide = BmsUI_GetTextWide( m_hSmallFont, wszName );
		bool bLast = ( i == m_Spectators.Count() - 1 );
		int itemWide = nameWide + ( bLast ? 0 : separatorWide );
		if ( x > left && x + itemWide > right )
		{
			x = left;
#ifdef _MSC_VER
			y += lineTall;
#else
			nameY += lineTall;
#endif
		}

#ifdef _MSC_VER
		if ( bPaint && y + lineTall >= 0 && y <= m_pPlayerList->GetTall() )
		{
			Color clr = gr->IsLocalPlayer( m_Spectators[i] ) ? s_clrHighlight : s_clrTextDim;
			DrawScoreboardText( m_hSmallFont, x, y, clr, wszName );
			if ( !bLast )
			{
				vgui::HFont hFont = m_hSmallFont;
				BmsUI_DrawText( hFont, x + nameWide, y, BmsUI_FadeColor( s_clrTextFaint ), pszSeparator );
			}
		}
#else
		if ( bPaint && nameY + lineTall >= 0 && nameY <= m_pPlayerList->GetTall() )
		{
			Color clr = gr->IsLocalPlayer( m_Spectators[i] ) ? s_clrHighlight : s_clrTextDim;
			DrawScoreboardText( m_hSmallFont, x, nameY, clr, wszName );
			if ( !bLast )
				DrawScoreboardText( m_hSmallFont, x + nameWide, nameY, s_clrTextFaint, pszSeparator );
		}
#endif

		x += itemWide;
	}

#ifdef _MSC_VER
	if ( m_Spectators.Count() > 0 )
		y += lineTall;

	return y - startY;
#else
	if ( m_Spectators.Count() > 0 )
		nameY += lineTall;

	return nameY - y;
#endif
}

void CBlackMesaScoreboardDialog::PaintScrollBar()
{
	int listTall = m_pPlayerList->GetTall();
#ifdef _MSC_VER
	if ( m_iContentTall <= listTall || listTall <= 0 )
		return;
#else
	if ( listTall >= m_iContentTall || listTall <= 0 )
		return;
#endif

	int barWide = BmsUI_YRes( 3 );
	int x = m_pPlayerList->GetWide() - BmsUI_YRes( 7 );
	int thumbTall = MAX( BmsUI_YRes( 32 ), listTall * listTall / m_iContentTall );
	int thumbY = ( listTall - thumbTall ) * m_iScrollOffset / ( m_iContentTall - listTall );

#ifdef _MSC_VER
	DrawScoreboardLine( x, 0, x + barWide, listTall, Color( 255, 255, 255, 25 ) );
	DrawScoreboardLine( x, thumbY, x + barWide, thumbY + thumbTall, Color( 255, 255, 255, 110 ) );
#else
	int right = x + barWide;

	{
		Color clrBg( 255, 255, 255, 25 );
		surface()->DrawSetColor( BmsUI_FadeColor( clrBg ) );
		surface()->DrawFilledRect( x, 0, right, listTall );
	}

	{
		int thumbBottom = thumbY + thumbTall;
		Color clrThumb( 255, 255, 255, 110 );
		surface()->DrawSetColor( BmsUI_FadeColor( clrThumb ) );
		surface()->DrawFilledRect( x, thumbY, right, thumbBottom );
	}
#endif
}

int CBlackMesaScoreboardDialog::PaintTeamHeader( bool bPaint, int iTeam, int y, int wide, ScoreboardColumns_t &cols )
{
	int headerTall = BmsUI_YRes( 54 );
	if ( !bPaint || y + headerTall < 0 || y > m_pPlayerList->GetTall() )
		return headerTall;

	IGameResources *gr = GameResources();
	Color clrTeam = BmsUI_GetTeamColor( iTeam, s_clrHighlight );
	int lineTall = BmsUI_YRes( 2 );
	int contentTall = headerTall - lineTall;

	int logoSize = BmsUI_YRes( 38 );
	DrawScoreboardIcon( iTeam == TEAM_HEV ? m_iTexLambda : m_iTexHECU, Color( 255, 255, 255, 255 ), cols.m_iAvatar, y + ( contentTall - logoSize ) / 2, logoSize );

	wchar_t szTeamName[64];
#ifdef _MSC_VER
	const wchar_t *pszTeamName = g_pVGuiLocalize->Find( iTeam == TEAM_HEV ? "#BMS_Team_HEV" : "#BMS_Team_HGrunt" );
	const wchar_t *pszDefault = ( iTeam == TEAM_HEV ) ? L"Scientists" : L"Marines";
#else
	const char *pszToken;
	const wchar_t *pszDefault;
	if ( iTeam == TEAM_HEV )
	{
		pszToken = "#BMS_Team_HEV";
		pszDefault = L"Scientists";
	}
	else
	{
		pszToken = "#BMS_Team_HGrunt";
		pszDefault = L"Marines";
	}
	const wchar_t *pszTeamName = g_pVGuiLocalize->Find( pszToken );
#endif
	V_wcsncpy( szTeamName, pszTeamName ? pszTeamName : pszDefault, sizeof( szTeamName ) );

	int nPlayers = 0;
	int nDeaths = 0;
	for ( int i = 0; i < m_Players.Count(); i++ )
	{
		if ( m_Players[i].m_iTeam != iTeam )
			continue;
		nPlayers++;
		nDeaths += m_Players[i].m_iDeaths;
	}

	int textY = y + ( contentTall - surface()->GetFontTall( m_hTeamFont ) ) / 2;
	DrawScoreboardText( m_hTeamFont, cols.m_iName, textY, clrTeam, szTeamName );

	wchar_t szSubtitle[64];
	FormatTeamPlayerCount( nPlayers, szSubtitle, sizeof( szSubtitle ) );

	int subtitleX = cols.m_iName + BmsUI_GetTextWide( m_hTeamFont, szTeamName ) + BmsUI_YRes( 12 );
#ifdef _MSC_VER
	int teamFontTall = surface()->GetFontTall( m_hTeamFont );
	int smallFontTall = surface()->GetFontTall( m_hSmallFont );
	int subtitleY = textY + teamFontTall - smallFontTall - BmsUI_YRes( 2 );
#else
	int subtitleY = textY + surface()->GetFontTall( m_hTeamFont ) - surface()->GetFontTall( m_hSmallFont ) - BmsUI_YRes( 2 );
#endif
	DrawScoreboardText( m_hSmallFont, subtitleX, subtitleY, s_clrTextDim, szSubtitle );

	DrawScoreboardNumber( m_hTeamFont, cols.m_iScore, textY, clrTeam, gr ? gr->GetTeamScore( iTeam ) : 0 );
	DrawScoreboardNumber( m_hTeamFont, cols.m_iDeaths, textY, Color( clrTeam.r(), clrTeam.g(), clrTeam.b(), clrTeam.a() * 0.55f ), nDeaths );

	int lineY = y + contentTall;
#ifdef _MSC_VER
	DrawScoreboardLine( BmsUI_YRes( 16 ), lineY, wide - BmsUI_YRes( 16 ), lineY + lineTall, Color( clrTeam.r(), clrTeam.g(), clrTeam.b(), 200 ) );
#else
	int lineBottom = lineY + lineTall;
	int right = wide - BmsUI_YRes( 16 );
	int left = BmsUI_YRes( 16 );
	{
		Color clrLine( clrTeam.r(), clrTeam.g(), clrTeam.b(), 200 );
		surface()->DrawSetColor( BmsUI_FadeColor( clrLine ) );
		surface()->DrawFilledRect( left, lineY, right, lineBottom );
	}
#endif

	return headerTall;
}

void CBlackMesaScoreboardDialog::ApplySchemeSettings( vgui::IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	SetPaintBackgroundEnabled( false );
	SetBgColor( Color( 0, 0, 0, 0 ) );

	m_hTitleFont = pScheme->GetFont( "BmsScoreboardTitle", true );
	m_hTeamFont = pScheme->GetFont( "BmsScoreboardTeam", true );
	m_hRowFont = pScheme->GetFont( "BmsScoreboardRow", true );
	m_hSmallFont = pScheme->GetFont( "BmsScoreboardSmall", true );
	m_hLabelFont = pScheme->GetFont( "BmsScoreboardLabel", true );
	m_hSubtitleFont = pScheme->GetFont( "BmsScoreboardSubtitle", true );

	if ( m_iTexLambda == -1 )
	{
		m_iTexLambda = LoadScoreboardTexture( "vgui/multiplayer/lambda_logo" );
		m_iTexHECU = LoadScoreboardTexture( "vgui/multiplayer/hecu_logo" );
		m_iTexDeveloper = LoadScoreboardTexture( "vgui/icons/icon_developer" );
		m_iTexDominated = LoadScoreboardTexture( "vgui/icons/icon_dominated" );
		m_iTexNemesis = LoadScoreboardTexture( "vgui/icons/icon_nemesis" );
		m_iTexVoice = LoadScoreboardTexture( "vgui/icons/icon_voice_chat" );
		m_iTexPlacement[0] = LoadScoreboardTexture( "vgui/icons/icon_placement_first" );
		m_iTexPlacement[1] = LoadScoreboardTexture( "vgui/icons/icon_placement_second" );
		m_iTexPlacement[2] = LoadScoreboardTexture( "vgui/icons/icon_placement_third" );
	}

	for ( int i = 0; i < m_mapAvatars.MaxElement(); i++ )
	{
		if ( m_mapAvatars.IsValidIndex( i ) )
			delete m_mapAvatars[i];
	}
	m_mapAvatars.RemoveAll();
}

CBlackMesaScoreboardDialog::~CBlackMesaScoreboardDialog()
{
	for ( int i = 0; i < m_mapAvatars.MaxElement(); i++ )
	{
		if ( m_mapAvatars.IsValidIndex( i ) )
			delete m_mapAvatars[i];
	}
	m_mapAvatars.RemoveAll();
}

CBlackMesaScoreboardDialog::CBlackMesaScoreboardDialog( IViewPort *pViewPort ) : EditablePanel( NULL, PANEL_SCOREBOARD )
{
	m_pViewPort = pViewPort;
	m_nCloseKey = BUTTON_CODE_INVALID;
	m_fNextUpdateTime = 0;
	m_HLTVSpectators = 0;
	m_iTeamOrder[0] = TEAM_HEV;
	m_iTeamOrder[1] = TEAM_HECU;
	m_iNumTeamSections = 0;
	m_bIntermission = false;
	m_iScrollOffset = 0;
	m_iContentTall = 0;
	m_iLocalPlayerY = -1;
	m_wszServerName[0] = 0;
	m_wszMapName[0] = 0;
	m_hTitleFont = 0;
	m_hTeamFont = 0;
	m_hRowFont = 0;
	m_hSmallFont = 0;
	m_hLabelFont = 0;
	m_hSubtitleFont = 0;
	m_iTexLambda = -1;
	m_iTexHECU = -1;
	m_iTexDeveloper = -1;
	m_iTexDominated = -1;
	m_iTexNemesis = -1;
	m_iTexVoice = -1;
	m_iTexPlacement[0] = m_iTexPlacement[1] = m_iTexPlacement[2] = -1;
	m_mapAvatars.SetLessFunc( DefLessFunc( CSteamID ) );

	SetProportional( true );
	SetKeyBoardInputEnabled( false );
	SetMouseInputEnabled( false );
	SetVisible( false );
	SetScheme( "ClientScheme" );

	m_pPlayerList = new CBlackMesaScoreboardList( this );

	BmsUI_RequestDeveloperGroup();

	ListenForGameEvent( "hltv_status" );
	ListenForGameEvent( "server_spawn" );
	ListenForGameEvent( "nextlevel" );
}

static inline void AssignPlayerRanks( CUtlVector< ScoreboardPlayer_t > &players )
{
	for ( int i = 0; i < players.Count(); i++ )
	{
		players[i].m_iRank = ( i > 0 && players[i].m_iScore == players[i - 1].m_iScore ) ? players[i - 1].m_iRank : ( i + 1 );
	}
}

void CBlackMesaScoreboardDialog::UpdatePlayerInfo()
{
	m_Players.RemoveAll();
	m_Spectators.RemoveAll();
	m_iNumTeamSections = 0;

	IGameResources *gr = GameResources();
	if ( !gr )
		return;

	CBM_MP_GameRules *pRules = NULL;
	if ( g_pGameRules && g_pGameRules->IsMultiplayer() )
		pRules = dynamic_cast< CBM_MP_GameRules * >( g_pGameRules );
	m_bIntermission = pRules && pRules->GetCurrentState() == BM_MP_STATE_INTERMISSION;

	C_BlackMesaPlayer *pLocalPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();

	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		if ( !gr->IsConnected( i ) )
			continue;

		int iTeam = gr->GetTeam( i );
		bool bPlaying;
		if ( g_pGameRules && g_pGameRules->IsTeamplay() )
			bPlaying = ( iTeam == TEAM_HEV || iTeam == TEAM_HECU );
		else
			bPlaying = ( iTeam != TEAM_SPECTATOR );

		if ( !bPlaying )
		{
			m_Spectators.AddToTail( i );
			continue;
		}

		ScoreboardPlayer_t &player = m_Players[ m_Players.AddToTail() ];
		player.m_iIndex = i;
		player.m_iTeam = gr->GetTeam( i );
		player.m_iScore = gr->GetPlayerScore( i );
		player.m_iDeaths = gr->GetDeaths( i );
		player.m_iPing = gr->GetPing( i );
		player.m_iRank = 1;
		player.m_bFakePlayer = gr->IsFakePlayer( i );
		player.m_bAlive = gr->IsAlive( i );
		player.m_bLocalPlayer = gr->IsLocalPlayer( i );
		player.m_bDeveloper = BmsUI_IsDeveloper( i );
		// Dominated: the local player dominates this one. Nemesis: this one dominates the local player.
		player.m_iStatusIcon = -1;
		if ( pLocalPlayer && pLocalPlayer->IsPlayerDominated( i ) )
			player.m_iStatusIcon = m_iTexDominated;
		else if ( pLocalPlayer && pLocalPlayer->IsPlayerDominatingMe( i ) )
			player.m_iStatusIcon = m_iTexNemesis;

		char szName[32];
		UTIL_MakeSafeName( gr->GetPlayerName( i ), szName, sizeof( szName ) );
		g_pVGuiLocalize->ConvertANSIToUnicode( szName, player.m_wszName, sizeof( player.m_wszName ) );
	}

	m_Players.Sort( ScoreboardPlayerSortFunc );
#ifdef _MSC_VER
	for ( int i = 0; i < m_Players.Count(); i++ )
	{
		m_Players[i].m_iRank = ( i > 0 && m_Players[i].m_iScore == m_Players[i - 1].m_iScore ) ? m_Players[i - 1].m_iRank : ( i + 1 );
	}
#else
	AssignPlayerRanks( m_Players );
#endif

	if ( g_pGameRules && g_pGameRules->IsTeamplay() )
	{
		int iLocalTeam = pLocalPlayer ? pLocalPlayer->GetTeamNumber() : 0;
		int iHEVScore = gr->GetTeamScore( TEAM_HEV );
		int iHECUScore = gr->GetTeamScore( TEAM_HECU );
		// The leading team is on top. On a draw a marine sees the marines first, everyone else the scientists.
		bool bHECUFirst = ( iHECUScore > iHEVScore ) || ( iHECUScore == iHEVScore && iLocalTeam == TEAM_HECU );
		m_iTeamOrder[0] = bHECUFirst ? TEAM_HECU : TEAM_HEV;
		m_iTeamOrder[1] = bHECUFirst ? TEAM_HEV : TEAM_HECU;
		m_iNumTeamSections = 2;
	}
}

void CBlackMesaScoreboardDialog::DrawAvatar( int iPlayerIndex, int x, int y, int size, float flAlpha )
{
	if ( !steamapicontext )
		return;
	if ( !steamapicontext->SteamUtils() )
		return;

	player_info_t pi;
	if ( !engine->GetPlayerInfo( iPlayerIndex, &pi ) || !pi.friendsID )
		return;

	CSteamID steamID( pi.friendsID, 1, steamapicontext->SteamUtils()->GetConnectedUniverse(), k_EAccountTypeIndividual );

	CAvatarImage *pImage;
	unsigned short idx = m_mapAvatars.Find( steamID );
	if ( idx != m_mapAvatars.InvalidIndex() )
	{
		pImage = m_mapAvatars[idx];
	}
	else
	{
		pImage = new CAvatarImage();
		pImage->SetDrawFriend( false );
		pImage->SetAvatarSteamID( steamID, size > 40 ? k_EAvatarSize64x64 : k_EAvatarSize32x32 );
		m_mapAvatars.Insert( steamID, pImage );
	}

	if ( !pImage )
		return;

	// Avatars are left out of the HUD glow
	if ( BmsUI_IsFading() )
		return;

	pImage->SetAvatarSize( size, size );
	pImage->SetPos( x, y );
	pImage->Paint();

	if ( pImage->IsValid() && flAlpha < 1.0f )
	{
		surface()->DrawSetColor( Color( 0, 0, 0, ( 1.0f - flAlpha ) * 255.0f ) );
		surface()->DrawFilledRect( x, y, x + size, y + size );
	}
}

int CBlackMesaScoreboardDialog::PaintPlayerRow( bool bPaint, ScoreboardPlayer_t *pPlayer, int iRow, int y, int wide, ScoreboardColumns_t &cols )
{
	int rowTall = BmsUI_YRes( 32 );
	if ( !bPaint )
	{
		if ( pPlayer->m_bLocalPlayer )
			m_iLocalPlayerY = y;
		return rowTall;
	}

	if ( y + rowTall < 0 || y > m_pPlayerList->GetTall() )
		return rowTall;

	bool bTeams = m_iNumTeamSections > 0;
	Color clrTeam = bTeams ? BmsUI_GetTeamColor( pPlayer->m_iTeam, s_clrHighlight ) : s_clrHighlight;

	int left = BmsUI_YRes( 16 );
	int right = wide - BmsUI_YRes( 16 );
	if ( pPlayer->m_bLocalPlayer )
	{
		Color clrRow( clrTeam.r(), clrTeam.g(), clrTeam.b(), 45 );
		DrawScoreboardRect( clrRow, left, y, right, y + rowTall );
	}
	else if ( iRow % 2 == 1 && !BmsUI_IsFading() )
	{
		DrawScoreboardRect( s_clrRowShade, left, y, right, y + rowTall );
	}

	// Dead players are drawn at half strength
	float flAlpha = ( pPlayer->m_bAlive || m_bIntermission ) ? 1.0f : 0.5f;
	int textY = y + ( rowTall - surface()->GetFontTall( m_hRowFont ) ) / 2;

	if ( !bTeams )
	{
		int rankSize = BmsUI_YRes( 24 );
		int rankRight = cols.m_iAvatar - BmsUI_YRes( 12 );
		// The medals only appear once the match is over, and never in team games
		if ( m_bIntermission && (unsigned)pPlayer->m_iRank <= 3 )
		{
			DrawScoreboardIcon( m_iTexPlacement[pPlayer->m_iRank - 1], Color( 255, 255, 255, 255 ), rankRight - rankSize, y + ( rowTall - rankSize ) / 2, rankSize );
		}
		else
		{
			DrawScoreboardNumberNoInline( m_hRowFont, rankRight, textY, ( pPlayer->m_iRank == 1 ) ? s_clrHighlight : s_clrTextFaint, pPlayer->m_iRank );
		}
	}

	int avatarSize = BmsUI_YRes( 24 );
	int avatarX = cols.m_iAvatar + ( BmsUI_YRes( 38 ) - avatarSize ) / 2;
	int avatarY = y + ( rowTall - avatarSize ) / 2;
	DrawAvatar( pPlayer->m_iIndex, avatarX, avatarY, avatarSize, flAlpha );

	int iconSize = BmsUI_YRes( 20 );
	int iconGap = BmsUI_YRes( 6 );
#ifdef _MSC_VER
	int nIcons = ( pPlayer->m_iStatusIcon != -1 ? 1 : 0 ) + ( pPlayer->m_bDeveloper ? 1 : 0 );
	int iconSpace = nIcons * ( iconSize + iconGap );
#else
	int iconStride = iconSize + iconGap;
	int nIcons = pPlayer->m_bDeveloper + ( pPlayer->m_iStatusIcon != -1 );
	int iconSpace = nIcons * iconStride;
#endif

	wchar_t szName[36];
	V_wcsncpy( szName, pPlayer->m_wszName, sizeof( szName ) );
	int maxWide = ( cols.m_iNameEnd - cols.m_iName ) - iconSpace;
#ifdef _MSC_VER
	TruncateScoreboardText( m_hRowFont, szName, sizeof( szName ), maxWide );
#else
	TruncateScoreboardText( m_hRowFont, szName, ARRAYSIZE( szName ), maxWide );
#endif

	Color clrName = bTeams ? clrTeam : s_clrText;
	if ( pPlayer->m_bLocalPlayer && !bTeams )
		clrName = s_clrHighlight;
	DrawScoreboardText( m_hRowFont, cols.m_iName, textY, Color( clrName.r(), clrName.g(), clrName.b(), clrName.a() * flAlpha ), szName );

	int iconX = cols.m_iName + BmsUI_GetTextWide( m_hRowFont, szName ) + iconGap;
	int iconY = y + ( rowTall - iconSize ) / 2;
	if ( pPlayer->m_bDeveloper )
	{
		DrawScoreboardIcon( m_iTexDeveloper, Color( 255, 255, 255, 255 ), iconX, iconY, iconSize );
		iconX += iconSize + iconGap;
	}
	if ( pPlayer->m_iStatusIcon != -1 )
		DrawScoreboardIcon( pPlayer->m_iStatusIcon, Color( 255, 255, 255, 255 ), iconX, iconY, iconSize );

	DrawScoreboardNumberNoInline( m_hRowFont, cols.m_iScore, textY, s_clrText, pPlayer->m_iScore );
	DrawScoreboardNumberNoInline( m_hRowFont, cols.m_iDeaths, textY, s_clrTextDim, pPlayer->m_iDeaths );

	if ( pPlayer->m_bFakePlayer )
	{
		DrawScoreboardTextRightFade( m_hRowFont, cols.m_iPing, textY, s_clrTextFaint, L"BOT" );
	}
	else
	{
		DrawScoreboardNumberNoInline( m_hRowFont, cols.m_iPing, textY, s_clrTextDim, pPlayer->m_iPing );
	}

	CVoiceStatus *pVoiceMgr = GetClientVoiceMgr();
	if ( pVoiceMgr && !pPlayer->m_bFakePlayer )
	{
		int voiceSize = BmsUI_YRes( 20 );
		int voiceY = y + ( rowTall - voiceSize ) / 2;
		if ( !pPlayer->m_bLocalPlayer && pVoiceMgr->IsPlayerBlocked( pPlayer->m_iIndex ) )
			DrawScoreboardIcon( m_iTexVoice, s_clrDead, cols.m_iVoice, voiceY, voiceSize );
		else if ( pPlayer->m_bLocalPlayer ? pVoiceMgr->IsLocalPlayerSpeaking() : pVoiceMgr->IsPlayerSpeaking( pPlayer->m_iIndex ) )
			DrawScoreboardIcon( m_iTexVoice, s_clrText, cols.m_iVoice, voiceY, voiceSize );
	}

	return rowTall;
}

int CBlackMesaScoreboardDialog::PaintRows( bool bPaint, int wide )
{
	if ( !m_hRowFont )
		return 0;

	ScoreboardColumns_t cols;
	GetColumns( wide, cols );

	int scroll = bPaint ? m_iScrollOffset : 0;
	int y = BmsUI_YRes( 6 ) - scroll;
	// bPaint false only measures: it finds the content height and the local player's row for scrolling
	if ( !bPaint )
		m_iLocalPlayerY = -1;

	if ( m_iNumTeamSections > 0 )
	{
		for ( int t = 0; t < m_iNumTeamSections; t++ )
		{
			int iTeam = m_iTeamOrder[t];
			if ( t > 0 )
				y += BmsUI_YRes( 18 );

			y += PaintTeamHeader( bPaint, iTeam, y, wide, cols );
			y += BmsUI_YRes( 4 );

			int iRow = 0;
			for ( int i = 0; i < m_Players.Count(); i++ )
			{
				if ( m_Players[i].m_iTeam != iTeam )
					continue;
				y += PaintPlayerRow( bPaint, &m_Players[i], iRow++, y, wide, cols );
			}
		}
	}
	else
	{
		for ( int i = 0; i < m_Players.Count(); i++ )
			y += PaintPlayerRow( bPaint, &m_Players[i], i, y, wide, cols );
	}

	y += PaintSpectators( bPaint, y, wide, cols );
	y += BmsUI_YRes( 6 );

	if ( bPaint )
		PaintScrollBar();

	return scroll + y;
}

void CBlackMesaScoreboardDialog::UpdateLayout()
{
	if ( !m_hRowFont )
		return;

	int wide;
	if ( BmsUI_YRes( 1000 ) < ScreenWidth() - BmsUI_YRes( 30 ) * 2 )
		wide = BmsUI_YRes( 1000 );
	else
		wide = ScreenWidth() - BmsUI_YRes( 30 ) * 2;

	int y = BmsUI_YRes( 130 );
	int headerTall = GetHeaderTall();
	int footerTall = BmsUI_YRes( 16 );
	m_iContentTall = PaintRows( false, wide );

	int listTall = MAX( BmsUI_YRes( 32 ) * 3, ScreenHeight() - y - BmsUI_YRes( 130 ) - headerTall - footerTall );
	listTall = MIN( m_iContentTall, listTall );

	SetBounds( ( ScreenWidth() - wide ) / 2, y, wide, headerTall + listTall + footerTall );
	m_pPlayerList->SetBounds( 0, headerTall, wide, listTall );

	m_iScrollOffset = clamp( m_iScrollOffset, 0, MAX( 0, m_iContentTall - listTall ) );
}

void CBlackMesaScoreboardDialog::PerformLayout()
{
	BaseClass::PerformLayout();
	UpdateLayout();
}

void CBlackMesaScoreboardDialog::Update()
{
	UpdatePlayerInfo();
	UpdateLayout();
	m_fNextUpdateTime = gpGlobals->curtime + 0.5f;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CBlackMesaScoreboardList::Paint()
{
	m_pDialog->PaintRows( true, GetWide() );
}

#if defined( LINUX ) && !defined( PLATFORM_64BITS )
static_assert( sizeof( CBlackMesaScoreboardDialog ) == 0x550, "retail operator new size" );
#endif


#ifdef PLATFORM_64BITS
// hl2_clientmode.cpp only sees a partial declaration, whose size holds with 32-bit pointers.
IViewPortPanel *CreateBlackMesaScoreboard( IViewPort *pViewPort )
{
	return new CBlackMesaScoreboardDialog( pViewPort );
}
#endif
