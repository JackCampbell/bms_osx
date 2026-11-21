//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa: list of subscribed workshop addons
//
//=============================================================================//

#include "AddonDialog.h"

#include <vgui/ISurface.h>
#include <vgui_controls/ListPanel.h>
#include <vgui_controls/ImagePanel.h>
#include <vgui_controls/Label.h>
#include <KeyValues.h>
#include "tier1/utlstring.h"
#include "mathlib/mathlib.h"
#include "imageutils.h"

#include "EngineInterface.h"
#include "bms_steamoverlay.h"
#include "steam/isteamugc.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

// The engine's workshop interface (IVEngineClient::GetWorkshop)
class IWorkshop
{
public:
	virtual void GetSubscribedAddons( CUtlVector< SteamUGCDetails_t > &addons ) = 0;
};

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CAddonDialog::CAddonDialog( vgui::Panel *parent ) : BaseClass( parent, "AddonDialog" )
{
	SetDeleteSelfOnClose( true );
	m_pFileList = NULL;
	m_nPreviewTextureID = -1;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CAddonDialog::PaintBackground()
{
	BaseClass::PaintBackground();

	int x, y, wide, tall;
	m_pPreviewImage->GetPos( x, y );
	m_pPreviewImage->GetSize( wide, tall );

	if ( m_nPreviewTextureID != -1 && m_pFileList->GetItemCount() )
	{
		surface()->DrawSetTexture( m_nPreviewTextureID );
		surface()->DrawSetColor( 255, 255, 255, 255 );
		surface()->DrawTexturedRect( x, y, x + wide, y + tall );
		return;
	}

	surface()->DrawSetTexture( -1 );
	surface()->DrawSetColor( 0, 0, 0, 255 );
	surface()->DrawFilledRect( x, y, x + wide, y + tall );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CAddonDialog::AddItemByFileID( const PublishedFileId_t &nFileID )
{
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CAddonDialog::RemoveItemByFileID( const PublishedFileId_t &nFileID )
{
	for ( int i = m_pFileList->FirstItem(); i != m_pFileList->InvalidItemID(); i = m_pFileList->NextItem( i ) )
	{
		KeyValues *kv = m_pFileList->GetItem( i );
		if ( kv->GetUint64( "fileid" ) == nFileID )
		{
			int nRow = m_pFileList->GetItemCurrentRow( i );
			nRow = clamp( nRow, 0, m_pFileList->GetItemCount() - 2 );
			m_pFileList->RemoveItem( i );
			if ( m_pFileList->GetItemCount() )
			{
				int nNewItemID = m_pFileList->GetItemIDFromRow( nRow );
				m_pFileList->AddSelectedItem( nNewItemID );
			}
			else
			{
				ClearItemInfo();
			}
			return;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CAddonDialog::OnWorkshopEvent( KeyValues *pEvent )
{
	const char *pszEvent = pEvent->GetName();
	if ( !V_stricmp( "PublishedFile_Subscribed", pszEvent ) )
	{
		AddItemByFileID( pEvent->GetUint64( "publishedFileID" ) );
	}
	else if ( !V_stricmp( "PublishedFile_Unsubscribed", pszEvent ) )
	{
		RemoveItemByFileID( pEvent->GetUint64( "publishedFileID" ) );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CAddonDialog::ClearItemInfo()
{
	m_pAuthorLabel->SetText( "" );
	m_pItemNameLabel->SetText( "" );
	m_pDescriptionLabel->SetText( "" );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CAddonDialog::LoadPreviewImage( const char *pszFile )
{
	char szPath[MAX_PATH];
	V_MakeAbsolutePath( szPath, sizeof( szPath ), "" );
	V_ComposeFileName( szPath, "bms", szPath, sizeof( szPath ) );
	V_ComposeFileName( szPath, pszFile, szPath, sizeof( szPath ) );

	int nWide, nTall;
	ConversionErrorType nError;
	unsigned char *pImage = ImgUtl_ReadPNGAsRGBA( szPath, nWide, nTall, nError );
	if ( nError == CE_SUCCESS )
	{
		surface()->DrawSetTextureRGBAEx( m_nPreviewTextureID, pImage, nWide, nTall, IMAGE_FORMAT_RGBA8888 );
		free( pImage );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CAddonDialog::OnItemSelected()
{
	int nItemID = m_pFileList->GetSelectedItem( 0 );
	if ( nItemID == -1 )
	{
		ClearItemInfo();
		return;
	}

	KeyValues *kv = m_pFileList->GetItem( nItemID );
	const char *pszAuthor = kv->GetString( "author" );
	const char *pszName = kv->GetString( "name" );
	const char *pszDescription = kv->GetString( "description" );
	const char *pszPreview = kv->GetString( "preview" );

	CUtlString strAuthor;
	strAuthor.Format( "By %s", pszAuthor );
	m_pAuthorLabel->SetText( strAuthor.Get() );
	m_pItemNameLabel->SetText( pszName );
	m_pDescriptionLabel->SetText( pszDescription );
	LoadPreviewImage( pszPreview );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CAddonDialog::ViewInWorkshop( const PublishedFileId_t &nFileID )
{
	if ( steamapicontext && steamapicontext->SteamUser() && steamapicontext->SteamUtils() && steamapicontext->SteamFriends() && steamapicontext->SteamUtils()->IsOverlayEnabled() )
	{
		EUniverse eUniverse = BMS_GetSteamUniverse();
		if ( eUniverse != k_EUniverseInvalid )
		{
			const char *pszPrefix = ( eUniverse == k_EUniverseBeta ) ? "beta" : "www";
			char szURL[MAX_PATH];
			V_snprintf( szURL, sizeof( szURL ), "http://%s.steamcommunity.com/sharedfiles/filedetails/?id=%llu", pszPrefix, nFileID );
			steamapicontext->SteamFriends()->ActivateGameOverlayToWebPage( szURL );
			return true;
		}
	}
	return false;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CAddonDialog::OnCommand( const char *command )
{
	if ( !V_stricmp( command, "ViewInWorkshop" ) )
	{
		int nItemID = m_pFileList->GetSelectedItem( 0 );
		if ( nItemID != -1 )
		{
			KeyValues *kv = m_pFileList->GetItem( nItemID );
			PublishedFileId_t nFileID = kv->GetUint64( "fileid" );
			if ( nFileID )
			{
				ViewInWorkshop( nFileID );
			}
		}
	}
	else
	{
		BaseClass::OnCommand( command );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CAddonDialog::RefreshAddonList()
{
	CUtlVector< SteamUGCDetails_t > addons;
	engine->GetWorkshop()->GetSubscribedAddons( addons );

	for ( const SteamUGCDetails_t &details : addons )
	{
		CSteamID steamIDOwner( (uint32)details.m_ulSteamIDOwner, steamapicontext->SteamUtils()->GetConnectedUniverse(), k_EAccountTypeIndividual );
		const char *pszAuthor = steamapicontext->SteamFriends()->GetFriendPersonaName( steamIDOwner );

		char szPreview[MAX_PATH];
		V_snprintf( szPreview, sizeof( szPreview ), "addons/preview/previewfile_%llu.png", details.m_nPublishedFileId );

		KeyValues *kv = new KeyValues( "file" );
		kv->SetString( "name", details.m_rgchTitle );
		kv->SetString( "description", details.m_rgchDescription );
		kv->SetString( "author", pszAuthor );
		kv->SetString( "preview", szPreview );
		kv->SetUint64( "fileid", details.m_nPublishedFileId );
		m_pFileList->AddItem( kv, 0, false, true );
	}

	m_pFileList->AddSelectedItem( 0 );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CAddonDialog::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	LoadControlSettings( "Resource/AddonDialog.res" );
	SetSizeable( false );

	m_nPreviewTextureID = surface()->CreateNewTextureID( true );

	m_pFileList = dynamic_cast< ListPanel * >( FindChildByName( "FileList" ) );
	m_pPreviewImage = dynamic_cast< ImagePanel * >( FindChildByName( "PreviewImage" ) );
	m_pAuthorLabel = dynamic_cast< Label * >( FindChildByName( "AuthorLabel" ) );
	m_pItemNameLabel = dynamic_cast< Label * >( FindChildByName( "ItemNameLabel" ) );
	m_pDescriptionLabel = dynamic_cast< Label * >( FindChildByName( "DescriptionLabel" ) );
	m_pDescriptionLabel->SetWrap( true );

	m_pFileList->AddColumnHeader( 0, "name", "Name", m_pFileList->GetWide() );
	m_pFileList->SetDragEnabled( false );
	m_pFileList->AddActionSignalTarget( this );

	ClearItemInfo();
	RefreshAddonList();
}
