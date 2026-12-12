bool CInputSystem::Connect( CreateInterfaceFn factory )
{
	if ( !BaseClass::Connect( factory ) )
		return false;

	if ( m_bInputDebug )
	{
		m_pEngineServer = (IVEngineServer *)factory( INTERFACEVERSION_VENGINESERVER, NULL );
		if ( !m_pEngineServer )
			return false;
	}

#if defined( USE_SDL )
	m_pLauncherMgr = (ILauncherMgr *)factory( SDLMGR_INTERFACE_VERSION, NULL );
#endif

	return true;
}
