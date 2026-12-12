CON_COMMAND( print_disp_groups, "Prints displacement groups." )
{
	Msg( "There are %d displacement groups.\n", g_DispGroups.Count() );
	for ( int i = 0; i < g_DispGroups.Count(); i++ )
	{
		CDispGroup *pGroup = g_DispGroups[i];
		if ( pGroup )
		{
			Msg( "\tDisplacement group %d: (%d meshes) (%s material)\n", i, pGroup->m_Meshes.Count(), pGroup->m_pMaterial->GetName() );
		}
	}
}
