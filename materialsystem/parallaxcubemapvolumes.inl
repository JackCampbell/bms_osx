void CMaterialSystem::LoadParallaxCubemapVolumes( const char *pFileName )
{
	IFileSystem *pFileSystem = g_pFullFileSystem;

	m_ParallaxCubemapVolumes.Purge();

	if ( !pFileName )
		return;

	FileHandle_t hFile = pFileSystem->Open( pFileName, "rb" );
	if ( !hFile )
		return;

	unsigned int nId;
	pFileSystem->Read( &nId, sizeof( nId ), hFile );
	if ( nId != MAKEID( 'P', 'C', 'V', '0' ) )
	{
		pFileSystem->Close( hFile );
		return;
	}

	unsigned int nCount;
	pFileSystem->Read( &nCount, sizeof( nCount ), hFile );
	for ( unsigned int i = 0; i < nCount; ++i )
	{
		uint64 nKey;
		parallaxCubemapVolumeData_s data;
		pFileSystem->Read( &nKey, sizeof( nKey ), hFile );
		pFileSystem->Read( &data, sizeof( data ), hFile );
		m_ParallaxCubemapVolumes.InsertOrReplace( nKey, data );
	}

	pFileSystem->Close( hFile );
}

void CMaterialSystem::SaveParallaxCubemapVolumes( const char *pFileName )
{
	IFileSystem *pFileSystem = g_pFullFileSystem;

	if ( !pFileName )
		return;

	FileHandle_t hFile = pFileSystem->Open( pFileName, "wb" );
	if ( !hFile )
		return;

	unsigned int nId = MAKEID( 'P', 'C', 'V', '0' );
	pFileSystem->Write( &nId, sizeof( nId ), hFile );

	unsigned int nCount = m_ParallaxCubemapVolumes.Count();
	pFileSystem->Write( &nCount, sizeof( nCount ), hFile );
	for ( unsigned int i = 0; i < nCount; ++i )
	{
		uint64 nKey = m_ParallaxCubemapVolumes.Key( i );
		pFileSystem->Write( &nKey, sizeof( nKey ), hFile );
		pFileSystem->Write( &m_ParallaxCubemapVolumes[i], sizeof( parallaxCubemapVolumeData_s ), hFile );
	}

	pFileSystem->Close( hFile );
}

void CMaterialSystem::UpdateParallaxCubemapVolume( const Vector &vecOrigin, const Vector &vecMins, const Vector &vecMaxs )
{
	uint64 nKey = ParallaxCubemapVolumeKey( vecOrigin );
	parallaxCubemapVolumeData_s data;
	data.m_vecMins = vecMins;
	data.m_vecMaxs = vecMaxs;
	m_ParallaxCubemapVolumes.InsertOrReplace( nKey, data );
}
