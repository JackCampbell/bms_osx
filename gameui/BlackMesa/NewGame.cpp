//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa's new game (chapter selection) menu
//
//=============================================================================//

#include "NewGame.h"
#include "BlackMesaBasePanel.h"
#include "EngineInterface.h"
#include "engine/igametypes.h"

#include "vgui/IInput.h"
#include "vgui/ISurface.h"
#include "vgui/IScheme.h"
#include "vgui/ILocalize.h"
#include "vgui_controls/Button.h"
#include "tier1/convar.h"
#include "tier1/fmtstr.h"
#include "mathlib/mathlib.h"
#include "mathlib/vector4d.h"
#include "KeyValues.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

enum ChapterState_t
{
	CHAPTER_STATE_ENABLED = 0,
	CHAPTER_STATE_DISABLED,
	CHAPTER_STATE_DISABLED_SELECTED,
	CHAPTER_STATE_FOCUS,
	CHAPTER_STATE_SELECTED,
	CHAPTER_STATE_COUNT
};

struct ChapterInfo_t
{
	CUtlString	m_DisplayName;
	CUtlString	m_Map;
	int			m_nChapter;
	int			m_nImage;
};

class ChapterSelection : public vgui::Button
{
	DECLARE_CLASS_SIMPLE( ChapterSelection, vgui::Button );

public:
	ChapterSelection( vgui::Panel *parent, const char *panelName );
	~ChapterSelection();

	virtual void OnMousePressed( vgui::MouseCode code );
	virtual void OnCommand( const char *command );
	virtual void PaintBackground();
	virtual void ApplySettings( KeyValues *inResourceData );

private:
	void DrawChapter( const ChapterInfo_t &chapter, int x, int y, int wide, int tall, bool bSelected, bool bLocked, bool bMouseOver );
	void Slide( int nDelta );
	void SlideTo( int nChapter, bool bSlideRight );
	void LoadChapters();

	CUtlVector< ChapterInfo_t > m_Chapters;

	int			m_nCurrentChapter;
	int			m_nTargetChapter;
	bool		m_bSlideRight;
	float		m_flSlideStartTime;
	float		m_flSlideRate;

	int			m_nBorderSize;
	Color		m_ImageBorderColor[CHAPTER_STATE_COUNT];

	int			m_nImageOffsetX;
	int			m_nImageOffsetY;
	int			m_nImageWide;
	int			m_nImageTall;
	Color		m_ImageColor[CHAPTER_STATE_COUNT];

	int			m_nTitleOffsetX;
	int			m_nTitleOffsetY;
	vgui::HFont	m_hTitleFont;
	Color		m_TitleColor[CHAPTER_STATE_COUNT];
};

static int __cdecl ChapterSortFunc( const void *a, const void *b )
{
	const ChapterInfo_t *pA = (const ChapterInfo_t *)a;
	const ChapterInfo_t *pB = (const ChapterInfo_t *)b;
	return pA->m_nChapter > pB->m_nChapter;
}

//=============================================================================
void ChapterSelection::OnMousePressed( vgui::MouseCode code )
{
	BaseClass::OnMousePressed( code );

	if ( m_flSlideStartTime > FLT_EPSILON )
		return;

	int nCount = m_Chapters.Count();
	if ( nCount <= 0 )
		return;

	int mx, my;
	vgui::input()->GetCursorPos( mx, my );
	ScreenToLocal( mx, my );

	int wide = 0, tall = 0;
	GetSize( wide, tall );

	int x = 0;
	int nTileWide = RoundFloatToInt( wide / 3.0f );
	int nTileTall = tall;

	if ( my < 0 || my > nTileTall )
		return;

	for ( int i = 0; i < 3; i++, x += nTileWide )
	{
		int nChapter = ( nCount + ( m_nCurrentChapter + i ) % nCount ) % nCount;
		if ( mx >= x && mx <= x + nTileWide )
		{
			SlideTo( nChapter, true );
			return;
		}
	}
}

//=============================================================================
void ChapterSelection::OnCommand( const char *command )
{
	if ( !V_stricmp( command, "SlideLeft" ) )
	{
		Slide( -1 );
	}
	else if ( !V_stricmp( command, "SlideRight" ) )
	{
		Slide( 1 );
	}
	else if ( !V_stricmp( command, "PlayGame" ) )
	{
		ConVarRef sv_unlockedchapters( "sv_unlockedchapters" );
		int nUnlocked = sv_unlockedchapters.GetInt();
		if ( m_nCurrentChapter < 0 || m_nCurrentChapter > nUnlocked )
		{
			surface()->PlaySound( "player/suit_denydevice.wav" );
			return;
		}

		engine->ExecuteClientCmd( "disconnect" );
		engine->ClientCmd_Unrestricted( "maxplayers 1\nsv_cheats 1\nexec config.cfg\nsv_cheats 0\n" );

		ConVarRef commentary( "commentary" );
		commentary.SetValue( 0 );

		ConVarRef sv_cheats( "sv_cheats" );
		sv_cheats.SetValue( 0 );

		char mapcommand[512];
		Q_snprintf( mapcommand, sizeof( mapcommand ), "sv_lan 0\nmp_teamplay 0\ndeathmatch 0\nprogress_enable\nexec %s\n", m_Chapters[m_nCurrentChapter].m_Map.Get() );
		engine->ClientCmd_Unrestricted( mapcommand );
	}
	else
	{
		GetParent()->OnCommand( command );
	}
}

//=============================================================================
ChapterSelection::~ChapterSelection()
{
}

#ifdef _MSC_VER
void LocalizeChapterTitle( const char *pszTitle, wchar_t *wszTitle )
{
	const wchar_t *pwszTitle;
	if ( pszTitle )
	{
		if ( pszTitle[0] != '#' || ( pwszTitle = g_pVGuiLocalize->Find( pszTitle ) ) == NULL )
		{
			g_pVGuiLocalize->ConvertANSIToUnicode( pszTitle, wszTitle, 512 * sizeof( wchar_t ) );
			return;
		}
	}
	else
	{
		pwszTitle = L"";
	}
	wcsncpy( wszTitle, pwszTitle, 512 );
}
#endif

//=============================================================================
void ChapterSelection::DrawChapter( const ChapterInfo_t &chapter, int x, int y, int wide, int tall, bool bSelected, bool bLocked, bool bMouseOver )
{
	int nState = bMouseOver ? CHAPTER_STATE_FOCUS : CHAPTER_STATE_ENABLED;
	if ( bSelected )
	{
		nState = bLocked ? CHAPTER_STATE_DISABLED_SELECTED : CHAPTER_STATE_SELECTED;
	}
	else if ( bLocked )
	{
		nState = CHAPTER_STATE_DISABLED;
	}

	if ( m_hTitleFont && !chapter.m_DisplayName.IsEmpty() )
	{
		wchar_t wszTitle[512];
		const char *pszTitle = chapter.m_DisplayName.Get();
#ifdef _MSC_VER
		LocalizeChapterTitle( pszTitle, wszTitle );
#else
		const wchar_t *pwszTitle = L"";
		if ( pszTitle && ( pszTitle[0] != '#' || ( pwszTitle = g_pVGuiLocalize->Find( pszTitle ) ) == NULL ) )
		{
			g_pVGuiLocalize->ConvertANSIToUnicode( pszTitle, wszTitle, sizeof( wszTitle ) );
		}
		else
		{
			wcsncpy( wszTitle, pwszTitle, ARRAYSIZE( wszTitle ) );
		}
#endif

		surface()->DrawSetTextFont( m_hTitleFont );
		surface()->DrawSetTextPos( x + m_nTitleOffsetX, y + m_nTitleOffsetY );
		surface()->DrawSetTextColor( m_TitleColor[nState] );
		surface()->DrawUnicodeString( wszTitle );
	}

	if ( surface()->IsTextureIDValid( chapter.m_nImage ) )
	{
		int ix = x + m_nImageOffsetX;
		int iy = y + m_nImageOffsetY;
		surface()->DrawSetColor( m_ImageColor[nState] );
		surface()->DrawSetTexture( chapter.m_nImage );
		surface()->DrawTexturedRect( ix, iy, ix + m_nImageWide, iy + m_nImageTall );
	}

	if ( m_nBorderSize > 0 )
	{
		int x0 = x + m_nImageOffsetX;
		int y0 = y + m_nImageOffsetY;
		int x1 = x0 + m_nImageWide;
		int y1 = y0 + m_nImageTall;
		surface()->DrawSetColor( m_ImageBorderColor[nState] );
		surface()->DrawFilledRect( x0, y0 - m_nBorderSize, x1, y0 );
		surface()->DrawFilledRect( x0, y1, x1, y1 + m_nBorderSize );
		surface()->DrawFilledRect( x0 - m_nBorderSize, y0 - m_nBorderSize, x0, y1 + m_nBorderSize );
		surface()->DrawFilledRect( x1, y0 - m_nBorderSize, x1 + m_nBorderSize, y1 + m_nBorderSize );
	}
}

//=============================================================================
void ChapterSelection::PaintBackground()
{
	int wide = 0, tall = 0;
	GetSize( wide, tall );

	CBlackMesaBasePanel::DrawBorderedRect( 1, 0, 0, wide, tall );

	int nCount = m_Chapters.Count();
	if ( !nCount )
		return;

	float flFraction = 0.0f;
	if ( m_flSlideStartTime > FLT_EPSILON )
	{
		flFraction = ( Plat_FloatTime() - m_flSlideStartTime ) * m_flSlideRate;
		if ( flFraction >= 1.0f )
		{
			m_nCurrentChapter = ( nCount + ( m_nCurrentChapter + ( m_bSlideRight ? 1 : -1 ) ) % nCount ) % nCount;
			if ( m_nCurrentChapter != m_nTargetChapter )
			{
				m_flSlideStartTime = Plat_FloatTime();
				flFraction = 0.0f;
			}
			else
			{
				m_nTargetChapter = m_nCurrentChapter;
				m_flSlideStartTime = 0;
				flFraction = 1.0f;
			}
		}
	}

	bool bSliding = m_flSlideStartTime > FLT_EPSILON;
	bool bSlideRight = bSliding && m_bSlideRight;
	bool bSlideLeft = bSliding && !m_bSlideRight;

	int nBaseX = 0;
	int nTileWide = RoundFloatToInt( wide / 3.0f );
	int nTileTall = tall;

	int mx, my;
	vgui::input()->GetCursorPos( mx, my );
	ScreenToLocal( mx, my );

	ConVarRef sv_unlockedchapters( "sv_unlockedchapters" );
	int nUnlocked = sv_unlockedchapters.GetInt();

	int nStart = bSlideLeft ? -1 : 0;
	int nEnd = nStart + ( bSliding ? 4 : 3 ) - 1;
	for ( int i = nStart; i <= nEnd; i++ )
	{
		int nChapter = ( nCount + ( m_nCurrentChapter + i ) % nCount ) % nCount;
		int x = nBaseX;
		if ( bSliding )
		{
			int nFrom = x;
			if ( !bSlideRight )
				nFrom -= nTileWide;
			int nTo = x;
			if ( !bSlideLeft )
				nTo -= nTileWide;
			x = RoundFloatToInt( nFrom + ( nTo - nFrom ) * flFraction );
		}

		bool bLocked = nChapter > nUnlocked;
		bool bMouseOver = my >= 0 && my <= nTileTall && mx >= x && mx <= x + nTileWide;

		DrawChapter( m_Chapters[nChapter], x, 0, nTileWide, nTileTall, i == nStart, bLocked, bMouseOver );
		nBaseX += nTileWide;
	}
}

//=============================================================================
void ChapterSelection::Slide( int nDelta )
{
	int nCount = m_Chapters.Count();
	if ( nCount > 0 && m_flSlideStartTime <= FLT_EPSILON )
	{
		SlideTo( ( nCount + ( m_nCurrentChapter + nDelta ) % nCount ) % nCount, nDelta > 0 );
	}
}

//=============================================================================
void ChapterSelection::SlideTo( int nChapter, bool bSlideRight )
{
	if ( m_nCurrentChapter != nChapter )
	{
		ConVarRef sv_unlockedchapters( "sv_unlockedchapters" );
#ifdef _MSC_VER
		int nUnlocked = sv_unlockedchapters.GetInt();
		if ( nChapter < 0 || nChapter > nUnlocked )
		{
			surface()->PlaySound( "player/suit_denydevice.wav" );
		}
		else
		{
			surface()->PlaySound( "UI/buttonclick.wav" );
		}

		m_bSlideRight = bSlideRight;
		m_nTargetChapter = nChapter;
#else
		if ( sv_unlockedchapters.GetInt() < nChapter )
		{
			surface()->PlaySound( "player/suit_denydevice.wav" );
		}
		else if ( nChapter >= 0 )
		{
			surface()->PlaySound( "UI/buttonclick.wav" );
		}
		else
		{
			surface()->PlaySound( "player/suit_denydevice.wav" );
		}

		m_nTargetChapter = nChapter;
		m_bSlideRight = bSlideRight;
#endif
		m_flSlideStartTime = Plat_FloatTime();
	}
}

//=============================================================================
NewGame::NewGame( vgui::Panel *parent, const char *panelName, WINDOW_TYPE windowType, WINDOW_PRIORITY windowPriority ) :
	BaseClass( parent, panelName, windowType, windowPriority )
{
	SetDeleteSelfOnClose( true );
	m_bUnknown22e = true;

	SetTitle( "#GameUI_GameMenu_NewGame", false );
}

//=============================================================================
ChapterSelection::ChapterSelection( vgui::Panel *parent, const char *panelName ) :
	BaseClass( parent, panelName, "" ),
	m_nCurrentChapter( 0 ),
	m_nTargetChapter( 0 ),
	m_bSlideRight( false ),
	m_flSlideStartTime( 0 ),
	m_flSlideRate( 4.0f ),
	m_nImageOffsetX( 0 ),
	m_nImageOffsetY( 0 ),
	m_nImageWide( 0 ),
	m_nImageTall( 0 ),
	m_nTitleOffsetX( 0 ),
	m_nTitleOffsetY( 0 ),
	m_hTitleFont( 0 )
{
	SetScheme( CBlackMesaBasePanel::GetSingleton().GetScheme() );
	SetProportional( true );
	SetPaintBorderEnabled( false );
	SetPaintBackgroundEnabled( true );
}

DECLARE_BUILD_FACTORY( ChapterSelection );

//=============================================================================
void ChapterSelection::LoadChapters()
{
	m_Chapters.Purge();

	KeyValues *pCampaigns = g_pGameTypes->GetAllCampaigns();
	if ( !pCampaigns )
		return;

#ifdef _MSC_VER
	for ( KeyValues *pCampaign = pCampaigns->GetFirstTrueSubKey(); pCampaign; pCampaign = pCampaign->GetNextTrueSubKey() )
	{
		if ( !pCampaign->GetInt( "BuiltIn", 0 ) )
			continue;

		KeyValues *pMode = pCampaign->FindKey( CFmtStr( "Modes/%s", "singleplayer" ) );
		if ( !pMode )
			continue;

		for ( KeyValues *pChapter = pMode->GetFirstTrueSubKey(); pChapter; pChapter = pChapter->GetNextTrueSubKey() )
		{
			ChapterInfo_t info;
			info.m_Map = pChapter->GetString( "map", "" );
			info.m_nChapter = pChapter->GetInt( "chapter", 0 );

			const char *pszImage = pChapter->GetString( "image", "" );
			int nImage = surface()->DrawGetTextureId( pszImage );
			if ( nImage == -1 )
			{
				nImage = surface()->CreateNewTextureID();
				surface()->DrawSetTextureFile( nImage, pszImage, true, false );
			}
			info.m_nImage = nImage;

			info.m_DisplayName = pChapter->GetString( "DisplayName", "" );

			m_Chapters.AddToTail( info );
		}

		qsort( m_Chapters.Base(), m_Chapters.Count(), sizeof( ChapterInfo_t ), ChapterSortFunc );

		m_nCurrentChapter = 0;
		m_nTargetChapter = 0;
		m_flSlideStartTime = 0;
		break;
	}
#else
	KeyValues *pMode = NULL;
	for ( KeyValues *pCampaign = pCampaigns->GetFirstTrueSubKey(); pCampaign; pCampaign = pCampaign->GetNextTrueSubKey() )
	{
		if ( !pCampaign->GetInt( "BuiltIn", 0 ) )
			continue;

		pMode = pCampaign->FindKey( CFmtStr( "Modes/%s", "singleplayer" ) );
		if ( pMode )
			break;
	}

	if ( !pMode )
		return;

	for ( KeyValues *pChapter = pMode->GetFirstTrueSubKey(); pChapter; pChapter = pChapter->GetNextTrueSubKey() )
	{
		ChapterInfo_t info;
		info.m_Map = pChapter->GetString( "map", "" );
		info.m_nChapter = pChapter->GetInt( "chapter", 0 );

		const char *pszImage = pChapter->GetString( "image", "" );
		int nImage = surface()->DrawGetTextureId( pszImage );
		if ( nImage == -1 )
		{
			nImage = surface()->CreateNewTextureID();
			surface()->DrawSetTextureFile( nImage, pszImage, true, false );
		}
		info.m_nImage = nImage;

		info.m_DisplayName = pChapter->GetString( "DisplayName", "" );

		m_Chapters.AddToTail( info );
	}

	qsort( m_Chapters.Base(), m_Chapters.Count(), sizeof( ChapterInfo_t ), ChapterSortFunc );

	m_nCurrentChapter = 0;
	m_nTargetChapter = 0;
	m_flSlideStartTime = 0;
#endif
}

//=============================================================================
void ChapterSelection::ApplySettings( KeyValues *inResourceData )
{
	BaseClass::ApplySettings( inResourceData );

	vgui::IScheme *pScheme = vgui::scheme()->GetIScheme( GetScheme() );
	if ( !pScheme )
		return;

	m_hTitleFont = pScheme->GetFont( inResourceData->GetString( "TitleFont", "" ), true );
	m_nTitleOffsetX = vgui::scheme()->GetProportionalScaledValue( GetProportionalMode(), inResourceData->GetInt( "TitleOffsetX", 0 ) );
	m_nTitleOffsetY = vgui::scheme()->GetProportionalScaledValue( GetProportionalMode(), inResourceData->GetInt( "TitleOffsetY", 0 ) );
	m_flSlideRate = inResourceData->GetFloat( "ScrollRate", 4.0f );
	m_nImageOffsetX = vgui::scheme()->GetProportionalScaledValue( GetProportionalMode(), inResourceData->GetInt( "ImageOffsetX", 0 ) );
	m_nImageOffsetY = vgui::scheme()->GetProportionalScaledValue( GetProportionalMode(), inResourceData->GetInt( "ImageOffsetY", 0 ) );
	m_nImageWide = vgui::scheme()->GetProportionalScaledValue( GetProportionalMode(), inResourceData->GetInt( "ImageWide", 0 ) );
	m_nImageTall = vgui::scheme()->GetProportionalScaledValue( GetProportionalMode(), inResourceData->GetInt( "ImageTall", 0 ) );
	m_nBorderSize = vgui::scheme()->GetProportionalScaledValue( GetProportionalMode(), inResourceData->GetInt( "BorderSize", 0 ) );

	for ( int i = 0; i < CHAPTER_STATE_COUNT; i++ )
	{
		const char *pszState;
		switch ( i )
		{
		case CHAPTER_STATE_ENABLED:
			pszState = "Enabled";
			break;
		case CHAPTER_STATE_DISABLED:
			pszState = "Disabled";
			break;
		case CHAPTER_STATE_DISABLED_SELECTED:
			pszState = "Disabled_Selected";
			break;
		case CHAPTER_STATE_FOCUS:
			pszState = "Focus";
			break;
		case CHAPTER_STATE_SELECTED:
			pszState = "Selected";
			break;
		default:
			pszState = "INVALID";
			break;
		}

		m_ImageBorderColor[i] = pScheme->GetColor( inResourceData->GetString( CFmtStr( "%s.ImageBorderColor", pszState ), "" ), Color( 0, 0, 0, 0 ) );
		m_ImageColor[i] = pScheme->GetColor( inResourceData->GetString( CFmtStr( "%s.ImageColor", pszState ), "" ), Color( 0, 0, 0, 0 ) );
		m_TitleColor[i] = pScheme->GetColor( inResourceData->GetString( CFmtStr( "%s.TitleColor", pszState ), "" ), Color( 0, 0, 0, 0 ) );
	}

	LoadChapters();
}
