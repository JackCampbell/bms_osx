//-----------------------------------------------------------------------------
// Purpose: mount or download the workshop items listed in subscribed_file_ids.txt
//-----------------------------------------------------------------------------
bool CSteam3Server::DownloadSubscribedUGCs()
{
#ifdef BMS_SCOUT_WORKSHOP
	// GCC 4.8 keeps the workshop status for the early return in both engines.
	if ( !BLoggedOn() )
		return false;
	if ( __builtin_expect( !SteamGameServerUGC() || !m_bWorkshopInitialized, 0 ) )
#else
	if ( !BLoggedOn() || !SteamGameServerUGC() || !m_bWorkshopInitialized )
#endif
		return false;

	static const char *pszFileName = "subscribed_file_ids.txt";
	FileHandle_t hFile = g_pFullFileSystem->Open( pszFileName, "r", "MOD" );
	if ( !hFile )
	{
		MsgAndLog( "%s not present -- skipping UGC downloads.\n", pszFileName );
		return false;
	}

	CUtlBuffer buf( 0, 0, CUtlBuffer::TEXT_BUFFER );
	if ( !g_pFullFileSystem->ReadToBuffer( hFile, buf ) )
	{
		WarningAndLog( "Failed to read %s -- no UGC will be downloaded.\n", pszFileName );
		g_pFullFileSystem->Close( hFile );
		return false;
	}
	g_pFullFileSystem->Close( hFile );

	m_vecSubscribedFileIDs.Purge();

	char szLine[32];
	for ( ;; )
	{
		buf.GetLine( szLine, sizeof( szLine ) );
		if ( !szLine[0] )
			break;

		Q_StripPrecedingAndTrailingWhitespace( szLine );
		if ( szLine[0] )
		{
			m_vecSubscribedFileIDs.AddToTail( V_strtoui64( szLine, NULL, 10 ) );
		}
	}

	MsgAndLog( "%d workshop addons requested.\n", m_vecSubscribedFileIDs.Count() );

	bool bResult = true;
	for ( const PublishedFileId_t &nFileID : m_vecSubscribedFileIDs )
	{
		uint32 nItemState = SteamGameServerUGC()->GetItemState( nFileID );
		if ( !( nItemState & k_EItemStateInstalled ) || ( nItemState & k_EItemStateNeedsUpdate ) )
		{
			if ( SteamGameServerUGC()->DownloadItem( nFileID, false ) )
			{
				MsgAndLog( "Downloading workshop item %llu..\n", nFileID );
			}
			else
			{
				WarningAndLog( "Failed to download workshop item %llu!\n", nFileID );
				bResult = false;
			}
		}
		else
		{
			bool bInstalled = ( nItemState & k_EItemStateInstalled ) != 0;
			if ( bInstalled )
			{
#ifdef BMS_SCOUT_WORKSHOP
				if ( !AddUGCToSearchPath( nFileID ) )
					bResult = false;
#else
				bResult = AddUGCToSearchPath( nFileID ) ? bResult : false;
#endif
			}
		}
	}

	return bResult;
}
