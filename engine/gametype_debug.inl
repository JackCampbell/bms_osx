void CGameTypes::DebugPrint()
{
	DevMsg( "Black Mesa metadata:\n" );
	KeyValuesDumpAsDevMsg( m_pMetadata, 1, 0 );
	DevMsg( "Black Mesa metadata end.\n" );
}
