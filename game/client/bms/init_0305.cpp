//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: multiplayer match HUD: round timer, team / player scores with frag-limit bars and
//			placement icons, match state text, and the co-op survival wave status. Sizes are
//			fixed in the code below. In the CHudMultiplayer block of scripts/hudlayout.res BodyFont is the
//			font of the state text, HeaderFont and TextYOffset are only used in co-op.
//
//=============================================================================//

#include "cbase.h"
#include "hud.h"
#include "hudelement.h"
#include "hud_macros.h"
#include "iclientmode.h"
#include "c_bms_player.h"
#include "c_team.h"
#include "c_recipientfilter.h"
#include "igameresources.h"
#include "bm_mp_teamplay_gamerules.h"
#include "coop/c_director_resource.h"
#include "bms_ui_draw.h"
#include "vgui_controls/Controls.h"
#include "vgui_controls/Panel.h"
#include "vgui/ISurface.h"
#include "vgui/IScheme.h"
#include "vgui/ILocalize.h"
#include "mathlib/vector4d.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

enum
{
	TEAM_HECU = 2,
	TEAM_HEV,
};

static Color s_clrLowTime( 192, 28, 0, 140 );
static Color s_clrLowTimeDark( 255, 28, 0, 42 );

static const char *s_pszPlacementIcons[] =
{
	"vgui/icons/icon_placement_first",
	"vgui/icons/icon_placement_second",
	"vgui/icons/icon_placement_third",
};

static inline void CopyLocalized( wchar_t *pszOut, const char *pszToken, int nOutSize )
{
	const wchar_t *pwszText = g_pVGuiLocalize->Find( pszToken );
	if ( pwszText )
		V_wcsncpy( pszOut, pwszText, nOutSize );
}

class CHudMultiplayer : public CHudElement, public vgui::Panel
{
	DECLARE_CLASS_SIMPLE( CHudMultiplayer, vgui::Panel );

public:
	CHudMultiplayer( const char *pElementName );
	virtual ~CHudMultiplayer();

	virtual void Reset();
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual bool ShouldDraw();
	virtual void Paint();

	void DrawText( const wchar_t *pText, int nLength, vgui::HFont font, const Color &clr, int x, int y );
	void FormatTime( float flTime, wchar_t *pszOut );
	bool GetTimerText( wchar_t *pszOut, int &nSeconds );
	void GetStatusText( wchar_t *pszOut, int nOutSize, const Color &clrIn, Color &clrOut );
	void PaintCoopStatus();
	int GetDigitStringWide( const wchar_t *pText );
	void DrawDigits( int x, int y, int tall, const wchar_t *pText, bool bLowTime );
	void GetPlaceString( int nPlace, wchar_t *pszOut, int nOutSize );
	void DrawPlace( bool bRightAlign, int x, int y, float flAlpha, int nPlace );
	void DrawScore( bool bRightAlign, int x, int y, int iTeam, int nScore, float flAlpha, int iBar, int nPlace );
	void DrawTeamScore( int iTeam, bool bRightAlign, int x, int y, bool bLocalTeam );
	void DrawPlayerScore( int iPlayer, bool bRightAlign, int x, int y, float flAlpha, int iBar );
	void PaintDeathmatchScores( int xLeft, int xRight, int y );
	void PaintDeathmatch();
	void PaintCoop();

private:
	CPanelAnimationVar( vgui::HFont, m_hHeaderFont, "HeaderFont", "Default" );
	CPanelAnimationVar( vgui::HFont, m_hBodyFont, "BodyFont", "Default" );
	CPanelAnimationVarAliasType( int, m_iTextYOffset, "TextYOffset", "1", "proportional_int" );

	int					m_nLastBeepSecond;
	BmsUIStyle_t		m_Style;
	vgui::HFont			m_hTimerFont;
	vgui::HFont			m_hScoreFont;
	int					m_iLambdaTexture;
	int					m_iHECUTexture;
	int					m_iAvatarTexture;
	int					m_iPlacementTextures[3];
	CBmsPlayerAvatar	m_LocalAvatar;
	CBmsPlayerAvatar	m_LeaderAvatar;
	int					m_iLastLeader;
	float				m_flScoreFraction[2];
};

DECLARE_HUDELEMENT( CHudMultiplayer );

CHudMultiplayer::CHudMultiplayer( const char *pElementName ) : CHudElement( pElementName ), BaseClass( g_pClientMode->GetViewport(), pElementName )
{
	m_nLastBeepSecond = 0;
	m_hTimerFont = 0;
	m_hScoreFont = 0;
	m_iLambdaTexture = -1;
	m_iHECUTexture = -1;
	m_iAvatarTexture = -1;
	m_iPlacementTextures[0] = m_iPlacementTextures[1] = m_iPlacementTextures[2] = -1;
	m_iLastLeader = 0;
	m_flScoreFraction[0] = m_flScoreFraction[1] = -1.0f;

	UnregisterForRenderGroup( "nopostprocess" );
	SetPaintBackgroundEnabled( false );
}

CHudMultiplayer::~CHudMultiplayer()
{
}

void CHudMultiplayer::Reset()
{
#ifdef _MSC_VER
	Panel::SetPaintBackgroundEnabled( false );
#else
	SetPaintBackgroundEnabled( false );
#endif
	m_flScoreFraction[0] = m_flScoreFraction[1] = -1.0f;
}

void CHudMultiplayer::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );
	m_Style.ApplySchemeSettings( pScheme );

	m_hTimerFont = pScheme->GetFont( "BmsMatchTimer", true );
	m_hScoreFont = pScheme->GetFont( "BmsMatchScore", true );

	if ( m_iLambdaTexture == -1 )
	{
		m_iLambdaTexture = surface()->CreateNewTextureID();
		surface()->DrawSetTextureFile( m_iLambdaTexture, "vgui/multiplayer/lambda_logo", true, false );
	}

	if ( m_iHECUTexture == -1 )
	{
		m_iHECUTexture = surface()->CreateNewTextureID();
		surface()->DrawSetTextureFile( m_iHECUTexture, "vgui/multiplayer/hecu_logo", true, false );
	}

	if ( m_iAvatarTexture == -1 )
	{
		m_iAvatarTexture = surface()->CreateNewTextureID();
		surface()->DrawSetTextureFile( m_iAvatarTexture, "vgui/hud/hud_hev_overlay", true, false );
	}

	for ( int i = 0; i < ARRAYSIZE( m_iPlacementTextures ); i++ )
	{
		if ( m_iPlacementTextures[i] == -1 )
		{
			m_iPlacementTextures[i] = surface()->CreateNewTextureID();
			surface()->DrawSetTextureFile( m_iPlacementTextures[i], s_pszPlacementIcons[i], true, false );
		}
	}
}

bool CHudMultiplayer::ShouldDraw()
{
	if ( g_pGameRules && g_pGameRules->IsMultiplayer() && ( !g_pGameRules->IsCoOp() || g_pDirectorResource ) )
	{
		C_BlackMesaPlayer *pPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
		if ( !pPlayer )
			return false;

		if ( g_pGameRules && g_pGameRules->IsTeamplay() )
			return pPlayer->GetTeamNumber() > TEAM_SPECTATOR;

		// Deathmatch players have no team, so this hides it from spectators
		return pPlayer->GetTeamNumber() == TEAM_UNASSIGNED;
	}

	return false;
}

void CHudMultiplayer::DrawText( const wchar_t *pText, int nLength, HFont font, const Color &clr, int x, int y )
{
	surface()->DrawSetTextFont( font );
	surface()->DrawSetTextColor( clr );
	surface()->DrawSetTextPos( x, y );
	surface()->DrawPrintText( pText, nLength );
}

void CHudMultiplayer::FormatTime( float flTime, wchar_t *pszOut )
{
	int nMinutes = Floor2Int( flTime / 60.0f );
#ifdef _MSC_VER
	V_snwprintf( pszOut, 16, L"%d:%.2d", nMinutes, (int)truncf( flTime - nMinutes * 60.0f ) );
#else
	swprintf( pszOut, 16, L"%d:%.2d", nMinutes, (int)( flTime - nMinutes * 60.0f ) );
#endif
}

bool CHudMultiplayer::GetTimerText( wchar_t *pszOut, int &nSeconds )
{
	C_BlackMesaPlayer *pPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
	CBM_MP_GameRules *pRules = BlackMesaMPGameRules();
	pszOut[0] = 0;
	nSeconds = 0;
	if ( !pRules )
		return false;

	float flTime = pRules->GetTimeRemainingForCurrentState();
	nSeconds = (int)flTime;
	if ( nSeconds < 0 )
		return false;

	if ( pRules->IsInIntermission() )
	{
		// Beeps on each of the last 4 seconds of an intermission
		if ( pPlayer && nSeconds <= 4 && m_nLastBeepSecond != nSeconds )
		{
			CSingleUserRecipientFilter filter( pPlayer );
			C_BaseEntity::EmitSound( filter, pPlayer->entindex(), "HL2Player.FlashlightOn" );
			m_nLastBeepSecond = nSeconds;
		}
	}

	int nMinutes = Floor2Int( flTime / 60.0f );
#ifdef _MSC_VER
	_snwprintf( pszOut, 16, L"%d:%.2d", nMinutes, (int)truncf( flTime - nMinutes * 60.0f ) );
#else
	swprintf( pszOut, 16, L"%d:%.2d", nMinutes, (int)( flTime - nMinutes * 60.0f ) );
#endif
	return pszOut[0] != 0;
}

void CHudMultiplayer::GetStatusText( wchar_t *pszOut, int nOutSize, const Color &clrIn, Color &clrOut )
{
	CBM_MP_GameRules *pRules = BlackMesaMPGameRules();
	pszOut[0] = 0;
	clrOut = clrIn;
	if ( !pRules )
		return;

	switch ( pRules->GetCurrentState() )
	{
	case BM_MP_STATE_WARMUP:
		if ( pRules->IsInIntermission() )
		{
			if ( const wchar_t *p = g_pVGuiLocalize->Find( "#BMS_GAME_START" ) )
				V_wcsncpy( pszOut, p, nOutSize );
		}
		else
		{
			if ( const wchar_t *p = g_pVGuiLocalize->Find( "#BMS_GAME_WAIT_FOR_PLAYERS" ) )
				V_wcsncpy( pszOut, p, nOutSize );
		}
		break;
	case BM_MP_STATE_ROUND:
		if ( pRules->IsInIntermission() )
		{
			if ( pRules->IsStartingNewRound() )
			{
				if ( const wchar_t *p = g_pVGuiLocalize->Find( "#BMS_ROUND_OVER" ) )
					V_wcsncpy( pszOut, p, nOutSize );
			}
			else
			{
				if ( const wchar_t *p = g_pVGuiLocalize->Find( "#BMS_GAME_OVER" ) )
					V_wcsncpy( pszOut, p, nOutSize );
			}
		}
		break;
	case BM_MP_STATE_INTERMISSION:
		if ( const wchar_t *p = g_pVGuiLocalize->Find( "#BMS_GAME_OVER" ) )
			V_wcsncpy( pszOut, p, nOutSize );
		break;
	}
}

void CHudMultiplayer::PaintCoopStatus()
{
#ifdef _MSC_VER
	C_BlackMesaPlayer *pPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
	if ( !g_pGameRules || !g_pGameRules->IsMultiplayer() )
		return;
	CBM_MP_GameRules *pRules = static_cast< CBM_MP_GameRules * >( g_pGameRules );
	if ( !pRules || !pPlayer )
		return;

	int screenWide = ScreenWidth();
	Color clr( 255, 176, 0, 255 );
	if ( g_pGameRules && g_pGameRules->IsMultiplayer() && g_pGameRules->IsTeamplay() )
	{
		CBM_MP_Teamplay_GameRules *pTeamRules = static_cast< CBM_MP_Teamplay_GameRules * >( g_pGameRules );
		if ( pTeamRules )
			pTeamRules->GetTeamColor( pPlayer->GetTeamNumber(), clr );
	}

	int y = 0;
	if ( pRules->GetCurrentState() != BM_MP_STATE_ROUND || pRules->IsGameUnderTimeLimit() )
	{
		wchar_t wszTimer[16];
		int nSeconds;
		if ( GetTimerText( wszTimer, nSeconds ) )
		{
			Color clrTimer = clr;
			if ( nSeconds < 10 )
				clrTimer.SetColor( 192, 28, 0, 140 );
			int wide, tall;
			surface()->GetTextSize( m_hHeaderFont, wszTimer, wide, tall );
			int x = ( screenWide - wide ) / 2;
			int yTimer = m_iTextYOffset;
			y = tall + yTimer;
			DrawText( wszTimer, wcslen( wszTimer ), m_hHeaderFont, clrTimer, x, yTimer );
		}
		else
		{
			y = m_iTextYOffset + surface()->GetFontTall( m_hHeaderFont );
		}
	}

	wchar_t wszText[128];
	Color clrText = clr;
	GetStatusText( wszText, sizeof( wszText ), clr, clrText );
	int nLength = wcslen( wszText );
	if ( nLength )
	{
		int wide, tall;
		surface()->GetTextSize( m_hBodyFont, wszText, wide, tall );
		int x = ( screenWide - wide ) / 2;
		DrawText( wszText, nLength, m_hBodyFont, clrText, x, y + m_iTextYOffset );
	}
#else
	C_BlackMesaPlayer *pPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
	CBM_MP_GameRules *pRules = BlackMesaMPGameRules();
	if ( !pPlayer || !pRules )
		return;

	int screenWide = ScreenWidth();
	Color clr( 255, 176, 0, 255 );
	CBM_MP_Teamplay_GameRules *pTeamRules = BlackMesaMPTeamplayGameRules();
	if ( pTeamRules )
		pTeamRules->GetTeamColor( pPlayer->GetTeamNumber(), clr );

	wchar_t wszText[128];
	int nSeconds;
	int wide, tall;
	int y;
	if ( pRules->GetCurrentState() == BM_MP_STATE_ROUND && !pRules->IsGameUnderTimeLimit() )
	{
		y = 0;
	}
	else
	{
		if ( GetTimerText( wszText, nSeconds ) )
		{
			Color clrTimer = nSeconds <= 9 ? Color( 192, 28, 0, 140 ) : clr;
			surface()->GetTextSize( m_hHeaderFont, wszText, wide, tall );
			int x = ( screenWide - wide ) / 2;
			int yTimer = m_iTextYOffset;
			y = tall + yTimer;
			DrawText( wszText, wcslen( wszText ), m_hHeaderFont, clrTimer, x, yTimer );
		}
		else
		{
			y = m_iTextYOffset + surface()->GetFontTall( m_hHeaderFont );
		}
	}

	Color clrText = clr;
	GetStatusText( wszText, sizeof( wszText ), clr, clrText );
	int nLength = wcslen( wszText );
	if ( nLength )
	{
		surface()->GetTextSize( m_hBodyFont, wszText, wide, tall );
		int x = ( screenWide - wide ) / 2;
		DrawText( wszText, nLength, m_hBodyFont, clrText, x, y + m_iTextYOffset );
	}
#endif
}

int CHudMultiplayer::GetDigitStringWide( const wchar_t *pText )
{
	int digitWide = surface()->GetCharacterWidth( m_hTimerFont, '0' );
	int wide = 0;
	for ( const wchar_t *p = pText; *p; p++ )
		wide += iswdigit( *p ) ? digitWide : surface()->GetCharacterWidth( m_hTimerFont, *p );
	return wide;
}

void CHudMultiplayer::DrawDigits( int x, int y, int tall, const wchar_t *pText, bool bLowTime )
{
	const Color clrFg = bLowTime ? s_clrLowTime : m_Style.m_clrOrange;
	const Color clrBg = bLowTime ? s_clrLowTimeDark : m_Style.m_clrOrangeDark;

	const int digitWide = surface()->GetCharacterWidth( m_hTimerFont, '0' );
	const int textY = y + ( tall - surface()->GetFontTall( m_hTimerFont ) ) / 2;
	surface()->DrawSetTextFont( m_hTimerFont );

	for ( int i = BmsUI_IsFading() ? 0 : 1; i < 2; i++ )
	{
		surface()->DrawSetTextColor( i == 0 ? clrBg : clrFg );

		int cx = x - GetDigitStringWide( pText ) / 2;
		for ( const wchar_t *p = pText; *p; p++ )
		{
			const bool bDigit = iswdigit( *p ) != 0;
			const wchar_t ch = ( !i && bDigit ) ? L'0' : *p;
			const int charWide = surface()->GetCharacterWidth( m_hTimerFont, ch );
			const int cellWide = bDigit ? digitWide : charWide;
			surface()->DrawSetTextPos( cx + ( cellWide - charWide ) / 2, textY );
			surface()->DrawUnicodeChar( ch );
			cx += cellWide;
		}
	}
}

void CHudMultiplayer::GetPlaceString( int nPlace, wchar_t *pszOut, int nOutSize )
{
	switch ( nPlace )
	{
	case 1:
		g_pVGuiLocalize->ConstructString( pszOut, nOutSize, g_pVGuiLocalize->Find( "#BMS_PLAYER_PLACE_1" ), 0 );
		break;
	case 2:
		g_pVGuiLocalize->ConstructString( pszOut, nOutSize, g_pVGuiLocalize->Find( "#BMS_PLAYER_PLACE_2" ), 0 );
		break;
	case 3:
		g_pVGuiLocalize->ConstructString( pszOut, nOutSize, g_pVGuiLocalize->Find( "#BMS_PLAYER_PLACE_3" ), 0 );
		break;
	default:
		{
			wchar_t wszPlace[6];
			V_snwprintf( wszPlace, ARRAYSIZE( wszPlace ), L"%i", nPlace );
			g_pVGuiLocalize->ConstructString( pszOut, nOutSize, g_pVGuiLocalize->Find( "#BMS_PLAYER_PLACE_N" ), 1, wszPlace );
		}
		break;
	}

	for ( ; *pszOut; pszOut++ )
		*pszOut = towupper( *pszOut );
}

static inline Color ScaleAlpha( const Color &clr, float flScale )
{
	return Color( clr.r(), clr.g(), clr.b(), clr.a() * flScale );
}

void CHudMultiplayer::DrawPlace( bool bRightAlign, int x, int y, float flAlpha, int nPlace )
{
	if ( nPlace <= 0 )
		return;

	const int size = BmsUI_YRes( 26 );
	if ( nPlace <= ARRAYSIZE( m_iPlacementTextures ) && m_iPlacementTextures[nPlace - 1] != -1 )
	{
		const int xPos = bRightAlign ? x - size : x;
		surface()->DrawSetTexture( m_iPlacementTextures[nPlace - 1] );
		surface()->DrawSetColor( BmsUI_FadeColor( Color( 255, 255, 255, flAlpha * 170.0f ) ) );
		surface()->DrawTexturedRect( xPos, y, xPos + size, y + size );
	}
	else
	{
		wchar_t wszPlace[16];
		GetPlaceString( nPlace, wszPlace, sizeof( wszPlace ) );
		const int xPos = bRightAlign ? x - BmsUI_GetTextWide( m_hScoreFont, wszPlace ) : x;
		const int yPos = y + ( size - surface()->GetFontTall( m_hScoreFont ) ) / 2;
		BmsUI_DrawText( m_hScoreFont, xPos, yPos, ScaleAlpha( m_Style.m_clrOrange, flAlpha ), wszPlace );
	}
}

void CHudMultiplayer::DrawScore( bool bRightAlign, int x, int y, int iTeam, int nScore, float flAlpha, int iBar, int nPlace )
{
	CBM_MP_GameRules *pRules = BlackMesaMPGameRules();
	const int nFragLimit = pRules ? pRules->GetFragLimit() : 0;
	const bool bFading = BmsUI_IsFading();
	const Color clrTeam = BmsUI_GetTeamColor( iTeam, g_clrBmsUIOrange );

	const int tall = BmsUI_YRes( 40 );
	const int xPos = bRightAlign ? x - tall : x;

	wchar_t wszScore[16];
	V_snwprintf( wszScore, ARRAYSIZE( wszScore ), L"%d", nScore );
	wchar_t wszLimit[16];
	V_snwprintf( wszLimit, ARRAYSIZE( wszLimit ), L"%d", nFragLimit );

	const int pad = BmsUI_YRes( 9 );
	const int digitWide = surface()->GetCharacterWidth( m_hScoreFont, '0' );
	const int nLength = wcslen( wszScore );
	const int nDigits = MAX( MAX( nLength, 2 ), nFragLimit > 0 ? (int)wcslen( wszLimit ) : 0 );
	const int textWide = nDigits * digitWide;

	const int boxLeft = bRightAlign ? xPos - textWide - pad : xPos;
	const int boxRight = bRightAlign ? xPos + tall : xPos + tall + textWide + pad;
	surface()->DrawSetColor( g_clrBmsUIBackground );
	surface()->DrawFilledRect( boxLeft, y, boxRight, y + tall );

	const int textX = bRightAlign ? boxLeft + pad : xPos + tall;
	const int textY = y + ( tall - surface()->GetFontTall( m_hScoreFont ) ) / 2;
	const Color clrFg = ScaleAlpha( BmsUI_GetTeamColorKeepAlpha( m_Style.m_clrOrange, iTeam ), flAlpha );
	const Color clrBg = ScaleAlpha( BmsUI_GetTeamColorKeepAlpha( m_Style.m_clrOrangeDark, iTeam ), flAlpha );

	surface()->DrawSetTextFont( m_hScoreFont );
	for ( int i = bFading ? 0 : 1; i < 2; i++ )
	{
		surface()->DrawSetTextColor( i == 0 ? clrBg : clrFg );
		for ( int k = 0; k < nDigits; k++ )
		{
			const int iChar = nLength - nDigits + k;
			if ( i == 1 && iChar < 0 )
				continue;

			const wchar_t ch = i == 0 ? L'0' : wszScore[iChar];
			const int charWide = surface()->GetCharacterWidth( m_hScoreFont, ch );
			surface()->DrawSetTextPos( textX + k * digitWide + ( digitWide - charWide ) / 2, textY );
			surface()->DrawUnicodeChar( ch );
		}
	}

	const int iconSize = BmsUI_YRes( 26 );
	const int iconY = y + ( tall - iconSize ) / 2;
	const int iconX = bRightAlign ? boxLeft - BmsUI_YRes( 8 ) : boxRight + BmsUI_YRes( 8 );
	DrawPlace( bRightAlign, iconX, iconY, flAlpha, nPlace );

	if ( nFragLimit <= 0 )
		return;

	const float flFraction = clamp( (float)nScore / (float)nFragLimit, 0.0f, 1.0f );
	float &flBar = m_flScoreFraction[iBar];
	if ( flBar < 0.0f )
		flBar = flFraction;
	else if ( !bFading )
		// The bar slides to the new score at 1.5 bar lengths per second
		flBar = Approach( flFraction, flBar, gpGlobals->frametime * 1.5f );

	const int boxWide = boxRight - boxLeft;
	const int barTop = y + tall + BmsUI_YRes( 3 );
	const int barBottom = barTop + BmsUI_YRes( 4 );
	const int fillWide = boxWide * flBar + 0.5f;

	const int fillLeft = bRightAlign ? ( boxRight - fillWide ) : boxLeft;
	const int fillRight = fillLeft + fillWide;
	const int restLeft = bRightAlign ? boxLeft : fillRight;
	const int restRight = bRightAlign ? fillLeft : boxRight;

	if ( fillWide > 0 )
	{
		surface()->DrawSetColor( ScaleAlpha( Color( clrTeam.r(), clrTeam.g(), clrTeam.b(), bFading ? 30 : 160 ), flAlpha ) );
		surface()->DrawFilledRect( fillLeft, barTop, fillRight, barBottom );
	}

	if ( bFading && restRight > restLeft )
	{
		surface()->DrawSetColor( clrBg );
		surface()->DrawFilledRect( restLeft, barTop, restRight, barBottom );
	}
}

void CHudMultiplayer::DrawTeamScore( int iTeam, bool bRightAlign, int x, int y, bool bLocalTeam )
{
	C_Team *pTeam = GetGlobalTeam( iTeam );
	const float flAlpha = bLocalTeam ? 1.0f : 0.55f;
	DrawScore( bRightAlign, x, y, iTeam, pTeam ? pTeam->Get_Score() : 0, flAlpha, !bRightAlign, 0 );

	const int iTexture = iTeam == TEAM_HEV ? m_iLambdaTexture : m_iHECUTexture;
	if ( iTexture == -1 )
		return;

	const int tall = BmsUI_YRes( 40 );
	const int pad = BmsUI_YRes( 4 );
	const int xPos = bRightAlign ? x - tall : x;
	surface()->DrawSetTexture( iTexture );
	surface()->DrawSetColor( BmsUI_FadeColor( Color( 255, 255, 255, flAlpha * 255.0f ) ) );
	surface()->DrawTexturedRect( xPos + pad, y + pad, xPos + tall - pad, y + tall - pad );
}

void CHudMultiplayer::DrawPlayerScore( int iPlayer, bool bRightAlign, int x, int y, float flAlpha, int iBar )
{
	IGameResources *gr = GameResources();
	int nFrags = gr->GetFrags( iPlayer );
	int nPlace = 1;
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		if ( i == iPlayer )
			continue;
		if ( !gr->IsConnected( i ) )
			continue;
		if ( gr->GetTeam( i ) == TEAM_SPECTATOR )
			continue;
		if ( gr->GetFrags( i ) > nFrags )
			nPlace++;
	}

	DrawScore( bRightAlign, x, y, 0, nFrags, flAlpha, iBar, nPlace );

	int tall = BmsUI_YRes( 40 );
	int pad = BmsUI_YRes( 4 );
	int size = tall - pad * 2;
	int xPos = ( bRightAlign ? x - tall : x ) + pad;
	int yPos = y + pad;
	CBmsPlayerAvatar *pAvatar = bRightAlign ? &m_LocalAvatar : &m_LeaderAvatar;

	if ( pAvatar->Draw( iPlayer, xPos, yPos, size ) )
	{
		if ( flAlpha < 1.0f && !BmsUI_IsFading() )
		{
			surface()->DrawSetColor( Color( 0, 0, 0, ( 1.0f - flAlpha ) * 255.0f ) );
			surface()->DrawFilledRect( xPos, yPos, xPos + size, yPos + size );
		}
	}
	else if ( m_iAvatarTexture != -1 )
	{
		surface()->DrawSetTexture( m_iAvatarTexture );
		surface()->DrawSetColor( Color( m_Style.m_clrOrange.r(), m_Style.m_clrOrange.g(), m_Style.m_clrOrange.b(), m_Style.m_clrOrange.a() * flAlpha ) );
		surface()->DrawTexturedRect( xPos, yPos, xPos + size, yPos + size );
	}
}

void CHudMultiplayer::PaintDeathmatchScores( int xLeft, int xRight, int y )
{
	IGameResources *gr = GameResources();
	if ( !gr )
		return;

	int iLocal = 0;
	int iLeader = 0;
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		if ( !gr->IsConnected( i ) || gr->GetTeam( i ) == TEAM_SPECTATOR )
			continue;

		if ( gr->IsLocalPlayer( i ) )
		{
			iLocal = i;
			continue;
		}

		// The best of the other players. On equal frags the one with fewer deaths.
		if ( !iLeader || gr->GetFrags( i ) > gr->GetFrags( iLeader ) ||
			( gr->GetFrags( i ) == gr->GetFrags( iLeader ) && gr->GetDeaths( i ) < gr->GetDeaths( iLeader ) ) )
		{
			iLeader = i;
		}
	}

	if ( !iLocal )
		return;

	// Always the local player on the left and the best other player, dimmed, on the right
	DrawPlayerScore( iLocal, true, xLeft, y, 1.0f, 0 );

	if ( !iLeader )
		return;

	if ( iLeader != m_iLastLeader )
	{
		m_flScoreFraction[1] = -1.0f;
		m_iLastLeader = iLeader;
	}

	DrawPlayerScore( iLeader, false, xRight, y, 0.55f, 1 );
}

void CHudMultiplayer::PaintDeathmatch()
{
	C_BlackMesaPlayer *pPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
#ifdef _MSC_VER
	if ( !g_pGameRules || !g_pGameRules->IsMultiplayer() )
		return;
	CBM_MP_GameRules *pRules = static_cast< CBM_MP_GameRules * >( g_pGameRules );
	if ( !pRules || !pPlayer || BmsUI_IsGameUIVisible() )
		return;
#else
	CBM_MP_GameRules *pRules = BlackMesaMPGameRules();
	if ( !pPlayer || !pRules || BmsUI_IsGameUIVisible() )
		return;
#endif

	int nState = pRules->GetCurrentState();
	int iTeam = pPlayer->GetTeamNumber();
	int centerX = ScreenWidth() / 2;
	int y = BmsUI_YRes( 13 );
	int tall = BmsUI_YRes( 40 );
	int gap = BmsUI_YRes( 3 );

	wchar_t wszTimer[16];
	int nSeconds = 0;
#ifdef _MSC_VER
	int timerWide;
	bool bTimer = ( nState != BM_MP_STATE_ROUND || pRules->IsGameUnderTimeLimit() ) && GetTimerText( wszTimer, nSeconds );
	if ( bTimer )
	{
		timerWide = MAX( GetDigitStringWide( wszTimer ), GetDigitStringWide( L"00:00" ) ) + BmsUI_YRes( 15 ) * 2;
		int x = centerX - timerWide / 2;
		surface()->DrawSetColor( g_clrBmsUIBackground );
		surface()->DrawFilledRect( x, y, x + timerWide, y + tall );
		DrawDigits( centerX, y, tall, wszTimer, nSeconds < 10 );
	}
	else
	{
		timerWide = 0;
	}
#else
	int timerWide = 0;
	bool bTimer = ( nState != BM_MP_STATE_ROUND || pRules->IsGameUnderTimeLimit() ) && GetTimerText( wszTimer, nSeconds );
	if ( bTimer )
	{
		timerWide = MAX( GetDigitStringWide( wszTimer ), GetDigitStringWide( L"00:00" ) ) + BmsUI_YRes( 15 ) * 2;
		int x = centerX - timerWide / 2;
		surface()->DrawSetColor( g_clrBmsUIBackground );
		surface()->DrawFilledRect( x, y, x + timerWide, y + tall );
		DrawDigits( centerX, y, tall, wszTimer, nSeconds <= 9 );
	}
#endif

	int textY = y + tall + BmsUI_YRes( 4 );
	if ( nState == BM_MP_STATE_ROUND || nState == BM_MP_STATE_INTERMISSION )
	{
		if ( pRules->GetFragLimit() )
			textY += BmsUI_YRes( 3 ) + BmsUI_YRes( 4 );

		int xLeft, xRight;
		if ( bTimer )
		{
			xLeft = centerX - timerWide / 2 - gap;
			xRight = centerX - timerWide / 2 + timerWide + gap;
		}
		else
		{
			xLeft = centerX - gap / 2;
			xRight = xLeft + gap;
		}

		if ( pRules->IsTeamplay() )
		{
			DrawTeamScore( TEAM_HEV, true, xLeft, y, iTeam == TEAM_HEV );
			DrawTeamScore( TEAM_HECU, false, xRight, y, iTeam == TEAM_HECU );
		}
		else
		{
			PaintDeathmatchScores( xLeft, xRight, y );
		}
	}

	Color clrTeam = BmsUI_GetTeamColor( iTeam, g_clrBmsUIOrange );
	Color clrText;
	wchar_t wszStatus[128];
	GetStatusText( wszStatus, sizeof( wszStatus ), clrTeam, clrText );
	if ( wszStatus[0] )
	{
#ifdef _MSC_VER
		int x = centerX - BmsUI_GetTextWide( m_hBodyFont, wszStatus ) / 2;
		BmsUI_DrawText( m_hBodyFont, x, textY, clrText, wszStatus );
#else
		int wide = BmsUI_GetTextWide( m_hBodyFont, wszStatus );
		BmsUI_DrawText( m_hBodyFont, centerX - wide / 2, textY, clrText, wszStatus );
#endif
	}
}

void CHudMultiplayer::PaintCoop()
{
	C_BlackMesaPlayer *pPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
	CBM_MP_GameRules *pRules = BlackMesaMPGameRules();
	if ( !pPlayer || !pRules || !g_pDirectorResource )
		return;

	if ( pRules->GetCurrentState() != BM_MP_STATE_ROUND )
	{
		PaintCoopStatus();
		return;
	}

	int y = m_iTextYOffset;
	int screenWide = ScreenWidth();
#ifdef _MSC_VER
	Color clr( 255, 176, 0, 255 );
	wchar_t wszText[128];

	{
		wchar_t wszWave[6];
		swprintf( wszWave, ARRAYSIZE( wszWave ), L"%i", g_pDirectorResource->m_nSurivalWaveIndex );
		wchar_t wszWaveCount[6];
		swprintf( wszWaveCount, ARRAYSIZE( wszWaveCount ), L"%i", g_pDirectorResource->m_nSurivalWaveMaxCount );
		g_pVGuiLocalize->ConstructString( wszText, sizeof( wszText ), g_pVGuiLocalize->Find( "#BMS_SCENARIO_SURVIVAL_WAVE" ), 2, wszWave, wszWaveCount );
		int nLength = wcslen( wszText );
		if ( nLength )
		{
			int wide, tall;
			surface()->GetTextSize( m_hHeaderFont, wszText, wide, tall );
			DrawText( wszText, nLength, m_hHeaderFont, clr, ( screenWide - wide ) / 2, y );
			y += m_iTextYOffset + tall;
		}
	}

	// Stages: 1 = countdown to the next wave, 2 = wave running (EDirectorStage). Nothing calls SetStage() on the
	// server, so neither text shows. Stage 1 with a restart reason other than 1 or 2 crashes in wcslen() below.
	if ( g_pDirectorResource->m_nStage == 1 )
	{
		const wchar_t *pwszResult = NULL;
		switch ( g_pDirectorResource->m_nStageRestartReason )
		{
		case 1:
			pwszResult = g_pVGuiLocalize->Find( "#BMS_SCENARIO_SURVIVAL_WAVE_COMPLETED" );
			break;
		case 2:
			pwszResult = g_pVGuiLocalize->Find( "#BMS_SCENARIO_SURVIVAL_WAVE_FAILED" );
			break;
		}

		int nLength = wcslen( pwszResult );
		if ( nLength )
		{
			int wide, tall;
			surface()->GetTextSize( m_hHeaderFont, pwszResult, wide, tall );
			DrawText( pwszResult, nLength, m_hHeaderFont, clr, ( screenWide - wide ) / 2, y );
			y += m_iTextYOffset + tall;
		}
	}

	wszText[0] = 0;
	switch ( g_pDirectorResource->m_nStage )
	{
	case 1:
		{
			float flTime = g_pDirectorResource->m_flCountdownTime - gpGlobals->curtime;
			wchar_t wszTime[16];
			FormatTime( flTime < 0.0f ? 0.0f : flTime, wszTime );

			const wchar_t *pwszScene = NULL;
			switch ( g_pDirectorResource->m_nActiveSceneID )
			{
			case 1:
				pwszScene = g_pVGuiLocalize->Find( "#BMS_SCENE_ELIMINATION" );
				break;
			}
			g_pVGuiLocalize->ConstructString( wszText, sizeof( wszText ), g_pVGuiLocalize->Find( "#BMS_SCENARIO_SURVIVAL_WAVE_NEXT" ), 2, wszTime, pwszScene ? pwszScene : L"" );
		}
		break;
	case 2:
		switch ( g_pDirectorResource->m_nActiveSceneID )
		{
		case 1:
			{
				wchar_t wszCount[6];
				swprintf( wszCount, ARRAYSIZE( wszCount ), L"%i", g_pDirectorResource->m_nSurivalRemainingBotCount );
				g_pVGuiLocalize->ConstructString( wszText, sizeof( wszText ), g_pVGuiLocalize->Find( "#BMS_SCENE_ELIMINATION_OBJECTIVE" ), 1, wszCount );
			}
			break;
		}
		break;
	}

	int nLength = wcslen( wszText );
	if ( nLength )
	{
		int wide, tall;
		surface()->GetTextSize( m_hBodyFont, wszText, wide, tall );
		DrawText( wszText, nLength, m_hBodyFont, clr, ( screenWide - wide ) / 2, y );
	}
#else
	{
		wchar_t wszWave[6];
		swprintf( wszWave, ARRAYSIZE( wszWave ), L"%i", g_pDirectorResource->m_nSurivalWaveIndex );
		wchar_t wszWaveCount[6];
		swprintf( wszWaveCount, ARRAYSIZE( wszWaveCount ), L"%i", g_pDirectorResource->m_nSurivalWaveMaxCount );
		wchar_t wszText[128];
		g_pVGuiLocalize->ConstructString( wszText, sizeof( wszText ), g_pVGuiLocalize->Find( "#BMS_SCENARIO_SURVIVAL_WAVE" ), 2, wszWave, wszWaveCount );
		int nLength = wcslen( wszText );
		if ( nLength )
		{
			int wide, tall;
			surface()->GetTextSize( m_hHeaderFont, wszText, wide, tall );
			DrawText( wszText, nLength, m_hHeaderFont, Color( 255, 176, 0, 255 ), ( screenWide - wide ) / 2, y );
			y += m_iTextYOffset + tall;
		}
	}

	if ( g_pDirectorResource->m_nStage == 1 )
	{
		const wchar_t *pwszResult;
		switch ( g_pDirectorResource->m_nStageRestartReason )
		{
		default:
			pwszResult = NULL;
			break;
		case 1:
			pwszResult = g_pVGuiLocalize->Find( "#BMS_SCENARIO_SURVIVAL_WAVE_COMPLETED" );
			break;
		case 2:
			pwszResult = g_pVGuiLocalize->Find( "#BMS_SCENARIO_SURVIVAL_WAVE_FAILED" );
			break;
		}

		int nLength = wcslen( pwszResult );
		if ( nLength )
		{
			int wide, tall;
			surface()->GetTextSize( m_hHeaderFont, pwszResult, wide, tall );
			DrawText( pwszResult, nLength, m_hHeaderFont, Color( 255, 176, 0, 255 ), ( screenWide - wide ) / 2, y );
			y += m_iTextYOffset + tall;
		}
	}

	wchar_t wszText[128];
	wszText[0] = 0;
	switch ( g_pDirectorResource->m_nStage )
	{
	case 1:
		{
			float flTime = MAX( g_pDirectorResource->m_flCountdownTime - gpGlobals->curtime, 0.0f );
			int nMinutes = Floor2Int( flTime / 60.0f );
			wchar_t wszTime[16];
			swprintf( wszTime, ARRAYSIZE( wszTime ), L"%d:%.2d", nMinutes, (int)( flTime - nMinutes * 60.0f ) );

			const wchar_t *pwszScene = NULL;
			switch ( g_pDirectorResource->m_nActiveSceneID )
			{
			case 1:
				pwszScene = g_pVGuiLocalize->Find( "#BMS_SCENE_ELIMINATION" );
				break;
			}
			g_pVGuiLocalize->ConstructString( wszText, sizeof( wszText ), g_pVGuiLocalize->Find( "#BMS_SCENARIO_SURVIVAL_WAVE_NEXT" ), 2, wszTime, pwszScene ? pwszScene : L"" );
		}
		break;
	case 2:
		if ( g_pDirectorResource->m_nActiveSceneID == 1 )
		{
			wchar_t wszCount[6];
			swprintf( wszCount, ARRAYSIZE( wszCount ), L"%i", g_pDirectorResource->m_nSurivalRemainingBotCount );
			g_pVGuiLocalize->ConstructString( wszText, sizeof( wszText ), g_pVGuiLocalize->Find( "#BMS_SCENE_ELIMINATION_OBJECTIVE" ), 1, wszCount );
		}
		break;
	}

	int nLength = wcslen( wszText );
	if ( nLength )
	{
		int wide, tall;
		surface()->GetTextSize( m_hBodyFont, wszText, wide, tall );
		DrawText( wszText, nLength, m_hBodyFont, Color( 255, 176, 0, 255 ), ( screenWide - wide ) / 2, y );
	}
#endif
}

void CHudMultiplayer::Paint()
{
#ifdef _MSC_VER
	if ( !BaseClass::IsVisible() )
#else
	if ( !IsVisible() )
#endif
		return;

	BaseClass::Paint();

	CBM_MP_GameRules *pRules = BlackMesaMPGameRules();
	if ( !pRules )
		return;

	if ( pRules->IsCoOp() )
		PaintCoop();
	else if ( pRules->IsMultiplayer() )
		PaintDeathmatch();
}
