bool CBlackMesaWorkshopBase::MountVPKsInPath( const char *pszPath ) const
{
	char szSearch[MAX_PATH];
	V_sprintf_safe( szSearch, "%s/*.vpk", pszPath );

	FileFindHandle_t hFind = FILESYSTEM_INVALID_FIND_HANDLE;
	const char *pszFile = g_pFullFileSystem->FindFirst( szSearch, &hFind );
	if ( !pszFile )
		return false;

	do
	{
		char szVPK[MAX_PATH];
		V_sprintf_safe( szVPK, "%s/%s", pszPath, pszFile );
		AddVPKSearchPath( szVPK );
		pszFile = g_pFullFileSystem->FindNext( hFind );
	}
	while ( pszFile );

	g_pFullFileSystem->FindClose( hFind );
	return true;
}
