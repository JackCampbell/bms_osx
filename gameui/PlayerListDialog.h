//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef PLAYERLISTDIALOG_H
#define PLAYERLISTDIALOG_H
#ifdef _WIN32
#pragma once
#endif

#include <vgui_controls/Frame.h>
#include "steam/steamclientpublic.h"

//-----------------------------------------------------------------------------
// Purpose: List of players, their ingame-name and their friends-name
//-----------------------------------------------------------------------------
class CPlayerListDialog : public vgui::Frame
{
	DECLARE_CLASS_SIMPLE( CPlayerListDialog, vgui::Frame ); 

public:
	CPlayerListDialog(vgui::Panel *parent);
	~CPlayerListDialog();

	virtual void Activate();

private:
  	MESSAGE_FUNC( OnItemSelected, "ItemSelected" );
	virtual void OnCommand(const char *command);

	void ToggleMuteStateOfSelectedUser();
	void RefreshPlayerProperties();

	void OnKeyCodePressed( vgui::KeyCode code )
	{
		if ( code == KEY_XBUTTON_B )
		{
			Close();
		}
		else
		{
			BaseClass::OnKeyCodePressed(code);
		}
	}

	vgui::ListPanel *m_pPlayerList;
	vgui::Button *m_pMuteButton;
};

//-----------------------------------------------------------------------------
// Purpose: Black Mesa: report a player on the current server
//-----------------------------------------------------------------------------
class CReportPlayerDialog : public vgui::Frame
{
	DECLARE_CLASS_SIMPLE( CReportPlayerDialog, vgui::Frame ); 

public:
	CReportPlayerDialog(vgui::Panel *parent);
	~CReportPlayerDialog();

	virtual void Activate();

private:
	MESSAGE_FUNC( OnItemSelected, "ItemSelected" );
	MESSAGE_FUNC_PARAMS( OnTextChanged, "TextChanged", data );
	virtual void OnCommand(const char *command);

	void ReportSelectedPlayer();
	void RefreshPlayerProperties();
	bool IsSelectedPlayerReportable();

	void OnKeyCodePressed( vgui::KeyCode code )
	{
		if ( code == KEY_XBUTTON_B )
		{
			Close();
		}
		else
		{
			BaseClass::OnKeyCodePressed(code);
		}
	}

	CUtlVector< CSteamID > m_ReportedPlayers;
	vgui::ListPanel *m_pPlayerList;
	vgui::Button *m_pReportButton;
	vgui::ComboBox *m_pReasonBox;
};

#endif // PLAYERLISTDIALOG_H
