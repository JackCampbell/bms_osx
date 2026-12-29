//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa's load and save game menus (from Portal 2's BaseModUI SaveLoadGameDialog)
//
//=============================================================================//

#include <time.h>
#include "LoadSaveGame.h"
#include "HybridButton.h"
#include "BlackMesaBasePanel.h"
#include "GenericPanelList.h"
#include "EngineInterface.h"
#include "savegame_version.h"

#include "vgui/ISurface.h"
#include "vgui/IScheme.h"
#include "vgui/ILocalize.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/EditablePanel.h"
#include "bitmap/tgaloader.h"
#include "tier1/fmtstr.h"
#include "tier1/utlbuffer.h"
#include "mathlib/mathlib.h"
#include "mathlib/vector4d.h"
#include "KeyValues.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define INVALID_SAVE_GAME_INDEX	-1

// reserved index that identfies an item that changes depending on conditions
#define CONTEXT_SPECIFIC_INDEX	-2

using namespace vgui;

extern const char *COM_GetModDirectory( void );
void ResampleRGBA8888( const unsigned char *pSrc, int nSrcWide, int nSrcTall, int nDstWide, int nDstTall, CUtlMemory<unsigned char> &dst );
void ScreenshotLoaded( const FileAsyncRequest_t &asyncRequest, int numReadBytes, FSAsyncStatus_t err );

class SaveGameItem : public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( SaveGameItem, vgui::EditablePanel );

public:
	SaveGameItem( vgui::Panel *pParent, const char *pPanelName ) : BaseClass( pParent, pPanelName ),
		m_nSaveGameIndex( INVALID_SAVE_GAME_INDEX ),
		m_bSelected( false ),
		m_bHasMouseover( false )
	{
		m_pListCtrlr = dynamic_cast< GenericPanelList * >( pParent );
		m_pDialog = dynamic_cast< LoadSaveGame * >( m_pListCtrlr->GetParent() );

		SetProportional( true );
		SetPaintBackgroundEnabled( true );

		m_ChapterString[0] = '\0';
		m_DateString[0] = '\0';
	}

	void SetSaveGameIndex( int nSaveGameIndex )
	{
		m_nSaveGameIndex = nSaveGameIndex;

		m_ChapterString[0] = '\0';
		m_DateString[0] = '\0';

		const SaveGameInfo_t *pSaveGameInfo = GetSaveGameInfo();
		if ( !pSaveGameInfo )
			return;

		FormatFileTimeString( pSaveGameInfo->m_nFileTime, m_DateString, sizeof( m_DateString ) );

		V_snwprintf( m_ChapterString, ARRAYSIZE( m_ChapterString ), L"LOL" );
		if ( !pSaveGameInfo->m_nChapterNum )
		{
			g_pVGuiLocalize->ConvertANSIToUnicode( pSaveGameInfo->m_MapName.Get(), m_ChapterString, sizeof( m_ChapterString ) );
		}
		else
		{
			const char *pModDir = COM_GetModDirectory();
			const wchar_t *pChapterTitle = g_pVGuiLocalize->Find( CFmtStr( "#%s_Chapter%i_Title", pModDir, pSaveGameInfo->m_nChapterNum ) );
			if ( !pChapterTitle )
			{
				pChapterTitle = L"";
			}
			V_wcsncpy( m_ChapterString, pChapterTitle, sizeof( m_ChapterString ) );
		}
	}

	bool IsSelected() { return m_bSelected; }
	void SetSelected( bool bSelected ) { m_bSelected = bSelected; }

	bool HasMouseover() { return m_bHasMouseover; }

	void SetHasMouseover( bool bHasMouseover )
	{
		if ( bHasMouseover )
		{
			for ( int i = 0; i < m_pListCtrlr->GetPanelItemCount(); i++ )
			{
				SaveGameItem *pItem = dynamic_cast< SaveGameItem* >( m_pListCtrlr->GetPanelItem( i ) );
				if ( pItem && pItem != this )
				{
					pItem->SetHasMouseover( false );
				}
			}
		}
		m_bHasMouseover = bHasMouseover; 
	}

	int GetSaveGameIndex() { return m_nSaveGameIndex; }
	const SaveGameInfo_t *GetSaveGameInfo() { return m_pDialog->GetSaveGameInfo( m_nSaveGameIndex ); }

	static void FormatFileTimeString( time_t nFileTime, wchar_t *pOutputBuffer, int nBufferSizeInBytes );

protected:
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme )
	{
		BaseClass::ApplySchemeSettings( pScheme );

		LoadControlSettings( "resource/gameui/savegameitem.res" );
	}

	virtual void PaintBackground()
	{
		BaseClass::PaintBackground();

		int y = 0;
		int wide, tall;
		GetSize( wide, tall );

		int nState = IsSelected() ? 1 : ( HasMouseover() ? 2 : 0 );

		CBlackMesaBasePanel::DrawAlignedText( 0, 0, y, wide, tall, m_hChapterFont, m_ChapterColors[nState], m_ChapterString, NULL, &y );
		CBlackMesaBasePanel::DrawAlignedText( 0, 0, y, wide, tall, m_hDateFont, m_DateColors[nState], m_DateString );
	}

	virtual void OnMousePressed( vgui::MouseCode code )
	{
		if ( code == MOUSE_LEFT )
		{
			if ( GetParent() )
				GetParent()->NavigateToChild( this );
			else
				NavigateTo();
			return;
		}

		BaseClass::OnMousePressed( code );
	}

	virtual void NavigateFrom()
	{
		SetHasMouseover( false );
		BaseClass::NavigateFrom();
	}

	virtual void OnCursorExited()
	{
		SetHasMouseover( false );
	}

	virtual void OnCursorEntered()
	{
		SetHasMouseover( true );
	}

	virtual void NavigateTo()
	{
		m_pListCtrlr->SelectPanelItemByPanel( this );
		SetHasMouseover( true );
		RequestFocus();
		BaseClass::NavigateTo();
	}

	virtual void ApplySettings( KeyValues *pInResourceData )
	{
		BaseClass::ApplySettings( pInResourceData );

		vgui::IScheme *pScheme = vgui::scheme()->GetIScheme( GetScheme() );
		if ( pScheme )
		{
			for ( int i = 0; i < 3; i++ )
			{
				const char *pState;
				switch ( i )
				{
				case 0: pState = "Default"; break;
				case 1: pState = "Selected"; break;
				case 2: pState = "Focus"; break;
				default: pState = "INVALID"; break;
				}

				m_ChapterColors[i] = GetSchemeColor( pInResourceData->GetString( CFmtStr( "Chapter.%s.Color", pState ), "" ), Color( 0, 0, 0, 255 ), pScheme );
				m_DateColors[i] = GetSchemeColor( pInResourceData->GetString( CFmtStr( "Date.%s.Color", pState ), "" ), Color( 0, 0, 0, 255 ), pScheme );
			}

			m_hChapterFont = pScheme->GetFont( pInResourceData->GetString( "Chapter.Font", "" ), true );
			m_hDateFont = pScheme->GetFont( pInResourceData->GetString( "Date.Font", "" ), true );
		}
	}

private:
	int					m_nSaveGameIndex;
	LoadSaveGame		*m_pDialog;
	GenericPanelList	*m_pListCtrlr;

	vgui::HFont			m_hChapterFont;
	vgui::HFont			m_hDateFont;

	Color				m_ChapterColors[3];
	Color				m_DateColors[3];

	wchar_t				m_ChapterString[128];
	wchar_t				m_DateString[128];

	bool				m_bSelected;
	bool				m_bHasMouseover;
};

class SaveGameImage : public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( SaveGameImage, vgui::EditablePanel );

public:
	SaveGameImage( vgui::Panel *pParent, const char *pPanelName ) : BaseClass( pParent, pPanelName ),
		m_flTransitionStartTime( 0 ),
		m_nImageId( -1 )
	{
		SetProportional( true );
		SetPaintBackgroundEnabled( true );
	}

	virtual void PaintBackground()
	{
		BaseClass::PaintBackground();

		if ( m_nImageId == -1 )
			return;

		int wide, tall;
		GetSize( wide, tall );

		float flLerp = 1.0;
		if ( m_flTransitionStartTime )
		{
			flLerp = RemapValClamped( Plat_FloatTime(), m_flTransitionStartTime, m_flTransitionStartTime + 0.3f, 0.0f, 1.0f );
			if ( flLerp >= 1.0f )
			{
				// finished transition
				m_flTransitionStartTime = 0;
			}
		}

		surface()->DrawSetColor( Color( 255, 255, 255, flLerp * 255.0f ) );
		surface()->DrawSetTexture( m_nImageId );
		surface()->DrawTexturedRect( 0, 0, wide, tall );
	}

	void SetTransitionStartTime( float flTime ) { m_flTransitionStartTime = flTime; }

	float	m_flTransitionStartTime;
	int		m_nImageId;
};

static int __cdecl SaveGameListSortFunc( vgui::Panel* const *a, vgui::Panel* const *b)
{
	SaveGameItem *pfA = dynamic_cast< SaveGameItem* >(*a);
	SaveGameItem *pfB = dynamic_cast< SaveGameItem* >(*b);

	// context slot always sorts to top
	long nFileTimeA;
	long nFileTimeB;

	if ( pfA->GetSaveGameIndex() == CONTEXT_SPECIFIC_INDEX )
	{
		nFileTimeA = INT_MAX;
	}
	else
	{
		const SaveGameInfo_t *pInfoA = pfA->GetSaveGameInfo();
		nFileTimeA = pInfoA->m_nFileTime;
	}

	if ( pfB->GetSaveGameIndex() == CONTEXT_SPECIFIC_INDEX )
	{
		nFileTimeB = INT_MAX;
	}
	else
	{
		const SaveGameInfo_t *pInfoB = pfB->GetSaveGameInfo();
		nFileTimeB = pInfoB->m_nFileTime;
	}

	return nFileTimeB - nFileTimeA;
}

//=============================================================================
void LoadSaveGame::Activate()
{
	BaseClass::Activate();

	m_pSaveGameList->NavigateTo();
}

//=============================================================================
void LoadSaveGame::OnItemSelected( const char *pPanelName )
{
	SaveGameItem* pListItem = static_cast< SaveGameItem* >( m_pSaveGameList->GetSelectedPanelItem() );

	SetSaveGameImage( pListItem ? pListItem->GetSaveGameIndex() : INVALID_SAVE_GAME_INDEX );

	// Set active state
	for ( int i = 0; i < m_pSaveGameList->GetPanelItemCount(); i++ )
	{
		SaveGameItem *pItem = dynamic_cast< SaveGameItem* >( m_pSaveGameList->GetPanelItem( i ) );
		if ( pItem )
		{
			pItem->SetSelected( pItem == pListItem );
		}
	}

	m_ActiveControl = pListItem;
}

//=============================================================================
LoadSaveGame::~LoadSaveGame()
{
	if ( m_hAsyncControl )
	{
		g_pFullFileSystem->AsyncFinish( m_hAsyncControl, true );
		g_pFullFileSystem->AsyncRelease( m_hAsyncControl );
		m_hAsyncControl = NULL;
	}

	if ( surface() && m_nSaveGameScreenshotId != -1 )
	{
		// evict prior screenshot
		surface()->DestroyTextureID( m_nSaveGameScreenshotId );
		m_nSaveGameScreenshotId = -1;
	}

	delete m_pSaveGameList;
	delete m_pSaveGameImage;
}

//=============================================================================
int LoadSaveGame::SaveReadNameAndComment( FileHandle_t f, char *name, char *comment )
{
	int i, tag, size, tokenSize, tokenCount;
	char *pSaveData, *pFieldName, **pTokenList;

	g_pFullFileSystem->Read( &tag, sizeof(int), f );
	if ( tag != MAKEID('J','S','A','V') )
	{
		return 0;
	}

	g_pFullFileSystem->Read( &tag, sizeof(int), f );
	if ( tag != SAVEGAME_VERSION )				// Enforce version for now
	{
		return 0;
	}

	name[0] = '\0';
	comment[0] = '\0';

	g_pFullFileSystem->Read( &size, sizeof(int), f );
	
	g_pFullFileSystem->Read( &tokenCount, sizeof(int), f );	// These two ints are the token list
	g_pFullFileSystem->Read( &tokenSize, sizeof(int), f );
	size += tokenSize;

	// Sanity Check.
	if ( tokenCount < 0 || tokenCount > 1024*1024*32  )
	{
		return 0;
	}

	if ( tokenSize < 0 || tokenSize > 1024*1024*32  )
	{
		return 0;
	}

	pSaveData = (char *)new char[size];
	g_pFullFileSystem->Read(pSaveData, size, f);

	int nNumberOfFields;

	char *pData;
	int nFieldSize;
	
	pData = pSaveData;

	// Allocate a table for the strings, and parse the table
	if ( tokenSize > 0 )
	{
		pTokenList = new char *[tokenCount];

		// Make sure the token strings pointed to by the pToken hashtable.
		for( i=0; i<tokenCount; i++ )
		{
			pTokenList[i] = *pData ? pData : NULL;	// Point to each string in the pToken table
			while( *pData++ );				// Find next token (after next null)
		}
	}
	else
		pTokenList = NULL;

	// short, short (size, index of field name)
	nFieldSize = *(short *)pData;
	pData += sizeof(short);
	pFieldName = pTokenList[ *(short *)pData ];

	if (stricmp(pFieldName, "GameHeader"))
	{
		delete[] pSaveData;
		return 0;
	};

	// int (fieldcount)
	pData += sizeof(short);
	nNumberOfFields = *(int*)pData;
	pData += nFieldSize;

	// Each field is a short (size), short (index of name), binary string of "size" bytes (data)
	for (i = 0; i < nNumberOfFields; i++)
	{
		// Data order is:
		// Size
		// szName
		// Actual Data

		nFieldSize = *(short *)pData;
		pData += sizeof(short);

		pFieldName = pTokenList[ *(short *)pData ];
		pData += sizeof(short);

		if (!stricmp(pFieldName, "comment"))
		{
			Q_strncpy(comment, pData, nFieldSize);
		}
		else if (!stricmp(pFieldName, "mapName"))
		{
			Q_strncpy(name, pData, nFieldSize);
		};

		// Move to Start of next field.
		pData += nFieldSize;
	};

	// Delete the string table we allocated
	delete[] pTokenList;
	delete[] pSaveData;
	
	if (strlen(name) > 0 && strlen(comment) > 0)
		return 1;
	
	return 0;
}

//=============================================================================
void LoadSaveGame::SetSaveGameImage( int nSaveGameIndex )
{
	// stop any current transition
	m_flNextLoadScreenshotTime = 0;
	m_pSaveGameImage->m_nImageId = -1;
	m_pSaveGameImage->m_flTransitionStartTime = 0;

	if ( nSaveGameIndex == CONTEXT_SPECIFIC_INDEX )
		return;

	// we need to not spam the i/o as users scroll through save games
	// once the input activity settles, THEN we start loading the screenshot
	m_flNextLoadScreenshotTime = Plat_FloatTime() + 0.3f;
}

//=============================================================================
bool LoadSaveGame::StartAsyncScreenshotLoad( const char *pScreenshotFilename )
{
	if ( m_hAsyncControl )
	{
		FSAsyncStatus_t status = g_pFullFileSystem->AsyncStatus( m_hAsyncControl );
		switch ( status )
		{
		case FSASYNC_STATUS_PENDING:
		case FSASYNC_STATUS_INPROGRESS:
		case FSASYNC_STATUS_UNSERVICED:
			{
				// i/o in progres, caller must retry
				return false;
			}
		}

		g_pFullFileSystem->AsyncFinish( m_hAsyncControl, true );
		g_pFullFileSystem->AsyncRelease( m_hAsyncControl );
		m_hAsyncControl = NULL;
	}

	// must do this at this point on the main thread to ensure eviction
	if ( m_nSaveGameScreenshotId != -1 )
	{
		// evict prior screenshot
		surface()->DestroyTextureID( m_nSaveGameScreenshotId );
		m_nSaveGameScreenshotId = -1;
	}

	return LoadScreenshotFromContainer( pScreenshotFilename );
}

//=============================================================================
void LoadSaveGame::RunFrame()
{
	if ( m_pBtnLoad )
	{
		m_pBtnLoad->SetEnabled( m_pSaveGameList->GetSelectedPanelItem() != NULL );
	}

	if ( m_pBtnDelete )
	{
		m_pBtnDelete->SetEnabled( m_pSaveGameList->GetSelectedPanelItem() != NULL );
	}

	// determine screenshot
	// complexity due to user rapidly scrolling and screenshot have a latent arrival
	if ( m_pSaveGameImage->m_flTransitionStartTime <= FLT_EPSILON && m_flNextLoadScreenshotTime > FLT_EPSILON && Plat_FloatTime() >= m_flNextLoadScreenshotTime )
	{
		SaveGameItem* pListItem = static_cast< SaveGameItem* >( m_pSaveGameList->GetSelectedPanelItem() );
		if ( pListItem )
		{
			// do not allow another screenshot request
			m_flNextLoadScreenshotTime = 0;

			const SaveGameInfo_t *pSaveGameInfo = pListItem->GetSaveGameInfo();
			if ( !pSaveGameInfo || pSaveGameInfo->m_ScreenshotFilename.IsEmpty() )
			{
				m_pSaveGameImage->m_nImageId = -1;
				m_pSaveGameImage->SetTransitionStartTime( Plat_FloatTime() );
			}
			else if ( !StartAsyncScreenshotLoad( pSaveGameInfo->m_ScreenshotFilename.Get() ) )
			{
				// failed to start async load, retry on next frame
				m_flNextLoadScreenshotTime = Plat_FloatTime();
			}
		}
	}
}

//=============================================================================
bool LoadSaveGame::LoadScreenshotFromContainer( const char *pScreenshotFilename )
{
	m_ScreenshotFilename = pScreenshotFilename;

	LoadScreenshotFromContainerSuccess();

	return true;
}

//=============================================================================
void LoadSaveGame::LoadScreenshotFromContainerSuccess()
{
	FileAsyncRequest_t request;
	request.pszFilename = m_ScreenshotFilename.Get();
	request.pfnCallback = ::ScreenshotLoaded;
	request.pContext = (void*)m_bIsSaveGameDialog;
	request.flags = FSASYNC_FLAGS_FREEDATAPTR;

	// schedule the async operation
	g_pFullFileSystem->AsyncRead( request, &m_hAsyncControl );	
}

//=============================================================================
void LoadSaveGame::ScreenshotLoaded( const FileAsyncRequest_t &asyncRequest, int nNumReadBytes, FSAsyncStatus_t err )
{
	SaveGameItem* pListItem = static_cast< SaveGameItem* >( m_pSaveGameList->GetSelectedPanelItem() );
	if ( !pListItem )
		return;

	const SaveGameInfo_t *pSaveGameInfo = pListItem->GetSaveGameInfo();
	if ( !pSaveGameInfo )
		return;

	if ( pSaveGameInfo->m_ScreenshotFilename.IsEmpty() )
	{
		return;
	}

	// compare only the filename portion
	// the path portion could be different because we play games with containers and this makes the logic simpler
	if ( V_stricmp( V_GetFileName( asyncRequest.pszFilename ), V_GetFileName( pSaveGameInfo->m_ScreenshotFilename.Get() ) ) )
	{
		// this isn't the screenshot we are expecting, there could have been more than 1 in flight
		// ignore it
		return;
	}

	int nSaveGameImageId = -1;
	if ( err == FSASYNC_OK )
	{
		int nWidth;
		int nHeight;
		CUtlBuffer tgaBuffer( asyncRequest.pData, nNumReadBytes, CUtlBuffer::READ_ONLY );
		CUtlMemory< unsigned char > rawBuffer;

		if ( TGALoader::LoadRGBA8888( tgaBuffer, rawBuffer, nWidth, nHeight ) )
		{
			// success
			if ( m_nSaveGameScreenshotId == -1 )
			{
				// create a procedural texture id
				m_nSaveGameScreenshotId = vgui::surface()->CreateNewTextureID( true );
			}

			int wide = 0, tall = 0;
			m_pSaveGameImage->GetSize( wide, tall );
			if ( wide > 0 && tall > 0 )
			{
				CUtlMemory< unsigned char > scaledBuffer;
				ResampleRGBA8888( rawBuffer.Base(), nWidth, nHeight, wide, tall, scaledBuffer );
				surface()->DrawSetTextureRGBAEx( m_nSaveGameScreenshotId, scaledBuffer.Base(), wide, tall, IMAGE_FORMAT_RGBA8888 );
			}
			else
			{
				surface()->DrawSetTextureRGBAEx( m_nSaveGameScreenshotId, rawBuffer.Base(), nWidth, nHeight, IMAGE_FORMAT_RGBA8888 );
			}
			nSaveGameImageId = m_nSaveGameScreenshotId;
		}
	}

	// transition into the image
	m_pSaveGameImage->m_nImageId = nSaveGameImageId;
	m_pSaveGameImage->SetTransitionStartTime( Plat_FloatTime() + 0.1f );
}

//=============================================================================
void ScreenshotLoaded( const FileAsyncRequest_t &asyncRequest, int numReadBytes, FSAsyncStatus_t err )
{
#ifdef PLATFORM_64BITS
	WINDOW_TYPE wt = (int)(intptr_t)asyncRequest.pContext ? WT_SAVEGAME : WT_LOADGAME;
#else
	WINDOW_TYPE wt = (int)asyncRequest.pContext ? WT_SAVEGAME : WT_LOADGAME;
#endif
	LoadSaveGame *pDialog = static_cast< LoadSaveGame* >( CBlackMesaBasePanel::GetSingleton().GetWindow( wt ) );
	if ( pDialog )
	{
		pDialog->ScreenshotLoaded( asyncRequest, numReadBytes, err );
	}
}	

//=============================================================================
void SaveGameItem::FormatFileTimeString( time_t nFileTime, wchar_t *pOutputBuffer, int nBufferSizeInBytes )
{
	static const char *s_weekdays[] = 
	{
		"Sunday",
		"Monday",
		"Tuesday",
		"Wednesday",
		"Thursday",
		"Friday",
		"Saturday",
	};

	static const char *s_months[] = 
	{
		"January",
		"February",
		"March",
		"April",
		"May",
		"June",
		"July",
		"August",
		"September",
		"October",
		"November",
		"December",
	};

	time_t rawTime = nFileTime;
	struct tm *pTimeInfo = localtime( &rawTime );

	const wchar_t *pDateTimeFormatString = g_pVGuiLocalize->Find( "#GameUI_DateTimeFormat" );
	if ( !pDateTimeFormatString )
	{
		// Monday, Jan 31 8:30 PM
		pDateTimeFormatString = L"$W, $M $D $t";
	}

	const wchar_t *pWeekdayString = g_pVGuiLocalize->Find( CFmtStr( "#GameUI_%s", s_weekdays[pTimeInfo->tm_wday] ) );
	pWeekdayString = pWeekdayString ? pWeekdayString : L"";

	const wchar_t *pMonthString = g_pVGuiLocalize->Find( CFmtStr( "#GameUI_%s", s_months[pTimeInfo->tm_mon] ) );
	pMonthString = pMonthString ? pMonthString : L"";

	const wchar_t *pCurrent = pDateTimeFormatString;
	wchar_t *pOutputString = pOutputBuffer;
	int nNumCharsRemaining = nBufferSizeInBytes/2;

	while ( *pCurrent && nNumCharsRemaining > 1 )
	{
		if ( *pCurrent == L'$' )
		{
			switch ( pCurrent[1] )
			{
			case L'W':
				{
					V_wcsncpy( pOutputString, pWeekdayString, nNumCharsRemaining );
					int len = V_wcslen( pWeekdayString );
					pOutputString += len;
					nNumCharsRemaining -= len;
					pCurrent += 2;
				}
				continue;

			case L'M':
				{
					V_wcsncpy( pOutputString, pMonthString, nNumCharsRemaining );
					int len = V_wcslen( pMonthString );
					pOutputString += len;
					nNumCharsRemaining -= len;
					pCurrent += 2;
				}
				continue;

			case L'D':
				{
					wchar_t dayString[64];
					V_snwprintf( dayString, ARRAYSIZE( dayString ), L"%d", pTimeInfo->tm_mday );
					V_wcsncpy( pOutputString, dayString, nNumCharsRemaining );
					int len = V_wcslen( dayString );
					pOutputString += len;
					nNumCharsRemaining -= len;
					pCurrent += 2;
				}
				continue;

			case L'T':
				{
					// 24 hour time format
					wchar_t timeString[64];
					V_snwprintf( timeString, ARRAYSIZE( timeString ), L"%2.2d:%2.2d", pTimeInfo->tm_hour, pTimeInfo->tm_min );
					V_wcsncpy( pOutputString, timeString, nNumCharsRemaining );
					int len = V_wcslen( timeString );
					pOutputString += len;
					nNumCharsRemaining -= len;
					pCurrent += 2;
				}
				continue;

			case L't':
				{
					// 12 hour time format
					wchar_t timeString[64];
					const wchar_t *pAMPMString = L"AM";
					int nHour = pTimeInfo->tm_hour;
					if ( nHour == 0 )
					{
						nHour = 12;
					}
					else if ( nHour == 12 )
					{
						pAMPMString = L"PM";
					}
					else if ( nHour >= 13 )
					{
						nHour -= 12;
						pAMPMString = L"PM";
					}
					V_snwprintf( timeString, ARRAYSIZE( timeString ), L"%d:%2.2d %ls", nHour, pTimeInfo->tm_min, pAMPMString );
					V_wcsncpy( pOutputString, timeString, nNumCharsRemaining );
					int len = V_wcslen( timeString );
					pOutputString += len;
					nNumCharsRemaining -= len;
					pCurrent += 2;
				}
				continue;
			}
		}

		*pOutputString = *pCurrent;
		pOutputString++;
		pCurrent++;
		nNumCharsRemaining--;
	}
}

//=============================================================================
void LoadSaveGame::PopulateSaveGameList()
{
	m_pSaveGameList->RemoveAllPanelItems();
	m_pSaveGameList->SetScrollBarVisible( false );

	if ( m_bIsSaveGameDialog || !m_SaveGameInfos.Count() )
	{
		// add a reserved dynamic item - contents and meaning changes
		SaveGameItem* pItem = m_pSaveGameList->AddPanelItem< SaveGameItem >( "SaveGameItem" );
		if ( pItem )
		{
			pItem->SetSaveGameIndex( CONTEXT_SPECIFIC_INDEX );
		}
	}

	for ( int i = 0; i < m_SaveGameInfos.Count(); i++ )
	{
		SaveGameItem* pItem = m_pSaveGameList->AddPanelItem< SaveGameItem >( "SaveGameItem" );
		if ( pItem )
		{
			pItem->SetSaveGameIndex( i );
		}
	}

	if ( m_pSaveGameList->GetPanelItemCount() )
	{
		// auto-hide scroll bar when not necessary
		SaveGameItem *pItem = dynamic_cast< SaveGameItem* >( m_pSaveGameList->GetPanelItem( 0 ) );
		if ( pItem )
		{
			int nPanelItemTall = pItem->GetTall();
			if ( nPanelItemTall )
			{
				int nNumVisibleItems = m_pSaveGameList->GetTall()/nPanelItemTall;
				if ( m_pSaveGameList->GetPanelItemCount() > nNumVisibleItems )
				{
					m_pSaveGameList->SetScrollBarVisible( true );
				}
			}
		}

		m_pSaveGameList->SortPanelItems( SaveGameListSortFunc );
	}
	else
	{
		// none available
		SetSaveGameImage( INVALID_SAVE_GAME_INDEX );
	}
}

//=============================================================================
LoadSaveGame::LoadSaveGame( vgui::Panel *parent, const char *panelName, WINDOW_TYPE windowType, WINDOW_PRIORITY windowPriority ) :
	BaseClass( parent, panelName, windowType, windowPriority )
{
	m_nSaveGameScreenshotId = -1;
	m_flNextLoadScreenshotTime = 0;
	m_hAsyncControl = NULL;

	m_bIsSaveGameDialog = ( GetWindowType() == WT_SAVEGAME );

	m_bUnknown22e = true;
	SetDeleteSelfOnClose( true );

	if ( m_bIsSaveGameDialog )
	{
		SetTitle( "#GameUI_SaveAndQuit", false );
	}
	else if ( !m_bIsSaveGameDialog )
	{
		SetTitle( "#GameUI_Load", false );
	}

	m_pBtnLoad = NULL;
	m_pBtnDelete = NULL;

	m_pSaveGameList = new GenericPanelList( this, "SaveGameList", GenericPanelList::ISM_PERITEM | GenericPanelList::ISM_ALPHA_INVISIBLE );
	m_pSaveGameImage = new SaveGameImage( this, "SaveGameImage" );
}

//=============================================================================
void LoadSaveGame::ScanSavedGames()
{
	char path[MAX_PATH];
	char directory[MAX_PATH];

	// clear prior results
	m_SaveGameInfos.Purge();

	const char *pSaveDir = engine->GetSaveDirName();
	V_snprintf( path, sizeof( path ), pSaveDir );
	V_snprintf( directory, sizeof( directory ), "%s*.sav", pSaveDir );

	V_FixSlashes( path );
	V_FixSlashes( directory );

	// iterate the saved files
	FileFindHandle_t hFind = -1;
	const char *pFileName = g_pFullFileSystem->FindFirst( directory, &hFind );
	while ( pFileName )
	{
		char fullFileName[MAX_PATH];
		V_snprintf( fullFileName, sizeof( fullFileName ), "%s%s", path, pFileName );

		char szMapName[MAX_PATH];
		char szComment[MAX_PATH];

		FileHandle_t hFile = g_pFullFileSystem->Open( fullFileName, "rb", "MOD" );
		if ( hFile != FILESYSTEM_INVALID_HANDLE )
		{
			if ( SaveReadNameAndComment( hFile, szMapName, szComment ) )
			{
				char szTempMapName[MAX_PATH];
				V_strncpy( szTempMapName, szMapName, sizeof( szMapName ) );
				V_FixSlashes( szTempMapName );
				bool bInvalidMapName = V_stristr( szTempMapName, "puzzlemaker\\" ) != NULL || V_stristr( szTempMapName, "workshop\\" ) != NULL;

				if ( !bInvalidMapName )
				{
					int iIndex = m_SaveGameInfos.AddToTail();

					// recover elapsed play time, encoded at tail of comment as 000:00
					char elapsedTime[32];
					int nMinutes = 0;
					int nSeconds = 0;
					int commentLength = strlen( szComment );
					if ( commentLength >= 6 )
					{
						// format mmm:ss
						V_strncpy( elapsedTime, &szComment[commentLength - 6], sizeof( elapsedTime ) );
						elapsedTime[6] = '\0';
						nMinutes = atoi( elapsedTime );
						nSeconds = atoi( elapsedTime + 4 );
					}

					m_SaveGameInfos[iIndex].m_InternalIDname = pFileName;
					m_SaveGameInfos[iIndex].m_Filename = pFileName;
					m_SaveGameInfos[iIndex].m_FullFilename = fullFileName;
					m_SaveGameInfos[iIndex].m_MapName = szMapName;
					m_SaveGameInfos[iIndex].m_Comment = szComment;
					m_SaveGameInfos[iIndex].m_nFileTime = g_pFullFileSystem->GetFileTime( fullFileName );
					m_SaveGameInfos[iIndex].m_nElapsedSeconds = nMinutes * 60 + nSeconds;
					m_SaveGameInfos[iIndex].m_nChapterNum = CBlackMesaBasePanel::MapNameToChapter( szMapName );
					m_SaveGameInfos[iIndex].m_bIsAutoSave = ( V_stristr( pFileName, "autosave" ) != NULL );
					m_SaveGameInfos[iIndex].m_bIsCloudSave = false;
					m_SaveGameInfos[iIndex].m_bIsInCloud = false;

					// look for possible screenshot
					char screenshotFilename[MAX_PATH];
					V_StripExtension( fullFileName, screenshotFilename, sizeof( screenshotFilename ) );
					V_strncat( screenshotFilename, ".tga", sizeof( screenshotFilename ) );
					if ( g_pFullFileSystem->FileExists( screenshotFilename, "MOD" ) )
					{
						m_SaveGameInfos[iIndex].m_ScreenshotFilename = screenshotFilename;
					}
				}
			}

			g_pFullFileSystem->Close( hFile );
		}

		pFileName = g_pFullFileSystem->FindNext( hFind );
	}
	g_pFullFileSystem->FindClose( hFind );
}

//=============================================================================
void LoadSaveGame::Reset()
{
	ScanSavedGames();
	PopulateSaveGameList();
}

//=============================================================================
void LoadSaveGame::ApplySchemeSettings( vgui::IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	m_pBtnLoad = dynamic_cast< HybridButton * >( FindChildByName( "BtnLoad" ) );
	m_pBtnDelete = dynamic_cast< HybridButton * >( FindChildByName( "BtnDelete" ) );

	SetSaveGameImage( INVALID_SAVE_GAME_INDEX );

	Reset();

	m_pSaveGameList->NavigateTo();
}
