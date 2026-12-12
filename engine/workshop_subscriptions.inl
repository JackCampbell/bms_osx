void CBlackMesaWorkshopClient::MountSubscribedAddons()
{
	if ( CommandLine()->ParmValue( "+workshop_disable", 0 ) )
	{
		DebugMessage( BLACKMESA_WORKSHOP_MESSAGE_WARNING, "Workshops are disabled by the '+workshop_disable' launch option.\n" );
		return;
	}

	ISteamUGC *pUGC = GetSteamUGC();
	if ( !pUGC )
		return;

	CUtlVector< PublishedFileId_t > items;
	items.SetCount( pUGC->GetNumSubscribedItems() );
	if ( !items.Count() )
		return;

	items.SetCount( pUGC->GetSubscribedItems( items.Base(), items.Count() ) );
	items.Sort( SortPublishedFileIds );

	for ( int i = 0; i < items.Count(); i++ )
	{
		uint32 nItemState = pUGC->GetItemState( items[i] );
		if ( !( nItemState & k_EItemStateInstalled ) )
			continue;

		uint64 nSizeOnDisk;
		char szFolder[MAX_PATH];
		uint32 nTimeStamp;
		if ( !pUGC->GetItemInstallInfo( items[i], &nSizeOnDisk, szFolder, sizeof( szFolder ), &nTimeStamp ) )
			continue;

		if ( MountAddon( nItemState, szFolder, items[i] ) )
		{
			DebugMessage( BLACKMESA_WORKSHOP_MESSAGE_DEBUG, "\tMounted Workshop Item %llu at startup\n", items[i] );
		}
	}
}
