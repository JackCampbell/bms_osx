//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa's root panel for the BaseModUI-style menus (from Portal 2's CBaseModPanel)
//
//=============================================================================//

#ifndef BLACKMESABASEPANEL_H
#define BLACKMESABASEPANEL_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/EditablePanel.h"
#include "utlstring.h"
#include "utlvector.h"

class CBlackMesaBaseFrame;
class IBaseModFrameListener;

enum WINDOW_TYPE
{
	WT_NONE = 0,
	WT_GENERICCONFIRMATION,
	WT_MAINMENU,
	WT_NEWGAME,
	WT_LOADGAME,
	WT_SAVEGAME,
	WT_GAMEOPTIONS,
	WT_MOUSEKEYBOARDOPTIONS,
	WT_AUDIOOPTIONS,
	WT_VIDEOOPTIONS,
	WT_WINDOW_COUNT
};

enum WINDOW_PRIORITY
{
	WPRI_NONE = 0,
	WPRI_NORMAL,
	WPRI_WAITSCREEN,
	WPRI_MESSAGE,
	WPRI_LOADINGPLAQUE,
	WPRI_TOPMOST,
	WPRI_COUNT
};

enum CLOSE_POLICY
{
	CLOSE_POLICY_DEFAULT = 0,
	CLOSE_POLICY_EVEN_MSGS = 1,
	CLOSE_POLICY_EVEN_LOADING = 2,
};

enum BorderStyle_e
{
	BORDER_STANDARD = 0,
	BORDER_INNER,
	BORDER_STYLE_COUNT
};

class CBlackMesaBasePanel : public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( CBlackMesaBasePanel, vgui::EditablePanel );

public:
	CBlackMesaBasePanel();
	~CBlackMesaBasePanel();

	static CBlackMesaBasePanel &GetSingleton() { return *m_CFactoryBasePanel; }
	static CBlackMesaBasePanel *GetSingletonPtr() { return m_CFactoryBasePanel; }

	CBlackMesaBaseFrame *OpenWindow( WINDOW_TYPE wt, CBlackMesaBaseFrame *caller, bool hidePrevious = true, KeyValues *pParameters = NULL );
	CBlackMesaBaseFrame *CreateWindow( WINDOW_TYPE wt );
	CBlackMesaBaseFrame *GetWindow( const WINDOW_TYPE &wt ) { return m_Frames[wt].Get(); }

	void OnFrameClosed( CBlackMesaBaseFrame *pFrame );

	WINDOW_TYPE GetActiveWindowType();
	WINDOW_PRIORITY GetActiveWindowPriority();
	void SetActiveWindow( CBlackMesaBaseFrame *frame );

	void CloseAllWindows( int ePolicy = CLOSE_POLICY_DEFAULT );

	void SafeNavigateTo( Panel *pExpectedFocus, Panel *pNavigateTo, bool bAllowStealFocus );

	void OpenFrontScreen();
	void OnGameUIActivated();
	void OnGameUIHidden();
	void RunFrame();
	void ReloadActiveWindow();

	void OnLevelLoadingStarted( const char *levelName, bool bLocalServer );
	void OnLevelLoadingFinished();
	bool UpdateProgressBar( float progress, const char *statusText );
	bool IsLevelLoading() { return m_bLevelLoading; }
	bool IsMenuBackgroundMap();
	static bool IsInGameLevel();

	void StartFade( int nTextureID, float flHoldTime, float flFadeTime );

	static int MapNameToChapter( const char *pMapName );

	bool IsBackgroundMusicPlaying();
	bool StartBackgroundMusic();
	void UpdateBackgroundMusic();
	void UpdateBackgroundMusicVolume( float fVol );
	void ReleaseBackgroundMusic();
	void PlayGameStartupSound();
	void SetupBackgroundPresentation();

	static void DrawGradientRect( float x, float y, float z, float wide, float tall, int nTextureID, const Color &color, int nStartAlpha, int nEndAlpha );
	static void DrawGradientRect( int x, int y, int wide, int tall, int nTextureID, const Color &color, int nStartAlpha, int nEndAlpha );

	static void AddFrameListener( IBaseModFrameListener *frameListener )
	{
		if ( m_FrameListeners.Find( frameListener ) == -1 )
		{
			int index = m_FrameListeners.AddToTail();
			m_FrameListeners[index] = frameListener;
		}
	}
	static void RemoveFrameListener( IBaseModFrameListener *frameListener ) { m_FrameListeners.FindAndRemove( frameListener ); }
	static void RunFrameOnListeners();

	static void DrawBorderedRect( int nStyle, int x, int y, int wide, int tall );
	static void DrawAlignedText( int nAlignment, int x, int y, int wide, int tall, vgui::HFont hFont, const Color &color, const wchar_t *pText, int *pRight = NULL, int *pBottom = NULL );

	MESSAGE_FUNC_CHARPTR( OnNavigateTo, "OnNavigateTo", panelName );

	virtual void OnCommand( const char *command );

protected:
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void PaintBackground();
	virtual void PostChildPaint();

private:
	static CBlackMesaBasePanel *m_CFactoryBasePanel;
	static CUtlVector< IBaseModFrameListener * > m_FrameListeners;

	bool m_bLevelLoading;
	bool m_bLoadingFromBackgroundMap;
	bool m_bClosingAllWindows;

	int m_DelayActivation;

	int m_iBackgroundImageID;
	int m_iBackgroundImageID2;
	int m_iFadeImageID;
	int m_iLogoImageID;

	int m_nLogoX;
	int m_nLogoY;
	int m_nLogoWide;
	int m_nLogoTall;

	float m_flFadeStartTime;
	float m_flFadeHoldTime;
	float m_flFadeOutTime;

	Color m_ScanlineColor;
	int m_nScanlineHeight;
	int m_nScanlineWidth;
	int m_nScanlineStartAlpha;
	int m_nScanlineEndAlpha;

	CUtlString m_MenuMusicName;
	float m_flMenuMusicFadeTime;
	int m_nMenuMusicGuid;

	vgui::DHANDLE< CBlackMesaBaseFrame > m_Frames[WT_WINDOW_COUNT];
	WINDOW_TYPE m_ActiveWindow[WPRI_COUNT];

	struct BorderStyle_t
	{
		Color m_BgColor;
		Color m_BorderColor;
		int m_nBorderFlags;
		int m_nBorderSize;
	};
	BorderStyle_t m_BorderStyles[BORDER_STYLE_COUNT];

	CPanelAnimationVarAliasType( int, m_nSingleScanLine, "SingleScanLine", "vgui/SingleScanLine", "textureid" );
};

#endif // BLACKMESABASEPANEL_H
