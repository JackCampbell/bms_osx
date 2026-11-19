//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa multiplayer scoreboard
//
//=============================================================================//

#include "cbase.h"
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

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

enum
{
	TEAM_HECU = 2,
	TEAM_HEV,
};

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
	CBlackMesaScoreboardList( CBlackMesaScoreboardDialog *pDialog, const char *pName );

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
	CAvatarImage *GetAvatar( int iPlayerIndex, int x, int y, int size, float flAlpha );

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
	int				m_iTexFirst;
	int				m_iTexSecond;
	int				m_iTexThird;

	CUtlMap< CSteamID, CAvatarImage * > m_mapAvatars;
};

inline CBlackMesaScoreboardList::CBlackMesaScoreboardList( CBlackMesaScoreboardDialog *pDialog, const char *pName ) : Panel( pDialog, pName )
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

static int ScoreboardPlayerSortFunc( const ScoreboardPlayer_t *p1, const ScoreboardPlayer_t *p2 )
{
	if ( p1->m_iScore != p2->m_iScore )
		return p2->m_iScore - p1->m_iScore;
	if ( p1->m_iDeaths != p2->m_iDeaths )
		return p1->m_iDeaths - p2->m_iDeaths;
	return p1->m_iIndex - p2->m_iIndex;
}

//-----------------------------------------------------------------------------
// Purpose: 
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

	if ( bShow )
	{
		if ( BaseClass::IsVisible() )
			return;

		Reset();
		Update();
		ScrollToLocalPlayer();
		SetVisible( true );
		MoveToFront();
	}
	else
	{
		m_nCloseKey = BUTTON_CODE_INVALID;
		if ( BaseClass::IsVisible() )
		{
			BaseClass::SetVisible( false );
			SetMouseInputEnabled( false );
			SetKeyBoardInputEnabled( false );
		}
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
	int contentTall = m_iContentTall;
	int listTall = m_pPlayerList->GetTall();
	bool bVisible = IsVisible();
	if ( bVisible )
	{
		int maxScroll = contentTall - listTall;
		if ( maxScroll <= 0 )
			return false;

		m_iScrollOffset = clamp( m_iScrollOffset - BmsUI_YRes( 32 ) * delta * 3, 0, maxScroll );
	}
	return bVisible;
}

void CBlackMesaScoreboardDialog::GetColumns( int wide, ScoreboardColumns_t &cols )
{
	int x = BmsUI_YRes( 32 );
	int right = wide - BmsUI_YRes( 32 );
	cols.m_iVoice = right - BmsUI_YRes( 20 );
	cols.m_iPing = right - BmsUI_YRes( 40 );
	cols.m_iDeaths = cols.m_iPing - BmsUI_YRes( 100 );
	cols.m_iScore = cols.m_iDeaths - BmsUI_YRes( 100 );
	int nameEnd = cols.m_iScore - BmsUI_YRes( 100 ) + BmsUI_YRes( 20 );
	cols.m_iRank = x;
	cols.m_iNameEnd = nameEnd;
	bool bTeamplay = g_pGameRules && g_pGameRules->IsTeamplay();
	if ( !bTeamplay )
		x += BmsUI_YRes( 40 );
	cols.m_iAvatar = x;
	cols.m_iName = x + BmsUI_YRes( 38 ) + BmsUI_YRes( 14 );
}

void CBlackMesaScoreboardDialog::Paint()
{
	if ( !m_hRowFont )
		return;

	int wide = GetWide();
	int tall = GetTall();
	surface()->DrawSetColor( Color( 0, 0, 0, 200 ) );
	surface()->DrawFilledRect( 0, 0, wide, tall );
}

int CBlackMesaScoreboardDialog::GetHeaderTall()
{
	return BmsUI_YRes( 22 ) + surface()->GetFontTall( m_hTitleFont ) + BmsUI_YRes( 2 ) + surface()->GetFontTall( m_hSubtitleFont )
		+ BmsUI_YRes( 22 ) + surface()->GetFontTall( m_hLabelFont ) + BmsUI_YRes( 8 ) + 1;
}

int CBlackMesaScoreboardDialog::PaintSpectators( bool bPaint, int y, int wide, ScoreboardColumns_t &cols )
{
	return 0;
}

void CBlackMesaScoreboardDialog::PaintScrollBar()
{
	int listTall = m_pPlayerList->GetTall();
	if ( listTall >= m_iContentTall || listTall <= 0 )
		return;

	int barWide = BmsUI_YRes( 3 );
	int x = m_pPlayerList->GetWide() - BmsUI_YRes( 7 );
	int thumbTall = MAX( BmsUI_YRes( 32 ), listTall * listTall / m_iContentTall );
	int thumbY = ( listTall - thumbTall ) * m_iScrollOffset / ( m_iContentTall - listTall );
	int right = x + barWide;

	surface()->DrawSetColor( BmsUI_FadeColor( Color( 255, 255, 255, 25 ) ) );
	surface()->DrawFilledRect( x, 0, right, listTall );

	surface()->DrawSetColor( BmsUI_FadeColor( Color( 255, 255, 255, 110 ) ) );
	surface()->DrawFilledRect( x, thumbY, right, thumbY + thumbTall );
}

int CBlackMesaScoreboardDialog::PaintTeamHeader( bool bPaint, int iTeam, int y, int wide, ScoreboardColumns_t &cols )
{
	return 0;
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
		m_iTexFirst = LoadScoreboardTexture( "vgui/icons/icon_placement_first" );
		m_iTexSecond = LoadScoreboardTexture( "vgui/icons/icon_placement_second" );
		m_iTexThird = LoadScoreboardTexture( "vgui/icons/icon_placement_third" );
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
	m_iTexFirst = m_iTexSecond = m_iTexThird = -1;
	m_mapAvatars.SetLessFunc( DefLessFunc( CSteamID ) );

	SetProportional( true );
	SetKeyBoardInputEnabled( false );
	SetMouseInputEnabled( false );
	SetVisible( false );
	SetScheme( "ClientScheme" );

	m_pPlayerList = new CBlackMesaScoreboardList( this, "PlayerList" );

	BmsUI_RequestDeveloperGroup();

	ListenForGameEvent( "hltv_status" );
	ListenForGameEvent( "server_spawn" );
	ListenForGameEvent( "nextlevel" );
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
			bPlaying = ( iTeam == TEAM_HECU || iTeam == TEAM_HEV );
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
		player.m_iStatusIcon = -1;
		if ( pLocalPlayer && pLocalPlayer->IsPlayerDominated( i ) )
			player.m_iStatusIcon = m_iTexDominated;
		else if ( pLocalPlayer && pLocalPlayer->IsPlayerDominatingMe( i ) )
			player.m_iStatusIcon = m_iTexNemesis;

		char szName[32];
		UTIL_MakeSafeName( gr->GetPlayerName( i ), szName, sizeof( szName ) );
		g_pVGuiLocalize->ConvertANSIToUnicode( szName, player.m_wszName, sizeof( player.m_wszName ) );
	}

	if ( m_Players.Count() > 1 )
		m_Players.Sort( ScoreboardPlayerSortFunc );

	for ( int i = 0; i < m_Players.Count(); i++ )
	{
		if ( i > 0 && m_Players[i].m_iScore == m_Players[i - 1].m_iScore )
			m_Players[i].m_iRank = m_Players[i - 1].m_iRank;
		else
			m_Players[i].m_iRank = i + 1;
	}

	if ( g_pGameRules && g_pGameRules->IsTeamplay() )
	{
		int iLocalTeam = pLocalPlayer ? pLocalPlayer->GetTeamNumber() : 0;
		int iHEVScore = gr->GetTeamScore( TEAM_HEV );
		int iHECUScore = gr->GetTeamScore( TEAM_HECU );
		bool bHECUFirst = iHEVScore < iHECUScore || ( iLocalTeam == TEAM_HECU && iHEVScore == iHECUScore );
		if ( bHECUFirst )
		{
			m_iTeamOrder[0] = TEAM_HECU;
			m_iTeamOrder[1] = TEAM_HEV;
		}
		else
		{
			m_iTeamOrder[0] = TEAM_HEV;
			m_iTeamOrder[1] = TEAM_HECU;
		}
		m_iNumTeamSections = 2;
	}
}

CAvatarImage *CBlackMesaScoreboardDialog::GetAvatar( int iPlayerIndex, int x, int y, int size, float flAlpha )
{
	return NULL;
}

int CBlackMesaScoreboardDialog::PaintPlayerRow( bool bPaint, ScoreboardPlayer_t *pPlayer, int iRow, int y, int wide, ScoreboardColumns_t &cols )
{
	return 0;
}

int CBlackMesaScoreboardDialog::PaintRows( bool bPaint, int wide )
{
	if ( !m_hRowFont )
		return 0;

	ScoreboardColumns_t cols;
	GetColumns( wide, cols );

	int scroll, y;
	if ( bPaint )
	{
		scroll = m_iScrollOffset;
		y = BmsUI_YRes( 6 ) - scroll;
	}
	else
	{
		y = BmsUI_YRes( 6 );
		m_iLocalPlayerY = -1;
		scroll = 0;
	}

	if ( m_iNumTeamSections > 0 )
	{
		for ( int t = 0; t < m_iNumTeamSections; t++ )
		{
			int iTeam = m_iTeamOrder[t];
			if ( t > 0 )
				y += BmsUI_YRes( 18 );

			y += PaintTeamHeader( bPaint, iTeam, y, wide, cols ) + BmsUI_YRes( 4 );

			int iRow = 0;
			for ( int i = 0; i < m_Players.Count(); i++ )
			{
				if ( m_Players[i].m_iTeam != iTeam )
					continue;
				y += PaintPlayerRow( bPaint, &m_Players[i], iRow, y, wide, cols );
				iRow++;
			}
		}
	}
	else
	{
		for ( int i = 0; i < m_Players.Count(); i++ )
			y += PaintPlayerRow( bPaint, &m_Players[i], i, y, wide, cols );
	}

	y += PaintSpectators( bPaint, y, wide, cols ) + BmsUI_YRes( 6 );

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

	int listTall;
	if ( ScreenHeight() - y - BmsUI_YRes( 130 ) - headerTall - footerTall < BmsUI_YRes( 32 ) * 3 )
		listTall = BmsUI_YRes( 32 ) * 3;
	else
		listTall = ScreenHeight() - y - BmsUI_YRes( 130 ) - headerTall - footerTall;
	listTall = MIN( listTall, m_iContentTall );

	SetBounds( ( ScreenWidth() - wide ) / 2, y, wide, footerTall + headerTall + listTall );
	m_pPlayerList->SetBounds( 0, headerTall, wide, listTall );

	m_iScrollOffset = clamp( m_iScrollOffset, 0, MAX( m_iContentTall - listTall, 0 ) );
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

static_assert( sizeof( CBlackMesaScoreboardDialog ) == 0x550, "retail operator new size" );
