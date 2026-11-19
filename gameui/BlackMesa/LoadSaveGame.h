//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa's load and save game menus (from Portal 2's BaseModUI SaveLoadGameDialog)
//
//=============================================================================//

#ifndef LOADSAVEGAME_H
#define LOADSAVEGAME_H
#ifdef _WIN32
#pragma once
#endif

#include "BlackMesaBaseFrame.h"
#include "filesystem.h"
#include "utlstring.h"

namespace vgui
{
	class Button;
};

class GenericPanelList;
class SaveGameImage;

struct SaveGameInfo_t
{
	SaveGameInfo_t()
	{
		m_nFileTime = 0;
		m_nElapsedSeconds = 0;
		m_nChapterNum = 1;
		m_bIsAutoSave = false;
		m_bIsCloudSave = false;
		m_bIsInCloud = false;
	}

	CUtlString		m_InternalIDname;
	CUtlString		m_Filename;
	CUtlString		m_FullFilename;
	CUtlString		m_ScreenshotFilename;
	CUtlString		m_MapName;
	CUtlString		m_Comment;
	time_t			m_nFileTime;
	unsigned int	m_nElapsedSeconds;
	int				m_nChapterNum;
	bool			m_bIsAutoSave;
	bool			m_bIsCloudSave;
	bool			m_bIsInCloud;
};

class LoadSaveGame : public CBlackMesaBaseFrame, public IBaseModFrameListener
{
	DECLARE_CLASS_SIMPLE( LoadSaveGame, CBlackMesaBaseFrame );

public:
	LoadSaveGame( vgui::Panel *parent, const char *panelName, WINDOW_TYPE windowType, WINDOW_PRIORITY windowPriority );
	~LoadSaveGame();

	MESSAGE_FUNC_CHARPTR( OnItemSelected, "OnItemSelected", pPanelName );

	const SaveGameInfo_t *GetSaveGameInfo( int nSaveGameIndex )
	{
		if ( !m_SaveGameInfos.IsValidIndex( nSaveGameIndex ) )
			return NULL;

		return &m_SaveGameInfos[nSaveGameIndex];
	}

	bool IsSaveGameDialog() { return m_bIsSaveGameDialog; }

	void ScreenshotLoaded( const FileAsyncRequest_t &asyncRequest, int numReadBytes, FSAsyncStatus_t err );

protected:
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void Activate();
	virtual void RunFrame();

private:
	int		SaveReadNameAndComment( FileHandle_t f, char *name, char *comment );
	void	SetSaveGameImage( int nSaveGameIndex );
	void	ScanSavedGames();
	void	PopulateSaveGameList();
	void	Reset();
	bool	StartAsyncScreenshotLoad( const char *pScreenshotFilename );
	bool	LoadScreenshotFromContainer( const char *pScreenshotFilename );
	void	LoadScreenshotFromContainerSuccess();

	GenericPanelList	*m_pSaveGameList;

	CUtlVector< SaveGameInfo_t > m_SaveGameInfos;

	bool				m_bIsSaveGameDialog;

	int					m_nSaveGameScreenshotId;
	float				m_flNextLoadScreenshotTime;

	FSAsyncControl_t	m_hAsyncControl;

	CUtlString			m_ScreenshotFilename;

	SaveGameImage		*m_pSaveGameImage;
	vgui::Button		*m_pBtnLoad;
	vgui::Button		*m_pBtnDelete;
};

#endif // LOADSAVEGAME_H
