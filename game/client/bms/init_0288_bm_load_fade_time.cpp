//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa map loading panel
//
//=============================================================================//

#include "cbase.h"
#include "bms_loadfadepanel.h"
#include "filesystem.h"
#include "utlstring.h"
#include "vgui/ISurface.h"
#include "vgui/IScheme.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

// Seconds the map picture takes to fade into the team or deathmatch menu after joining
ConVar bm_load_fade_time( "bm_load_fade_time", "1.25" );
// Name of the key in the "Images" block of maps/<map>.txt. The server reads it too, to
// show a player who just joined the info_observer_menu that matches the picture (bms_player.cpp).
ConVar bm_loading_screen_index( "bm_loading_screen_index", "0", FCVAR_HIDDEN | FCVAR_USERINFO );
ConVar bm_loading_screen_hint_title( "bm_loading_screen_hint_title", "", FCVAR_HIDDEN );
ConVar bm_loading_screen_hint_body( "bm_loading_screen_hint_body", "", FCVAR_HIDDEN );

bool CBlackMesaLoadFadePanel::IsVisible()
{
	return BaseClass::IsVisible();
}

void CBlackMesaLoadFadePanel::SetParent( vgui::VPANEL parent )
{
	BaseClass::SetParent( parent );
}

void CBlackMesaLoadFadePanel::ShowPanel( bool bShow )
{
	if ( BaseClass::IsVisible() == bShow )
		return;

	if ( bShow )
	{
		Activate();
		SetMouseInputEnabled( true );
	}
	else
	{
		SetVisible( false );
		SetMouseInputEnabled( false );
	}
}

CBlackMesaLoadFadePanel::~CBlackMesaLoadFadePanel()
{
}

void CBlackMesaLoadFadePanel::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	HScheme hScheme = scheme()->GetScheme( "ClientScheme" );
	IScheme *pClientScheme = scheme()->GetIScheme( hScheme );
	Color clrBackground = GetSchemeColor( "TransparentBlack", Color( 255, 255, 255, 255 ), pClientScheme );
	Color clrText = GetSchemeColor( "OrangeBright", Color( 255, 0, 255, 255 ), pClientScheme );

	m_pHeaderPanel->SetBgColor( clrBackground );
	m_pFooterPanel->SetBgColor( clrBackground );
	m_pHeaderPanel->SetZPos( 1 );
	m_pFooterPanel->SetZPos( 1 );
	m_pHeaderPanel->SetVisible( true );
	m_pFooterPanel->SetVisible( true );

	m_pCancelButton->SetZPos( 100 );
	m_pInfoLabel->SetZPos( 100 );
	m_pProgress->SetZPos( 100 );
	m_pMapNameLabel->SetFgColor( clrText );
	m_pMapNameLabel->SetZPos( 100 );
	m_pPlayerCountLabel->SetFgColor( clrText );
	m_pPlayerCountLabel->SetZPos( 100 );
	m_pMapDescriptionLabel->SetFgColor( clrText );
	m_pMapDescriptionLabel->SetZPos( 100 );
	m_pTipHeaderLabel->SetFgColor( clrText );
	m_pTipHeaderLabel->SetZPos( 100 );
	m_pTipDescriptionLabel->SetFgColor( clrText );
	m_pTipDescriptionLabel->SetZPos( 100 );
	m_pGametypeLabel->SetFgColor( clrText );
}

void CBlackMesaLoadFadePanel::OnThink()
{
	BaseClass::OnThink();
	SetAlpha( 255 );
}

void CBlackMesaLoadFadePanel::PerformLayout()
{
	MoveToCenterOfScreen();
	BaseClass::PerformLayout();
}

// Not called: LoadMapInfo() uses its own copy, GetAspectSuffix()
const char *GetLoadingScreenImageSuffix()
{
	int wide, tall;
	surface()->GetScreenSize( wide, tall );
	float flAspect = (float)wide / (float)tall;
	if ( flAspect >= 1.7f && flAspect <= 1.9f )
		return "_widescreen";
	if ( flAspect >= 1.5f && flAspect < 1.7f )
		return "_widescreen_16_10";
	return "";
}

void CBlackMesaLoadFadePanel::ShowLoadingProgress()
{
	BaseClass::Activate();
	m_pProgress->SetVisible( true );
	m_pInfoLabel->SetVisible( true );
	m_pInfoLabel->SetText( "#LoadingProgress_SignonData" );
	m_pCancelButton->SetText( "#GameUI_Cancel" );
	m_pCancelButton->SetCommand( "Cancel" );
}

float CBlackMesaLoadFadePanel::GetLoadFadeTime()
{
	return bm_load_fade_time.GetFloat();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CBlackMesaLoadFadePanel::CBlackMesaLoadFadePanel( vgui::Panel *pParent, const char *pName, const char *pResFile ) : Frame( pParent, pName )
{
	SetScheme( "ClientScheme" );
	SetDeleteSelfOnClose( true );

	int wide, tall;
	surface()->GetScreenSize( wide, tall );
	SetSize( wide, tall );
	SetTitle( "", true );

	m_pHeaderPanel = new Panel( this, "BlackMesaHeaderPanel" );
	m_pFooterPanel = new Panel( this, "BlackMesaFooterPanel" );
	m_pLogo = new ImagePanel( this, "BlackMesaLogo" );
	m_pMapImage = new ImagePanel( this, "BlackMesaLoadingDialogMapImage" );
	m_pMapNameLabel = new Label( this, "BlackMesaFooterMapNameLabel", "N/A" );
	m_pPlayerCountLabel = new Label( this, "BlackMesaFooterMapPlayerCountLabel", "N/A" );
	m_pMapDescriptionLabel = new Label( this, "BlackMesaFooterMapDescriptionLabel", "N/A" );
	m_pTipHeaderLabel = new Label( this, "BlackMesaFooterTipHeaderLabel", "N/A" );
	m_pTipDescriptionLabel = new Label( this, "BlackMesaFooterTipDescriptionLabel", "N/A" );
	m_pProgress = new ProgressBar( this, "Progress" );
	m_pInfoLabel = new Label( this, "InfoLabel", "#LoadingProgress_SignonData" );
	m_pCancelButton = new Button( this, "CancelButton", "#GameUI_Cancel" );
	m_pGametypeLabel = new Label( this, "BlackMesaGametypeLabel", "" );

	SetMinimizeButtonVisible( false );
	SetMaximizeButtonVisible( false );
	SetCloseButtonVisible( false );
	SetSizeable( false );
	SetMoveable( false );
	SetProportional( true );
	SetTitleBarVisible( false );
	SetPaintBackgroundEnabled( false );

	m_pInfoLabel->SetBounds( 20, 32, 392, 24 );
	m_pProgress->SetBounds( 20, 64, 300, 24 );
	m_pCancelButton->SetBounds( 330, 64, 72, 24 );

	LoadControlSettings( pResFile );

	m_pProgress->SetProgress( 1.0f );

	m_bHasMapInfo = false;
	m_bFirstUpdate = true;
}

const char *CBlackMesaLoadFadePanel::GetRandomKeyName( KeyValues *pKV )
{
	if ( !pKV )
		return NULL;

	CUtlVector< const char * > names;
	for ( KeyValues *pSub = pKV->GetFirstSubKey(); pSub; pSub = pSub->GetNextKey() )
		names.AddToTail( pSub->GetName() );

	// Reads out of bounds if the block is empty
	return names[ RandomInt( 0, names.Count() - 1 ) ];
}

// 16:9 screens load <image>_widescreen, 16:10 ones <image>_widescreen_16_10, everything else (4:3, ultrawide)
// the plain name
static inline const char *GetAspectSuffix()
{
	int wide, tall;
	surface()->GetScreenSize( wide, tall );
	float flAspect = (float)wide / (float)tall;
	if ( flAspect >= 1.7f && flAspect <= 1.9f )
		return "_widescreen";
	else if ( flAspect >= 1.5f && flAspect < 1.7f )
		return "_widescreen_16_10";
	return "";
}

void CBlackMesaLoadFadePanel::LoadMapInfo( const char *pszMapName )
{
	m_bHasMapInfo = false;
	if ( !pszMapName )
		return;

	KeyValues *pKV = new KeyValues( "LoadingScreenData" );
	InvalidateLayout( true, true );

	// Optional file next to the map. Keys: "name", "players", "Images" (index -> material) and "Descriptions" (one
	// is picked at random). Without the file only the progress bar is shown.
	CUtlString strFile = CUtlString( "" ) + "maps/" + pszMapName + ".txt";
	if ( pKV && pKV->LoadFromFile( g_pFullFileSystem, strFile.Get(), NULL, true ) )
	{
		DevMsg( 1, "[GAMEUI]: Loading map information for %s\n", pszMapName );
		m_bHasMapInfo = true;

		const char *pszName = pKV->GetString( "name", pszMapName );
		m_pMapNameLabel->SetText( pszName );
		m_pMapNameLabel->SetEnabled( true );
		m_pMapNameLabel->SetVisible( true );

		const char *pszPlayers = pKV->GetString( "players", "32" );
		m_pPlayerCountLabel->SetText( pszPlayers );
		m_pPlayerCountLabel->SetVisible( true );

		KeyValues *pImages = pKV->FindKey( "Images" );
		if ( pImages )
		{
			KeyValues *pImage = pImages->FindKey( bm_loading_screen_index.GetString() );
			if ( pImage )
			{
				const char *pszImage = pImage->GetString();
				if ( pszImage )
				{
					CUtlString strImage = CUtlString( "" ) + pszImage + GetAspectSuffix();
					m_pMapImage->SetImage( strImage.Get() );
					m_pMapImage->SetVisible( true );
				}
			}

			// Descriptions are only read when the file has an "Images" block
			KeyValues *pDescriptions = pKV->FindKey( "Descriptions" );
			if ( pDescriptions )
			{
				const char *pszKey = GetRandomKeyName( pDescriptions );
				KeyValues *pDescription = pDescriptions->FindKey( pszKey );
				if ( pDescription )
				{
					const char *pszDescription = pDescription->GetString();
					if ( pszDescription )
					{
						m_pMapDescriptionLabel->SetText( pszDescription );
						m_pMapDescriptionLabel->SetWrap( true );
						m_pMapDescriptionLabel->SetVisible( true );
					}
				}
			}
		}

		m_pTipHeaderLabel->SetText( bm_loading_screen_hint_title.GetString() );
		m_pTipDescriptionLabel->SetWrap( true );
		m_pTipHeaderLabel->SetVisible( true );

		m_pTipDescriptionLabel->SetText( bm_loading_screen_hint_body.GetString() );
		m_pTipDescriptionLabel->SetWrap( true );
		m_pTipDescriptionLabel->SetVisible( true );

		pKV->deleteThis();
	}
}

void CBlackMesaLoadFadePanel::Update()
{
	if ( !m_bFirstUpdate )
		return;

	char szMapName[96];
	V_FileBase( engine->GetLevelName(), szMapName, sizeof( szMapName ) );
	m_flStartTime = gpGlobals->curtime;
	LoadMapInfo( szMapName );

	m_pMapImage->SetAlpha( 255 );
	m_pProgress->SetAlpha( 255 );
	m_pInfoLabel->SetAlpha( 255 );
	m_pCancelButton->SetAlpha( 255 );
	m_pTipHeaderLabel->SetAlpha( 255 );
	m_pTipDescriptionLabel->SetAlpha( 255 );
	m_pFooterPanel->SetAlpha( 255 );
	m_pMapNameLabel->SetAlpha( 255 );
	m_pPlayerCountLabel->SetAlpha( 255 );
	m_pMapDescriptionLabel->SetAlpha( 255 );

	m_pMapImage->SetVisible( m_bHasMapInfo );
	m_pTipHeaderLabel->SetVisible( m_bHasMapInfo );
	m_pTipDescriptionLabel->SetVisible( m_bHasMapInfo );
	m_pMapNameLabel->SetVisible( m_bHasMapInfo );
	m_pPlayerCountLabel->SetVisible( m_bHasMapInfo );
	m_pMapDescriptionLabel->SetVisible( m_bHasMapInfo );
	m_pProgress->SetVisible( true );
	m_pInfoLabel->SetVisible( true );
	m_pCancelButton->SetVisible( true );
	m_pFooterPanel->SetVisible( true );

	m_pGametypeLabel->SetAlpha( 0 );
	m_pGametypeLabel->SetVisible( false );
}

#if defined( LINUX ) && !defined( PLATFORM_64BITS )
static_assert( sizeof( vgui::Frame ) == 0x220, "IViewPortPanel is at +0x220 in retail" );
#endif
