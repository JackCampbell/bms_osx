//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa's root panel for the BaseModUI-style menus (from Portal 2's CBaseModPanel)
//
//=============================================================================//

#include "BlackMesaBasePanel.h"
#include "BlackMesaBaseFrame.h"
#include "GenericConfirmation.h"
#include "MainMenu.h"
#include "NewGame.h"
#include "LoadSaveGame.h"
#include "Options.h"

#include "GameUI_Interface.h"
#include "EngineInterface.h"
#include "engine/IEngineSound.h"
#include "materialsystem/imaterialsystem.h"
#include "materialsystem/imesh.h"
#include "materialsystem/imaterial.h"
#include "VGuiMatSurface/IMatSystemSurface.h"
#include "vgui/ILocalize.h"
#include "vgui/IPanel.h"
#include "vgui/ISurface.h"
#include "vgui/IScheme.h"
#include "vgui_controls/AnimationController.h"
#include "tier0/icommandline.h"
#include "tier1/convar.h"
#include "tier1/fmtstr.h"
#include "filesystem.h"
#include "KeyValues.h"

#include <sys/time.h>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

CBlackMesaBasePanel *CBlackMesaBasePanel::m_CFactoryBasePanel = NULL;
CUtlVector< IBaseModFrameListener * > CBlackMesaBasePanel::m_FrameListeners;

static bool s_bShuttingDown = false;

ConVar ui_debug( "ui_debug", "0", 0 );

int UI_IsDebug()
{
	return ui_debug.GetInt() && !s_bShuttingDown;
}

struct ChapterContext_t
{
	const char *m_pMapName;
	int m_nChapterNum;
};

static ChapterContext_t g_ChapterContextNames[] =
{
	{ "bm_c0a0a", 1 },
	{ "bm_c0a0b", 1 },
	{ "bm_c0a0c", 1 },
	{ "bm_c1a0a", 2 },
	{ "bm_c1a0b", 2 },
	{ "bm_c1a1a", 3 },
	{ "bm_c1a1b", 3 },
	{ "bm_c1a1c", 3 },
	{ "bm_c1a1d", 3 },
	{ "bm_c1a1e", 3 },
	{ "bm_c1a2a", 4 },
	{ "bm_c1a2b", 4 },
	{ "bm_c1a2c", 4 },
	{ "bm_c1a3a", 5 },
	{ "bm_c1a4a", 6 },
	{ "bm_c1a4b", 6 },
	{ "bm_c1a4c", 6 },
	{ "bm_c1a4d", 6 },
	{ "bm_c1a4e", 6 },
	{ "bm_c2a1a", 7 },
	{ "bm_c2a1b", 7 },
	{ "bm_c2a2a", 8 },
	{ "bm_c2a2b", 8 },
	{ "bm_c2a2c", 8 },
	{ "bm_c2a3a", 9 },
	{ "bm_c2a3b", 9 },
	{ "bm_c2a3c", 9 },
	{ "bm_c2a4a", 10 },
	{ "bm_c2a4b", 10 },
	{ "bm_c2a4c", 10 },
	{ "bm_c2a4d", 10 },
	{ "bm_c2a4e", 11 },
	{ "bm_c2a4f", 10 },
	{ "bm_c2a4g", 10 },
	{ "bm_c2a5a", 12 },
	{ "bm_c2a5b", 12 },
	{ "bm_c2a5c", 12 },
	{ "bm_c2a5d", 12 },
	{ "bm_c2a5e", 12 },
	{ "bm_c2a5f", 12 },
	{ "bm_c2a5g", 12 },
	{ "bm_c3a1a", 13 },
	{ "bm_c3a1b", 13 },
	{ "bm_c3a2a", 14 },
	{ "bm_c3a2b", 14 },
	{ "bm_c3a2c", 14 },
	{ "bm_c3a2d", 14 },
	{ "bm_c3a2e", 14 },
	{ "bm_c3a2f", 14 },
	{ "bm_c3a2g", 14 },
	{ "bm_c3a2h", 14 },
	{ "credits", 15 },
	{ NULL, 0 },
};

// per Morasky
#define BACKGROUND_MUSIC_DUCK	0.35f

//=============================================================================
void CBlackMesaBasePanel::OnNavigateTo( const char *panelName )
{
	CBlackMesaBaseFrame *currentFrame = static_cast< CBlackMesaBaseFrame * >( FindChildByName( panelName, false ) );

	if ( currentFrame && currentFrame->m_CanBeActiveWindowType )
	{
		m_ActiveWindow[ currentFrame->GetWindowPriority() ] = currentFrame->GetWindowType();
	}
}

//=============================================================================
void CBlackMesaBasePanel::OnCommand( const char *command )
{
	if ( !V_stricmp( command, "QuitGame_NoConfirm" ) )
	{
		engine->ClientCmd_Unrestricted( "quit" );
	}
	else
	{
		BaseClass::OnCommand( command );
	}
}

//=============================================================================
void CBlackMesaBasePanel::PostChildPaint()
{
	int wide, tall;
	GetSize( wide, tall );

	if ( m_iFadeImageID == -1 )
		return;

	float flHoldEnd = m_flFadeStartTime + m_flFadeHoldTime;
	float flFadeEnd = flHoldEnd + m_flFadeOutTime;
	float flTime = Plat_FloatTime();

	int nAlpha;
	if ( flHoldEnd == flFadeEnd )
	{
		if ( flTime >= flHoldEnd )
			goto done;
		nAlpha = 255;
	}
	else
	{
		float flFrac = clamp( ( flTime - flHoldEnd ) / ( flFadeEnd - flHoldEnd ), 0.0f, 1.0f );
		if ( 1.0f - flFrac <= FLT_EPSILON )
			goto done;
		nAlpha = ( 1.0f - flFrac ) * 255.0f;
	}

	vgui::surface()->DrawSetColor( 255, 255, 255, nAlpha );
	vgui::surface()->DrawSetTexture( m_iFadeImageID );
	vgui::surface()->DrawTexturedRect( 0, 0, wide, tall );
	return;

done:
	m_iFadeImageID = -1;
	m_flFadeStartTime = Plat_FloatTime();
	m_flFadeHoldTime = 0.0f;
	m_flFadeOutTime = 0.0f;
}

//=============================================================================
CBlackMesaBasePanel::~CBlackMesaBasePanel()
{
	m_flMenuMusicFadeTime = 0.0f;
	s_bShuttingDown = true;
	ReleaseBackgroundMusic();

	m_CFactoryBasePanel = NULL;

	if ( vgui::surface() )
	{
		if ( m_iLogoImageID != -1 )
		{
			vgui::surface()->DestroyTextureID( m_iLogoImageID );
			m_iLogoImageID = -1;
		}
		if ( m_iBackgroundImageID2 != -1 )
		{
			vgui::surface()->DestroyTextureID( m_iBackgroundImageID2 );
			m_iBackgroundImageID2 = -1;
		}
		if ( m_iBackgroundImageID != -1 )
		{
			vgui::surface()->DestroyTextureID( m_iBackgroundImageID );
			m_iBackgroundImageID = -1;
		}
	}
}

//=============================================================================
CON_COMMAND( ui_reloadscheme, "Reloads the resource files for the active UI window" )
{
	CBlackMesaBasePanel::GetSingleton().ReloadActiveWindow();
}

//=============================================================================
int CBlackMesaBasePanel::MapNameToChapter( const char *pMapName )
{
	char baseMapName[MAX_PATH];
	V_FileBase( pMapName, baseMapName, sizeof( baseMapName ) );

	for ( ChapterContext_t *pChapter = g_ChapterContextNames; pChapter->m_pMapName; pChapter++ )
	{
		if ( !V_stricmp( pChapter->m_pMapName, baseMapName ) )
			return pChapter->m_nChapterNum;
	}

	// unknown
	return 0;
}

//=============================================================================
void CBlackMesaBasePanel::ReloadActiveWindow()
{
	CBlackMesaBaseFrame *pFrame = GetWindow( GetActiveWindowType() );
	if ( pFrame )
	{
		pFrame->ReloadSettings();
	}
}

//=============================================================================
void CBlackMesaBasePanel::OnGameUIHidden()
{
	SetVisible( false );

	m_iFadeImageID = -1;
	m_flFadeStartTime = Plat_FloatTime();
	m_flFadeHoldTime = 0.0f;
	m_flFadeOutTime = 0.0f;

	m_flMenuMusicFadeTime = 0.0f;
	ReleaseBackgroundMusic();
}

//=============================================================================
void CBlackMesaBasePanel::OnLevelLoadingStarted( const char *levelName, bool bLocalServer )
{
	m_bLevelLoading = true;
	m_bLoadingFromBackgroundMap = bLocalServer;

	if ( !bLocalServer )
	{
		m_flMenuMusicFadeTime = 0.0f;
		ReleaseBackgroundMusic();
	}
}

//=============================================================================
void CBlackMesaBasePanel::OnLevelLoadingFinished()
{
	m_bLevelLoading = false;
	m_bLoadingFromBackgroundMap = false;

	if ( m_iFadeImageID != -1 && GameUI().IsInBackgroundLevel() )
	{
		m_flFadeStartTime = Plat_FloatTime();
		return;
	}

	m_iFadeImageID = -1;
	m_flFadeStartTime = Plat_FloatTime();
	m_flFadeHoldTime = 0.0f;
	m_flFadeOutTime = 0.0f;
}

//=============================================================================
bool CBlackMesaBasePanel::UpdateProgressBar( float progress, const char *statusText )
{
	return false;
}

//=============================================================================
void CBlackMesaBasePanel::StartFade( int nTextureID, float flHoldTime, float flFadeTime )
{
	m_iFadeImageID = nTextureID;
	m_flFadeStartTime = Plat_FloatTime();
	m_flFadeHoldTime = flHoldTime;
	m_flFadeOutTime = flFadeTime;
}

//=============================================================================
bool CBlackMesaBasePanel::IsInGameLevel()
{
	return GameUI().IsInLevel() && !GameUI().IsInBackgroundLevel();
}

//=============================================================================
bool CBlackMesaBasePanel::IsMenuBackgroundMap()
{
	return m_bLoadingFromBackgroundMap || GameUI().IsInBackgroundLevel();
}

//=============================================================================
CBlackMesaBaseFrame *CBlackMesaBasePanel::CreateWindow( WINDOW_TYPE wt )
{
	if ( !m_Frames[wt].Get() )
	{
		switch ( wt )
		{
		case WT_GENERICCONFIRMATION:
			m_Frames[wt] = new GenericConfirmation( this, "GenericConfirmation", wt, WPRI_MESSAGE );
			break;

		case WT_MAINMENU:
			m_Frames[wt] = new MainMenu( this, "MainMenu", wt, WPRI_NORMAL );
			break;

		case WT_NEWGAME:
			m_Frames[wt] = new NewGame( this, "NewGame", wt, WPRI_NORMAL );
			break;

		case WT_LOADGAME:
			m_Frames[wt] = new LoadSaveGame( this, "LoadGame", wt, WPRI_NORMAL );
			break;

		case WT_SAVEGAME:
			m_Frames[wt] = new LoadSaveGame( this, "SaveGame", wt, WPRI_NORMAL );
			break;

		case WT_GAMEOPTIONS:
		case WT_MOUSEKEYBOARDOPTIONS:
		case WT_AUDIOOPTIONS:
		case WT_VIDEOOPTIONS:
			m_Frames[wt] = Options::Create( this, "Options", wt, WPRI_NORMAL );
			break;

		default:
			break;
		}
	}

	return m_Frames[wt].Get();
}

//=============================================================================
void CBlackMesaBasePanel::CloseAllWindows( int ePolicy )
{
	bool bOldClosingAllWindows = m_bClosingAllWindows;
	m_bClosingAllWindows = true;

	for (int i = 0; i < WT_WINDOW_COUNT; ++i)
	{
		CBlackMesaBaseFrame *pFrame = m_Frames[i].Get();
		if ( !pFrame )
			continue;

		int nPriority = pFrame->GetWindowPriority();

		switch ( nPriority )
		{
		case WPRI_LOADINGPLAQUE:
			if ( !(ePolicy & CLOSE_POLICY_EVEN_LOADING) )
				continue;
			break;

		case WPRI_MESSAGE:
			if ( !(ePolicy & CLOSE_POLICY_EVEN_MSGS) )
				continue;
			break;
		}

		pFrame->Close();
		m_Frames[i] = NULL;
		m_ActiveWindow[ nPriority ] = WT_NONE;
	}

	m_bClosingAllWindows = bOldClosingAllWindows;
}

//=============================================================================
WINDOW_TYPE CBlackMesaBasePanel::GetActiveWindowType()
{
	for ( int k = WPRI_COUNT; k -- > 0; )
	{
		if ( m_ActiveWindow[ k ] != WT_NONE )
		{
			CBlackMesaBaseFrame *pFrame = m_Frames[ m_ActiveWindow[k] ].Get();
			if ( !pFrame || !pFrame->IsVisible() )
				continue;
			
			return m_ActiveWindow[ k ];
		}
	}
	return WT_NONE;
}

//=============================================================================
WINDOW_PRIORITY CBlackMesaBasePanel::GetActiveWindowPriority()
{
	for ( int k = WPRI_COUNT; k -- > 0; )
	{
		if ( m_ActiveWindow[ k ] != WT_NONE )
		{
			CBlackMesaBaseFrame *pFrame = m_Frames[ m_ActiveWindow[k] ].Get();
			if ( !pFrame || !pFrame->IsVisible() )
				continue;

			return WINDOW_PRIORITY(k);
		}
	}
	return WPRI_NONE;
}

//=============================================================================
void CBlackMesaBasePanel::SetActiveWindow( CBlackMesaBaseFrame * frame )
{
	if( !frame )
		return;
	
	m_ActiveWindow[ frame->GetWindowPriority() ] = frame->GetWindowType();

	if ( GetActiveWindowPriority() > frame->GetWindowPriority() )
	{
		CBlackMesaBaseFrame *pOther = m_Frames[ GetActiveWindowType() ].Get();
		NOTE_UNUSED( pOther );
	}
	else
	{
		frame->OnOpen();
	}
}

//=============================================================================
void CBlackMesaBasePanel::OnFrameClosed( CBlackMesaBaseFrame *pFrame )
{
	if ( !pFrame )
		return;

	WINDOW_TYPE wt = pFrame->GetWindowType();
	WINDOW_PRIORITY pri = pFrame->GetWindowPriority();

	m_Frames[wt] = NULL;

	if ( m_bClosingAllWindows )
		return;

	if ( pri <= WPRI_NORMAL )
		return;

	for ( int k = 0; k < WPRI_COUNT; ++ k )
	{
		if ( m_ActiveWindow[k] == wt )
		{
			m_ActiveWindow[k] = WT_NONE;
		}
		else
		{
			CBlackMesaBaseFrame *pActive = m_Frames[ m_ActiveWindow[wt] ].Get();
			if ( pActive )
			{
				pActive->InvalidateLayout( false, false );
				pActive->OnOpen();
				pActive->SetVisible( true );
				pActive->Activate();
				return;
			}
		}
	}
}

//=============================================================================
void CBlackMesaBasePanel::SafeNavigateTo( Panel *pExpectedFrom, Panel *pDesiredTo, bool bAllowStealFocus )
{
	Panel *pOriginalFocus = ipanel()->GetPanel( GetCurrentKeyFocus(), GetModuleName() );
	bool bSomeoneElseHasFocus = pOriginalFocus && (pOriginalFocus != pExpectedFrom);
	bool bActuallyChangingFocus = (pExpectedFrom != pDesiredTo);
	bool bNeedToReturnKeyFocus = !bAllowStealFocus && bSomeoneElseHasFocus && bActuallyChangingFocus;

	pDesiredTo->NavigateTo();

	if ( bNeedToReturnKeyFocus )
	{
		pDesiredTo->NavigateFrom();
		pOriginalFocus->NavigateTo();
	}
}

//=============================================================================
bool CBlackMesaBasePanel::IsBackgroundMusicPlaying()
{
	if ( m_MenuMusicName.IsEmpty() )
		return false;

	if ( m_nMenuMusicGuid == 0 )
		return false;
	
	return enginesound->IsSoundStillPlaying( m_nMenuMusicGuid );
}

//=============================================================================
void CBlackMesaBasePanel::UpdateBackgroundMusicVolume( float fVol )
{
	if ( !IsBackgroundMusicPlaying() )
		return;

	// mixes too loud against soft ui sounds
	enginesound->SetVolumeByGuid( m_nMenuMusicGuid, BACKGROUND_MUSIC_DUCK * fVol );
}

//=============================================================================
void CBlackMesaBasePanel::ReleaseBackgroundMusic()
{
	m_flMenuMusicFadeTime = 0.0f;

	if ( m_MenuMusicName.IsEmpty() )
		return;

	if ( m_nMenuMusicGuid == 0 )
		return;

	enginesound->StopSoundByGuid( m_nMenuMusicGuid );

	m_nMenuMusicGuid = 0;
}

//=============================================================================
void CBlackMesaBasePanel::DrawBorderedRect( int nStyle, int x, int y, int wide, int tall )
{
	BorderStyle_t &style = GetSingleton().m_BorderStyles[nStyle];

	int x1 = x + wide;
	int y1 = y + tall;

	vgui::surface()->DrawSetColor( style.m_BgColor );
	vgui::surface()->DrawFilledRect( x, y, x1, y1 );

	if ( style.m_nBorderFlags > 0 && style.m_nBorderSize > 0 )
	{
		vgui::surface()->DrawSetColor( style.m_BorderColor );

		if ( style.m_nBorderFlags & 1 )
		{
			vgui::surface()->DrawFilledRect( x, y, x1, y + style.m_nBorderSize );
		}
		if ( style.m_nBorderFlags & 2 )
		{
			vgui::surface()->DrawFilledRect( x, y1 - style.m_nBorderSize, x1, y1 );
		}
		if ( style.m_nBorderFlags & 4 )
		{
			vgui::surface()->DrawFilledRect( x, y + style.m_nBorderSize, x + style.m_nBorderSize, y1 - style.m_nBorderSize );
		}
		if ( style.m_nBorderFlags & 8 )
		{
			vgui::surface()->DrawFilledRect( x1 - style.m_nBorderSize, y + style.m_nBorderSize, x1, y1 - style.m_nBorderSize );
		}
	}
}

//=============================================================================
void CBlackMesaBasePanel::DrawGradientRect( float x, float y, float z, float wide, float tall, int nTextureID, const Color &color, int nStartAlpha, int nEndAlpha )
{
	if ( !g_pMatSystemSurface )
		return;

	IMaterial *pMaterial = g_pMatSystemSurface->DrawGetTextureMaterial( nTextureID );
	if ( !pMaterial )
		return;

	unsigned char colors[4][4];
	colors[0][0] = color[0];
	colors[0][1] = color[1];
	colors[0][2] = color[2];
	colors[0][3] = ( nStartAlpha / 255.0f ) * ( color[3] + 0.0f );
	colors[1][0] = colors[0][0];
	colors[1][1] = colors[0][1];
	colors[1][2] = colors[0][2];
	colors[1][3] = ( nEndAlpha / 255.0f ) * ( color[3] + 0.0f );
	colors[2][0] = colors[0][0];
	colors[2][1] = colors[0][1];
	colors[2][2] = colors[0][2];
	colors[2][3] = colors[1][3];
	colors[3][0] = colors[0][0];
	colors[3][1] = colors[0][1];
	colors[3][2] = colors[0][2];
	colors[3][3] = colors[0][3];

	float verts[4][4];
	verts[0][0] = x;
	verts[0][1] = y;
	verts[0][2] = 0.0f;
	verts[0][3] = 0.0f;
	verts[1][0] = x + wide;
	verts[1][1] = y;
	verts[1][2] = wide * 0.25f;
	verts[1][3] = 0.0f;
	verts[2][0] = x + wide;
	verts[2][1] = y + tall;
	verts[2][2] = wide * 0.25f;
	verts[2][3] = tall * 0.25f;
	verts[3][0] = x;
	verts[3][1] = y + tall;
	verts[3][2] = 0.0f;
	verts[3][3] = tall * 0.25f;

	CMatRenderContextPtr pRenderContext( materials );
	IMesh *pMesh = pRenderContext->GetDynamicMesh( true, NULL, NULL, pMaterial );

	CMeshBuilder meshBuilder;
	meshBuilder.Begin( pMesh, MATERIAL_POLYGON, 4 );

	for ( int i = 0; i < 4; i++ )
	{
		meshBuilder.Position3f( verts[i][0], verts[i][1], z );
		meshBuilder.Color4ubv( colors[i] );
		meshBuilder.TexCoord2f( 0, verts[i][2], verts[i][3] );
		meshBuilder.AdvanceVertex();
	}

	meshBuilder.End();
	pMesh->Draw();
}

//=============================================================================
void CBlackMesaBasePanel::DrawGradientRect( int x, int y, int wide, int tall, int nTextureID, const Color &color, int nStartAlpha, int nEndAlpha )
{
	DrawGradientRect( x, y, vgui::surface()->GetZPos(), wide, tall, nTextureID, color, nStartAlpha, nEndAlpha );
}

//=============================================================================
void CBlackMesaBasePanel::DrawAlignedText( int nAlignment, int x, int y, int wide, int tall, vgui::HFont hFont, const Color &color, const wchar_t *pText, int *pRight, int *pBottom )
{
	if ( !hFont )
		return;

	if ( !pText )
		return;

	int textWide = 0, textTall = 0;
	vgui::surface()->GetTextSize( hFont, pText, textWide, textTall );

	int xOffset = 0;
	switch ( nAlignment )
	{
	case vgui::Label::a_northeast:
	case vgui::Label::a_east:
	case vgui::Label::a_southeast:
		xOffset = wide - textWide;
		break;
	case vgui::Label::a_north:
	case vgui::Label::a_center:
	case vgui::Label::a_south:
		xOffset = ( wide - textWide ) / 2;
		break;
	}

	int yOffset;
	switch ( nAlignment )
	{
	case vgui::Label::a_west:
	case vgui::Label::a_center:
	case vgui::Label::a_east:
		yOffset = ( tall - textTall ) / 2;
		break;
	case vgui::Label::a_southwest:
	case vgui::Label::a_south:
	case vgui::Label::a_southeast:
		yOffset = tall - textTall;
		break;
	default:
		yOffset = 0;
		break;
	}

	vgui::surface()->DrawSetTextFont( hFont );
	vgui::surface()->DrawSetTextPos( x + xOffset, y + yOffset );
	vgui::surface()->DrawSetTextColor( color );
	vgui::surface()->DrawUnicodeString( pText );

	if ( pRight )
	{
		*pRight = x + xOffset + textWide;
	}
	if ( pBottom )
	{
		*pBottom = y + yOffset + textTall;
	}
}

//=============================================================================
static inline int GetSchemeResourceInt( vgui::IScheme *pScheme, const char *pName, int nDefault )
{
	const char *pValue = pScheme->GetResourceString( pName );
	if ( pValue && *pValue )
		return atoi( pValue );
	return nDefault;
}

static inline Color GetSchemeResourceColor( vgui::IScheme *pScheme, const char *pName, Color defaultColor )
{
	const char *pValue = pScheme->GetResourceString( pName );
	if ( pValue && *pValue )
		return pScheme->GetColor( pValue, defaultColor );
	return defaultColor;
}

//=============================================================================
void CBlackMesaBasePanel::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	const char *pszStyleNames[BORDER_STYLE_COUNT] = { "Standard", "Inner" };
	for ( int i = 0; i < BORDER_STYLE_COUNT; i++ )
	{
		BorderStyle_t &style = m_BorderStyles[i];
		style.m_BgColor = GetSchemeResourceColor( pScheme, CFmtStr( "BasePanel.%s.BGColor", pszStyleNames[i] ), Color() );
		style.m_BorderColor = GetSchemeResourceColor( pScheme, CFmtStr( "BasePanel.%s.BorderColor", pszStyleNames[i] ), Color() );
		style.m_nBorderFlags = GetSchemeResourceInt( pScheme, CFmtStr( "BasePanel.%s.BorderFlags", pszStyleNames[i] ), 0 );
		style.m_nBorderSize = vgui::scheme()->GetProportionalScaledValue( 0, GetSchemeResourceInt( pScheme, CFmtStr( "BasePanel.%s.BorderSize", pszStyleNames[i] ), 0 ) );
	}

	m_nScanlineHeight = vgui::scheme()->GetProportionalScaledValue( 0, GetSchemeResourceInt( pScheme, "BasePanel.ScanlineHeight", m_nScanlineHeight ) );
	m_nScanlineWidth = vgui::scheme()->GetProportionalScaledValue( 0, GetSchemeResourceInt( pScheme, "BasePanel.ScanlineWidth", m_nScanlineWidth ) );
	m_nScanlineStartAlpha = GetSchemeResourceInt( pScheme, "BasePanel.ScanlineStartAlpha", m_nScanlineStartAlpha );
	m_nScanlineEndAlpha = GetSchemeResourceInt( pScheme, "BasePanel.ScanlineEndAlpha", m_nScanlineEndAlpha );
	m_ScanlineColor = GetSchemeResourceColor( pScheme, "BasePanel.ScanlineColor", m_ScanlineColor );

	m_nLogoX = vgui::scheme()->GetProportionalScaledValue( 0, GetSchemeResourceInt( pScheme, "BasePanel.LogoX", m_nLogoX ) );
	m_nLogoY = vgui::scheme()->GetProportionalScaledValue( 0, GetSchemeResourceInt( pScheme, "BasePanel.LogoY", m_nLogoY ) );
	m_nLogoWide = vgui::scheme()->GetProportionalScaledValue( 0, GetSchemeResourceInt( pScheme, "BasePanel.LogoWide", m_nLogoWide ) );
	m_nLogoTall = vgui::scheme()->GetProportionalScaledValue( 0, GetSchemeResourceInt( pScheme, "BasePanel.LogoTall", m_nLogoTall ) );

	SetPaintBackgroundEnabled( true );
	SetBgColor( pScheme->GetColor( "Blank", Color( 0, 0, 0, 0 ) ) );

	char filename[MAX_PATH];
	engine->GetStartupImage( filename, sizeof( filename ) );

	if ( m_iBackgroundImageID != -1 )
	{
		vgui::surface()->DestroyTextureID( m_iBackgroundImageID );
		m_iBackgroundImageID = -1;
	}
	m_iBackgroundImageID = vgui::surface()->CreateNewTextureID();
	vgui::surface()->DrawSetTextureFile( m_iBackgroundImageID, filename, true, false );

	engine->GetMainMenuBackgroundName( filename, sizeof( filename ) );

	if ( m_iBackgroundImageID2 != -1 )
	{
		vgui::surface()->DestroyTextureID( m_iBackgroundImageID2 );
		m_iBackgroundImageID2 = -1;
	}
	m_iBackgroundImageID2 = vgui::surface()->CreateNewTextureID();
	vgui::surface()->DrawSetTextureFile( m_iBackgroundImageID2, filename, true, false );

	if ( m_iLogoImageID != -1 )
	{
		vgui::surface()->DestroyTextureID( m_iLogoImageID );
		m_iLogoImageID = -1;
	}
	m_iLogoImageID = vgui::surface()->CreateNewTextureID();
	vgui::surface()->DrawSetTextureFile( m_iLogoImageID, "logo/BM_Logo", true, false );

	static bool s_bFirstTime = true;
	if ( s_bFirstTime )
	{
		s_bFirstTime = false;
		m_iFadeImageID = m_iBackgroundImageID;
		m_flFadeStartTime = Plat_FloatTime();
		m_flFadeHoldTime = 1.0f;
		m_flFadeOutTime = 1.0f;
	}
}

//=============================================================================
bool CBlackMesaBasePanel::StartBackgroundMusic()
{
	if ( IsBackgroundMusicPlaying() )
		return true;

	if ( m_MenuMusicName.IsEmpty() )
		return false;

	ReleaseBackgroundMusic();

	m_nMenuMusicGuid = enginesound->EmitAmbientSound( CFmtStr( "*#%s", m_MenuMusicName.Get() ), 0.0f, 100, 0, 0.0f );
	if ( m_nMenuMusicGuid )
		return true;

	m_MenuMusicName = "";
	return false;
}

//=============================================================================
void CBlackMesaBasePanel::UpdateBackgroundMusic()
{
	if ( !IsBackgroundMusicPlaying() )
	{
		if ( StartBackgroundMusic() )
		{
			m_flMenuMusicFadeTime = Plat_FloatTime() + BACKGROUND_MUSIC_DUCK;
		}
		return;
	}

	if ( m_flMenuMusicFadeTime == 0.0f )
		return;

	float flFrac = RemapValClamped( Plat_FloatTime(), m_flMenuMusicFadeTime, m_flMenuMusicFadeTime + BACKGROUND_MUSIC_DUCK, 0.0f, 1.0f );
	UpdateBackgroundMusicVolume( flFrac );

	if ( flFrac >= 1.0f )
	{
		m_flMenuMusicFadeTime = 0.0f;
	}
}

//=============================================================================
void CBlackMesaBasePanel::PaintBackground()
{
	if ( m_bLevelLoading )
		return;

	if ( GameUI().IsInLevel() && !GameUI().IsInBackgroundLevel() )
		return;

	int wide, tall;
	GetSize( wide, tall );

	if ( engine->IsDrawingLoadingImage() )
	{
		vgui::surface()->DrawSetColor( Color( 0, 0, 0, 255 ) );
		vgui::surface()->DrawFilledRect( 0, 0, wide, tall );
		return;
	}

	if ( !m_bLoadingFromBackgroundMap && !GameUI().IsInBackgroundLevel() )
	{
		UpdateBackgroundMusic();

		vgui::surface()->DrawSetColor( 255, 255, 255, 255 );
		vgui::surface()->DrawSetTexture( m_iBackgroundImageID2 );
		vgui::surface()->DrawTexturedRect( 0, 0, wide, tall );
	}

	DrawGradientRect( 0, 0, m_nScanlineWidth, tall, m_nSingleScanLine, m_ScanlineColor, m_nScanlineStartAlpha, m_nScanlineEndAlpha );

	vgui::surface()->DrawSetColor( 255, 255, 255, 255 );
	vgui::surface()->DrawSetTexture( m_iLogoImageID );
	vgui::surface()->DrawTexturedRect( m_nLogoX, m_nLogoY, m_nLogoX + m_nLogoWide, m_nLogoY + m_nLogoTall );
}

//=============================================================================
void CBlackMesaBasePanel::PlayGameStartupSound()
{
	if ( CommandLine()->FindParm( "-nostartupsound" ) )
		return;

	FileFindHandle_t fh;

	CUtlVector<char *> fileNames;
	char path[ 512 ];

	Q_snprintf( path, sizeof( path ), "sound/ui/gamestartup*.wav" );
	Q_FixSlashes( path );

	char const *fn = g_pFullFileSystem->FindFirstEx( path, "MOD", &fh );
	if ( fn )
	{
		do
		{
			char ext[ 10 ];
			Q_ExtractFileExtension( fn, ext, sizeof( ext ) );

			if ( !Q_stricmp( ext, "ogg" ) )
			{
				char temp[ 512 ];
				Q_snprintf( temp, sizeof( temp ), "ui/%s", fn );

				char *found = new char[ strlen( temp ) + 1 ];
				Q_strncpy( found, temp, strlen( temp ) + 1 );

				Q_FixSlashes( found );
				fileNames.AddToTail( found );
			}
	
			fn = g_pFullFileSystem->FindNext( fh );

		} while ( fn );

		g_pFullFileSystem->FindClose( fh );
	}

	// did we find any?
	if ( fileNames.Count() > 0 )
	{
		struct timeval tm;
		gettimeofday( &tm, NULL );
		int index = (tm.tv_usec/1000) % fileNames.Count();

		if ( fileNames.IsValidIndex( index ) && fileNames[index] )
		{
			if ( enginesound->PrecacheSound( fileNames[index], true, false ) )
			{
				m_MenuMusicName = fileNames[index];
			}
		}

		fileNames.PurgeAndDeleteElements();
	}
}

//=============================================================================
void CBlackMesaBasePanel::SetupBackgroundPresentation()
{
	if ( GetWindow( WT_MAINMENU ) )
	{
		PlayGameStartupSound();
	}
}

//=============================================================================
CBlackMesaBaseFrame *CBlackMesaBasePanel::OpenWindow( WINDOW_TYPE wt, CBlackMesaBaseFrame *caller, bool hidePrevious, KeyValues *pParameters )
{
	CBlackMesaBaseFrame *newNav = CreateWindow( wt );
	if ( !newNav )
		return NULL;

	m_ActiveWindow[ newNav->GetWindowPriority() ] = wt;

	newNav->SetVisible( false );
	newNav->AddActionSignalTarget( this );
	newNav->m_CanBeActiveWindowType = true;
	newNav->SetNavBack( caller );
	newNav->SetDataSettings( pParameters );

	if ( UI_IsDebug() && pParameters )
	{
		KeyValuesDumpAsDevMsg( pParameters, 1 );
	}

	if ( caller && hidePrevious )
	{
		caller->SetVisible( false );
	}

	if ( GetActiveWindowPriority() <= newNav->GetWindowPriority() )
	{
		newNav->InvalidateLayout( false, false );
		newNav->OnOpen();
	}

	if ( newNav->GetWindowType() == WT_MAINMENU && GetWindow( WT_MAINMENU ) )
	{
		PlayGameStartupSound();
	}

	return newNav;
}

//=============================================================================
void CBlackMesaBasePanel::OpenFrontScreen()
{
	if ( GetActiveWindowType() == WT_MAINMENU )
		return;

	CloseAllWindows();
	OpenWindow( WT_MAINMENU, NULL );
}

//=============================================================================
void CBlackMesaBasePanel::OnGameUIActivated()
{
	if ( m_DelayActivation > 0 )
		return;

	m_DelayActivation = 0;

	COM_TimestampedLog( "CBlackMesaBasePanel::OnGameUIActivated()" );

	SetVisible( true );

	if ( GetActiveWindowType() != WT_NONE )
		return;

	OpenFrontScreen();
}

//=============================================================================
void CBlackMesaBasePanel::AddFrameListener( IBaseModFrameListener *frameListener )
{
	m_FrameListeners.AddToTail( frameListener );
}

void CBlackMesaBasePanel::RemoveFrameListener( IBaseModFrameListener *frameListener )
{
	m_FrameListeners.FindAndRemove( frameListener );
}

void CBlackMesaBasePanel::RunFrameOnListeners()
{
	for ( int i = 0; i < m_FrameListeners.Count(); i++ )
	{
		m_FrameListeners[i]->RunFrame();
	}
}

//=============================================================================
void CBlackMesaBasePanel::RunFrame()
{
	GetAnimationController()->UpdateAnimations( engine->Time() );

	RunFrameOnListeners();

	if ( m_DelayActivation > 0 )
	{
		m_DelayActivation--;
		if ( !m_bLevelLoading && !m_DelayActivation )
		{
			OnGameUIActivated();
		}
	}
}

//=============================================================================
CBlackMesaBasePanel::CBlackMesaBasePanel() :
	BaseClass( NULL, "CBlackMesaBasePanel" ),
	m_bLevelLoading( false ),
	m_bLoadingFromBackgroundMap( false ),
	m_bClosingAllWindows( false ),
	m_DelayActivation( 3 ),
	m_iBackgroundImageID( -1 ),
	m_iBackgroundImageID2( -1 ),
	m_iFadeImageID( -1 ),
	m_iLogoImageID( -1 ),
	m_flFadeStartTime( 0.0f ),
	m_flFadeHoldTime( 0.0f ),
	m_flFadeOutTime( 0.0f ),
	m_ScanlineColor( 0, 0, 0, 0 ),
	m_nScanlineHeight( 0 ),
	m_nScanlineWidth( 0 ),
	m_nScanlineStartAlpha( 0 ),
	m_nScanlineEndAlpha( 0 ),
	m_MenuMusicName( "" ),
	m_flMenuMusicFadeTime( 0.0f ),
	m_nMenuMusicGuid( 0 )
{
	m_CFactoryBasePanel = this;

	MakePopup( false, false );

	SetScheme( vgui::scheme()->LoadSchemeFromFileEx( 0, "resource/gameui/gameui_scheme.res", "gameui_scheme" ) );

	for ( int k = 0; k < WPRI_COUNT; ++ k )
	{
		m_ActiveWindow[k] = WT_NONE;
	}
}
