#ifdef BMS_WIN32
inline CAudioSourceCachedInfo *CAudioSourceCachedInfoHandle_t::Get( int audiosourcetype, bool soundisprecached, CSfxTable *sfx, int *pcacheddatasize )
#else
inline CAudioSourceCachedInfo *Get( int audiosourcetype, bool soundisprecached, CSfxTable *sfx, int *pcacheddatasize )
#endif
{
	VPROF("CAudioSourceCachedInfoHandle_t::Get");

	if ( m_FlushCount != s_nCurrentFlushCount )
	{
		// Reacquire
		info = audiosourcecache->GetInfo( audiosourcetype, soundisprecached, sfx );

		if ( pcacheddatasize )
		{
			*pcacheddatasize = info ? info->CachedDataSize() : 0;
		}

		// Tag as current
		m_FlushCount = s_nCurrentFlushCount;
	}
	return info;
}
