//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Crowbar's startup screen (resource/startup_screen.res), drawn by
//          CVideoMode_Common::DrawStartupGraphic before the classic startup image.
//
//=============================================================================//

#include "tier0/basetypes.h"
#include "mathlib/mathlib.h"
#include "KeyValues.h"
#include "filesystem.h"
#include "common.h"
#include "tier1/strtools.h"
#include "tier1/utlvector.h"
#include "tier1/utldict.h"
#include "tier2/tier2.h"
#include "tier3/tier3.h"
#include "materialsystem/imaterialsystem.h"
#include "VGuiMatSurface/IMatSystemSurface.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static const char *STARTUP_SCREEN_FILE = "resource/startup_screen.res";
#define STARTUP_SCREEN_BASE_TALL	1080.0f
#define STARTUP_SCREEN_MAX_LINES	64

static CUtlDict< int, int > s_StartupScreenTextures;

struct StartupScreenLine_t
{
	int m_nStart;
	int m_nLength;
	int m_nWide;
};

#ifdef BMS_WIN32
// VC12 orders these file-local helpers by name. Retail groups the layout
// calculations before the render passes, then checks loose files before Draw.
#define GetLayerAnchor ComputeLayerAnchor
#define GetLayerColor ComputeLayerColor
#define MeasureTextWidth GetTextWidth
#define DrawImageLayer RenderImageLayer
#define DrawStartupScreenLayers RenderLayers
#define DrawRectLayer RenderRectLayer
#define DrawTextLayer RenderTextLayer
#define StartupScreen_HasLooseFiles StartupScreen_CheckLooseFiles
#endif

//-----------------------------------------------------------------------------
// Purpose: Anchor factors (0.0, 0.5, 1.0) from layer anchor string
//-----------------------------------------------------------------------------
static void GetLayerAnchor( KeyValues *pLayer, float *pAnchorX, float *pAnchorY )
{
	const char *pszAnchor = pLayer->GetString( "anchor", "topleft" );

	*pAnchorX = V_stristr( pszAnchor, "left" ) ? 0.0f : ( V_stristr( pszAnchor, "right" ) ? 1.0f : 0.5f );
	*pAnchorY = V_stristr( pszAnchor, "top" ) ? 0.0f : ( V_stristr( pszAnchor, "bottom" ) ? 1.0f : 0.5f );
}

//-----------------------------------------------------------------------------
// Purpose: Color of a layer
//-----------------------------------------------------------------------------
static Color GetLayerColor( KeyValues *pLayer )
{
	int r = 255, g = 255, b = 255, a = 255;
	sscanf( pLayer->GetString( "color", "255 255 255 255" ), "%d %d %d %d", &r, &g, &b, &a );
	return Color( r, g, b, a );
}

//-----------------------------------------------------------------------------
// Purpose: Creates a font for a text layer
//-----------------------------------------------------------------------------
static vgui::HFont CreateLayerFont( KeyValues *pLayer, float flScale )
{
	const char *pszFont = pLayer->GetString( "font", "" );
	const char *pszFontFile = pLayer->GetString( "fontfile", "" );
	if ( pszFontFile[0] && !g_pMatSystemSurface->AddCustomFontFile( pszFont, pszFontFile ) )
	{
		Warning( "%s: could not add font file %s\n", STARTUP_SCREEN_FILE, pszFontFile );
	}

	int nTall = Max( 1, RoundFloatToInt( pLayer->GetFloat( "tall", 18.0f ) * flScale ) );
	vgui::HFont hFont = g_pMatSystemSurface->CreateFont();
	g_pMatSystemSurface->SetFontGlyphSet( hFont, pszFont, nTall, pLayer->GetInt( "weight", 0 ), 0, 0, vgui::ISurface::FONTFLAG_ANTIALIAS );
	return hFont;
}

//-----------------------------------------------------------------------------
// Purpose: Position of a layer from its anchor and its x/y offsets
//-----------------------------------------------------------------------------
static void GetLayerPosition( KeyValues *pLayer, int nScreenWide, int nScreenTall, float flScale, int nWide, int nTall, int *pX, int *pY )
{
	float flAnchorX, flAnchorY;
	GetLayerAnchor( pLayer, &flAnchorX, &flAnchorY );

	*pX = RoundFloatToInt( pLayer->GetFloat( "x" ) * flScale + ( nScreenWide - nWide ) * flAnchorX );
	*pY = RoundFloatToInt( pLayer->GetFloat( "y" ) * flScale + ( nScreenTall - nTall ) * flAnchorY );
}

//-----------------------------------------------------------------------------
// Purpose: Measures width of a substring in pixels
//-----------------------------------------------------------------------------
static int MeasureTextWidth( vgui::HFont hFont, const wchar_t *pText, int nLength )
{
	wchar_t szLine[4096];
	V_wcsncpy( szLine, pText, ( nLength + 1 ) * sizeof( wchar_t ) );
	int nLineWide, nLineTall;
	g_pMatSystemSurface->GetTextSize( hFont, szLine, nLineWide, nLineTall );
	return nLineWide;
}

//-----------------------------------------------------------------------------
// Purpose: Word-wraps text into lines and measures each line width
//-----------------------------------------------------------------------------
static int WrapText( vgui::HFont hFont, const wchar_t *pszText, int nWrap, StartupScreenLine_t *pLines, int nMaxLines )
{
	int nLines = 0;
	int nLineStart = 0;
	int nLastSpace = -1;
	for ( int i = 0; nLines < nMaxLines; i++ )
	{
		wchar_t ch = pszText[i];
		if ( ch != L' ' && ch != L'\n' && ch != 0 )
			continue;

		if ( nWrap > 0 && nLastSpace >= 0 )
		{
			if ( MeasureTextWidth( hFont, &pszText[nLineStart], i - nLineStart ) > nWrap )
			{
				pLines[nLines].m_nStart = nLineStart;
				pLines[nLines].m_nLength = nLastSpace - nLineStart;
				nLines++;
				nLineStart = nLastSpace + 1;
				if ( nLines == nMaxLines )
					break;
			}
		}

		nLastSpace = i;
		if ( ch == L' ' )
			continue;

		pLines[nLines].m_nStart = nLineStart;
		pLines[nLines].m_nLength = i - nLineStart;
		nLines++;
		if ( ch == 0 )
			break;

		nLineStart = i + 1;
		nLastSpace = -1;
	}

	for ( int i = 0; i < nLines; i++ )
	{
		pLines[i].m_nWide = MeasureTextWidth( hFont, &pszText[pLines[i].m_nStart], pLines[i].m_nLength );
	}

	return nLines;
}

//-----------------------------------------------------------------------------
// Purpose: Is the file a loose file in the game directory?
//-----------------------------------------------------------------------------
#ifdef BMS_WIN32
static FORCEINLINE bool IsPathInGameDirectory( char *szFullPath )
{
	char szGameDir[MAX_PATH];
	V_strncpy( szGameDir, com_gamedir, sizeof( szGameDir ) );
	V_FixSlashes( szGameDir );
	V_StripTrailingSlash( szGameDir );
	V_FixSlashes( szFullPath );

	int nLen = V_strlen( szGameDir );
	return nLen > 0 && !V_strnicmp( szFullPath, szGameDir, nLen ) && ( szFullPath[nLen] == '\\' || szFullPath[nLen] == '/' );
}
#endif

static bool IsFileInGameDirectory( const char *pszFile )
{
#ifdef _MSC_VER
	if ( !g_pFullFileSystem->FileExists( pszFile, "GAME" ) )
		return false;
#endif

	char szFullPath[MAX_PATH];
	if ( !g_pFullFileSystem->RelativePathToFullPath( pszFile, "GAME", szFullPath, sizeof( szFullPath ) ) )
		return false;

#ifdef BMS_WIN32
	return IsPathInGameDirectory( szFullPath );
#else
	char szGameDir[MAX_PATH];
	V_strncpy( szGameDir, com_gamedir, sizeof( szGameDir ) );
	V_FixSlashes( szGameDir );
	V_StripTrailingSlash( szGameDir );
	V_FixSlashes( szFullPath );

	int nLen = V_strlen( szGameDir );
	return nLen > 0 && !V_strnicmp( szFullPath, szGameDir, nLen ) && ( szFullPath[nLen] == '\\' || szFullPath[nLen] == '/' );
#endif
}

//-----------------------------------------------------------------------------
// Purpose: Draws a filled rectangle layer
//-----------------------------------------------------------------------------
static void DrawRectLayer( KeyValues *pLayer, int nScreenWide, int nScreenTall, float flScale )
{
	int x = 0, y = 0;
	int nWide = nScreenWide;
	int nTall = nScreenTall;
	if ( !pLayer->GetBool( "fill" ) )
	{
		nWide = RoundFloatToInt( pLayer->GetFloat( "wide" ) * flScale );
		nTall = RoundFloatToInt( pLayer->GetFloat( "tall" ) * flScale );
		GetLayerPosition( pLayer, nScreenWide, nScreenTall, flScale, nWide, nTall, &x, &y );
	}
	g_pMatSystemSurface->DrawSetColor( GetLayerColor( pLayer ) );
	g_pMatSystemSurface->DrawFilledRect( x, y, x + nWide, y + nTall );
}

//-----------------------------------------------------------------------------
// Purpose: Draws an image layer
//-----------------------------------------------------------------------------
static void DrawImageLayer( KeyValues *pLayer, int nScreenWide, int nScreenTall, float flScale )
{
	const char *pszImage = pLayer->GetString( "image", "" );

	int nTextureID;
	int nIndex = s_StartupScreenTextures.Find( pszImage );
	if ( s_StartupScreenTextures.IsValidIndex( nIndex ) )
	{
		nTextureID = s_StartupScreenTextures[nIndex];
	}
	else
	{
		char szMaterial[MAX_PATH];
		V_snprintf( szMaterial, sizeof( szMaterial ), "materials/%s.vmt", pszImage );
		if ( !g_pFullFileSystem->FileExists( szMaterial, "GAME" ) )
		{
			Warning( "%s: no material %s for layer \"%s\"\n", STARTUP_SCREEN_FILE, szMaterial, pLayer->GetName() );
			nTextureID = -1;
		}
		else
		{
			nTextureID = g_pMatSystemSurface->CreateNewTextureID();
			g_pMatSystemSurface->DrawSetTextureFile( nTextureID, pszImage, true, false );
		}
		s_StartupScreenTextures.Insert( pszImage, nTextureID );
	}

	if ( nTextureID == -1 )
		return;

	int nTextureWide, nTextureTall;
	g_pMatSystemSurface->DrawGetTextureSize( nTextureID, nTextureWide, nTextureTall );
	if ( nTextureWide <= 0 || nTextureTall <= 0 )
		return;

	float flWide = pLayer->GetFloat( "wide", -1.0f );
	float flTall = pLayer->GetFloat( "tall", -1.0f );
	if ( flWide < 0.0f && flTall < 0.0f )
	{
		flWide = nTextureWide;
		flTall = nTextureTall;
	}
	else if ( flWide < 0.0f )
	{
		flWide = nTextureWide * flTall / nTextureTall;
	}
	else if ( flTall < 0.0f )
	{
		flTall = nTextureTall * flWide / nTextureWide;
	}

	int nWide = RoundFloatToInt( flWide * flScale );
	int nTall = RoundFloatToInt( flTall * flScale );
	int x, y;
	GetLayerPosition( pLayer, nScreenWide, nScreenTall, flScale, nWide, nTall, &x, &y );
	g_pMatSystemSurface->DrawSetColor( GetLayerColor( pLayer ) );
	g_pMatSystemSurface->DrawSetTexture( nTextureID );
	g_pMatSystemSurface->DrawTexturedRect( x, y, x + nWide, y + nTall );
}

//-----------------------------------------------------------------------------
// Purpose: Draws a word-wrapped text layer
//-----------------------------------------------------------------------------
static void DrawTextLayer( KeyValues *pLayer, vgui::HFont hFont, int nScreenWide, int nScreenTall, float flScale )
{
	wchar_t szText[4096];
	V_UTF8ToUnicode( pLayer->GetString( "text", "" ), szText, sizeof( szText ) );

	int nWrap = RoundFloatToInt( pLayer->GetFloat( "wrap" ) * flScale );
	if ( nWrap > 0 )
	{
		nWrap = Min( nWrap, nScreenWide - 2 * RoundFloatToInt( 32.0f * flScale ) );
	}

	StartupScreenLine_t lines[STARTUP_SCREEN_MAX_LINES];
	int nLines = WrapText( hFont, szText, nWrap, lines, STARTUP_SCREEN_MAX_LINES );
	if ( !nLines )
		return;

	int nFontTall = g_pMatSystemSurface->GetFontTall( hFont );
	float flLineHeight;
	if ( pLayer->GetFloat( "lineheight" ) > 0.0f )
	{
		flLineHeight = pLayer->GetFloat( "lineheight" ) * flScale;
	}
	else
	{
		flLineHeight = nFontTall;
	}

	int nMaxWide = 0;
	for ( int i = 0; i < nLines; i++ )
	{
		nMaxWide = Max( nMaxWide, lines[i].m_nWide );
	}

#ifdef BMS_WIN32
	const int nTall = nFontTall + RoundFloatToInt( ( nLines - 1 ) * flLineHeight );
	int x, y;
	GetLayerPosition( pLayer, nScreenWide, nScreenTall, flScale, nMaxWide, nTall, &x, &y );
#else
	int x, y;
	GetLayerPosition( pLayer, nScreenWide, nScreenTall, flScale, nMaxWide, nFontTall + RoundFloatToInt( ( nLines - 1 ) * flLineHeight ), &x, &y );
#endif

	const char *pszAlign = pLayer->GetString( "align", "left" );
	float flAlign = !V_stricmp( pszAlign, "center" ) ? 0.5f : ( !V_stricmp( pszAlign, "right" ) ? 1.0f : 0.0f );

	g_pMatSystemSurface->DrawSetTextFont( hFont );
	g_pMatSystemSurface->DrawSetTextColor( GetLayerColor( pLayer ) );
	for ( int i = 0; i < nLines; i++ )
	{
		g_pMatSystemSurface->DrawSetTextPos( x + RoundFloatToInt( ( nMaxWide - lines[i].m_nWide ) * flAlign ), y + RoundFloatToInt( i * flLineHeight ) );
		g_pMatSystemSurface->DrawPrintText( &szText[lines[i].m_nStart], lines[i].m_nLength );
	}
	g_pMatSystemSurface->DrawFlushText();
}

//-----------------------------------------------------------------------------
// Purpose: Draws all layers of the startup screen
//-----------------------------------------------------------------------------
static void DrawStartupScreenLayers( KeyValues *pKV, const CUtlVector< vgui::HFont > &fonts, int nWidth, int nHeight )
{
	float flScale = nHeight / STARTUP_SCREEN_BASE_TALL;

	CMatRenderContextPtr pDrawContext( g_pMaterialSystem );
	pDrawContext->MatrixMode( MATERIAL_PROJECTION );
	pDrawContext->PushMatrix();
	pDrawContext->LoadIdentity();
	pDrawContext->Scale( 1, -1, 1 );
	pDrawContext->Ortho( 0.5f, 0.5f, nWidth + 0.5f, nHeight + 0.5f, -1.0f, 1.0f );
	pDrawContext->MatrixMode( MATERIAL_MODEL );
	pDrawContext->PushMatrix();
	pDrawContext->LoadIdentity();
	pDrawContext->MatrixMode( MATERIAL_VIEW );
	pDrawContext->PushMatrix();
	pDrawContext->LoadIdentity();

	g_pMatSystemSurface->DisableClipping( true );
	g_pMatSystemSurface->DrawSetAlphaMultiplier( 1.0f );

	int nLayer = 0;
	for ( KeyValues *pLayer = pKV->GetFirstTrueSubKey(); pLayer; pLayer = pLayer->GetNextTrueSubKey(), nLayer++ )
	{
		const char *pszType = pLayer->GetString( "type", "" );
		if ( !V_stricmp( pszType, "rect" ) )
		{
			DrawRectLayer( pLayer, nWidth, nHeight, flScale );
		}
		else if ( !V_stricmp( pszType, "image" ) )
		{
			DrawImageLayer( pLayer, nWidth, nHeight, flScale );
		}
		else if ( !V_stricmp( pszType, "text" ) )
		{
			DrawTextLayer( pLayer, fonts[nLayer], nWidth, nHeight, flScale );
		}
	}

	g_pMatSystemSurface->DrawFlushText();

	pDrawContext->MatrixMode( MATERIAL_PROJECTION );
	pDrawContext->PopMatrix();
	pDrawContext->MatrixMode( MATERIAL_MODEL );
	pDrawContext->PopMatrix();
	pDrawContext->MatrixMode( MATERIAL_VIEW );
	pDrawContext->PopMatrix();
}

//-----------------------------------------------------------------------------
// Purpose: Was the startup screen or one of its images replaced by loose files?
//          Then the classic startup image is used.
//-----------------------------------------------------------------------------
#ifndef _MSC_VER
static bool IsLooseFileInGameDir( const char *pszFile )
{
	return g_pFullFileSystem->FileExists( pszFile, "GAME" ) && IsFileInGameDirectory( pszFile );
}
#endif

static bool StartupScreen_HasLooseFiles( KeyValues *pKV )
{
#ifdef _MSC_VER
	if ( IsFileInGameDirectory( STARTUP_SCREEN_FILE ) )
		return false;
#else
	if ( IsLooseFileInGameDir( STARTUP_SCREEN_FILE ) )
		return false;
#endif

	for ( KeyValues *pLayer = pKV->GetFirstTrueSubKey(); pLayer; pLayer = pLayer->GetNextTrueSubKey() )
	{
		if ( V_stricmp( pLayer->GetString( "type", "" ), "image" ) )
			continue;

		char szMaterial[MAX_PATH];
		V_snprintf( szMaterial, sizeof( szMaterial ), "materials/%s.vmt", pLayer->GetString( "image", "" ) );
		char szTexture[MAX_PATH];
		V_snprintf( szTexture, sizeof( szTexture ), "materials/%s.vtf", pLayer->GetString( "image", "" ) );

#if defined( BMS_WIN32 )
		char szFullPath[MAX_PATH];
		if ( g_pFullFileSystem->FileExists( szMaterial, "GAME" ) &&
			g_pFullFileSystem->RelativePathToFullPath( szMaterial, "GAME", szFullPath, sizeof( szFullPath ) ) &&
			IsPathInGameDirectory( szFullPath ) )
			return false;
		if ( IsFileInGameDirectory( szTexture ) )
			return false;
#elif defined( _MSC_VER )
		if ( IsFileInGameDirectory( szMaterial ) )
			return false;
		if ( IsFileInGameDirectory( szTexture ) )
			return false;
#else
		if ( IsLooseFileInGameDir( szMaterial ) || IsLooseFileInGameDir( szTexture ) )
			return false;
#endif
	}

#if defined( BMS_WIN32 )
	return IsFileInGameDirectory( "materials/console/startup.vtf" ) ||
		IsFileInGameDirectory( "materials/console/startup_widescreen.vtf" ) ||
		IsFileInGameDirectory( "materials/console/startup_widescreen_16_10.vtf" );
#elif defined( _MSC_VER )
	if ( IsFileInGameDirectory( "materials/console/startup.vtf" ) )
		return true;
	if ( IsFileInGameDirectory( "materials/console/startup_widescreen.vtf" ) )
		return true;
	if ( IsFileInGameDirectory( "materials/console/startup_widescreen_16_10.vtf" ) )
		return true;
#else
	if ( IsLooseFileInGameDir( "materials/console/startup.vtf" ) )
		return true;
	if ( IsLooseFileInGameDir( "materials/console/startup_widescreen.vtf" ) )
		return true;
	if ( g_pFullFileSystem->FileExists( "materials/console/startup_widescreen_16_10.vtf", "GAME" ) )
		return IsFileInGameDirectory( "materials/console/startup_widescreen_16_10.vtf" );
#endif
	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Draws the startup screen; returns false to use the classic startup image
//-----------------------------------------------------------------------------
bool StartupScreen_Draw( int nWidth, int nHeight )
{
	if ( !g_pMatSystemSurface )
		return false;

	KeyValues *pKV = new KeyValues( "StartupScreen" );
	pKV->UsesEscapeSequences( true );
	if ( !pKV->LoadFromFile( g_pFullFileSystem, STARTUP_SCREEN_FILE, "GAME" ) || pKV->GetBool( "startupimage" ) || StartupScreen_HasLooseFiles( pKV ) )
	{
		pKV->deleteThis();
		return false;
	}

	float flScale = nHeight / STARTUP_SCREEN_BASE_TALL;

	if ( nHeight <= pKV->GetInt( "smallscreen_tall", 900 ) )
	{
		for ( KeyValues *pLayer = pKV->GetFirstTrueSubKey(); pLayer; pLayer = pLayer->GetNextTrueSubKey() )
		{
			KeyValues *pSmallScreen = pLayer->FindKey( "smallscreen" );
			if ( !pSmallScreen )
				continue;

			for ( KeyValues *pValue = pSmallScreen->GetFirstValue(); pValue; pValue = pValue->GetNextValue() )
			{
				pLayer->SetString( pValue->GetName(), pValue->GetString() );
			}
		}
	}

	CUtlVector< vgui::HFont > fonts;
	for ( KeyValues *pLayer = pKV->GetFirstTrueSubKey(); pLayer; pLayer = pLayer->GetNextTrueSubKey() )
	{
		vgui::HFont hFont;
		if ( !V_stricmp( pLayer->GetString( "type", "" ), "text" ) )
			hFont = CreateLayerFont( pLayer, flScale );
		else
			hFont = 0;
		fonts.AddToTail( hFont );
	}

	CMatRenderContextPtr pRenderContext( g_pMaterialSystem );
	pRenderContext->Viewport( 0, 0, nWidth, nHeight );
	pRenderContext->DepthRange( 0, 1 );
	pRenderContext->SetToneMappingScaleLinear( Vector( 1, 1, 1 ) );

	// Make sure we clear both front & back buffer.
	for ( int nBuffer = 0; nBuffer < 2; nBuffer++ )
	{
		pRenderContext->ClearColor3ub( 0, 0, 0 );
		pRenderContext->ClearBuffers( true, true, true );

		DrawStartupScreenLayers( pKV, fonts, nWidth, nHeight );

		g_pMaterialSystem->SwapBuffers();
	}

	for ( int i = 0; i < s_StartupScreenTextures.MaxElement(); i++ )
	{
		if ( s_StartupScreenTextures.IsValidIndex( i ) && s_StartupScreenTextures[i] != -1 )
		{
			g_pMatSystemSurface->DestroyTextureID( s_StartupScreenTextures[i] );
		}
	}
	s_StartupScreenTextures.RemoveAll();

	pKV->deleteThis();
	return true;
}
