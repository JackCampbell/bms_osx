bool CBlackMesaWorkshopClient::MountAddon( uint32 nItemState, const char *pszFolder, PublishedFileId_t nPublishedFileId )
{
	if ( m_MountedAddons.Find( nPublishedFileId ) >= 0 )
		return false;

	m_MountedAddons.AddToTail( nPublishedFileId );

	char szGameDir[MAX_PATH];
	COM_GetGameDir( szGameDir, sizeof( szGameDir ) );
	char szGameName[MAX_PATH];
	V_FileBase( szGameDir, szGameName, sizeof( szGameName ) );
	bool bIsBlackMesa = !V_stricmp( szGameName, "bms" );

	if ( g_pFullFileSystem->IsDirectory( pszFolder ) )
	{
		char szGameFolder[MAX_PATH];
		V_ComposeFileName( pszFolder, szGameName, szGameFolder, sizeof( szGameFolder ) );
		char szAddonInfo[MAX_PATH];
		V_ComposeFileName( pszFolder, "addoninfo.txt", szAddonInfo, sizeof( szAddonInfo ) );

		if ( g_pFullFileSystem->FileExists( szAddonInfo ) )
		{
			bool bMounted = false;
			KeyValues *pAddonInfo = new KeyValues( "AddonInfo" );
			if ( pAddonInfo->LoadFromFile( g_pFullFileSystem, szAddonInfo ) )
			{
				for ( KeyValues *pKey = pAddonInfo->GetFirstSubKey(); pKey; pKey = pKey->GetNextKey() )
				{
					const char *pszSubFolder = pKey->GetString( szGameName, NULL );
					int nLen = pszSubFolder ? V_strlen( pszSubFolder ) : 0;
					bool bValid = nLen > 0 &&
						pszSubFolder[0] != '.' &&
						!V_strnchr( pszSubFolder, '\\', nLen ) &&
						!V_strnchr( pszSubFolder, '/', nLen ) &&
						!V_strnchr( pszSubFolder, ':', nLen ) &&
						nLen + V_strlen( pszFolder ) + 2 <= MAX_PATH;
					if ( bValid != false )
					{
						char szSubFolder[MAX_PATH];
						V_ComposeFileName( pszFolder, pszSubFolder, szSubFolder, sizeof( szSubFolder ) );
						if ( !g_pFullFileSystem->IsDirectory( szSubFolder ) )
							continue;

#ifdef _MSC_VER
						bMounted = MountVPKsInPath( szSubFolder ) || bMounted;
#else
						bMounted |= MountVPKsInPath( szSubFolder );
#endif
					}
				}
			}
			pAddonInfo->deleteThis();
			return bMounted;
		}
		else if ( g_pFullFileSystem->IsDirectory( szGameFolder ) )
		{
			char szGameInfo[MAX_PATH];
			V_ComposeFileName( szGameFolder, "gameinfo.txt", szGameInfo, sizeof( szGameInfo ) );
			if ( g_pFullFileSystem->FileExists( szGameInfo ) )
			{
				DebugMessage( BLACKMESA_WORKSHOP_MESSAGE_DEBUG, "\tInfo: Workshop Item %llu has gameinfo.txt for \"%s\"! Nothing Mounted.\n", nPublishedFileId, szGameName );
			}
			else
			{
				if ( MountVPKsInPath( szGameFolder ) )
					return true;

				DebugMessage( BLACKMESA_WORKSHOP_MESSAGE_DEBUG, "\tWarning: Workshop Item %llu has no VPKs for \"%s\"! Nothing Mounted.\n", nPublishedFileId, szGameName );
				return false;
			}
		}
		else if ( bIsBlackMesa )
		{
			if ( MountVPKsInPath( pszFolder ) )
				return true;

			DebugMessage( BLACKMESA_WORKSHOP_MESSAGE_DEBUG, "\tWarning: Workshop Item %llu has no VPKs! Nothing Mounted.\n", nPublishedFileId );
			return false;
		}

		return false;
	}
	else if ( bIsBlackMesa )
	{
		if ( ( nItemState & k_EItemStateLegacyItem ) && g_pFullFileSystem->FileExists( pszFolder ) )
		{
			AddVPKSearchPath( pszFolder );
			return true;
		}
	}

	return false;
}
