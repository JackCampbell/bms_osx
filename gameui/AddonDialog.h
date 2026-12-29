//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa: list of subscribed workshop addons
//
//=============================================================================//

#ifndef ADDONDIALOG_H
#define ADDONDIALOG_H
#ifdef _WIN32
#pragma once
#endif

#include <vgui_controls/Frame.h>
#include "steam/isteamremotestorage.h"

class CAddonDialog : public vgui::Frame
{
	DECLARE_CLASS_SIMPLE( CAddonDialog, vgui::Frame );

public:
	CAddonDialog( vgui::Panel *parent );
	virtual ~CAddonDialog() {}

	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void PaintBackground();
	virtual void OnCommand( const char *command );

	virtual void OnWorkshopEvent( KeyValues *pEvent );

private:
	MESSAGE_FUNC( OnItemSelected, "ItemSelected" );

	void AddItemByFileID( const PublishedFileId_t &nFileID );
	void RemoveItemByFileID( const PublishedFileId_t &nFileID );
	void ClearItemInfo();
	void LoadPreviewImage( const char *pszFile );
	bool ViewInWorkshop( const PublishedFileId_t &nFileID );
	void RefreshAddonList();

	vgui::ListPanel *m_pFileList;
	vgui::ImagePanel *m_pPreviewImage;
	int m_nPreviewTextureID;
	vgui::Label *m_pAuthorLabel;
	vgui::Label *m_pItemNameLabel;
	vgui::Label *m_pDescriptionLabel;
};

#endif // ADDONDIALOG_H
