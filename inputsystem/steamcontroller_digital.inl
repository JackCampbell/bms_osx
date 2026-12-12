int CInputSystem::RegisterDigitalAction( const char *pszActionName )
{
	if ( !m_pSteamInput )
	{
		DWarning( "InputSystem", 1, "[INPUT]: RegisterDigitalAction failed. Steam Input not available!\n" );
		return -1;
	}

	if ( !pszActionName )
	{
		DWarning( "InputSystem", 1, "[INPUT]: Attempted to register an invalid digital action!\n" );
		return -1;
	}

	int nIndex = m_DigitalActionMap.Find( pszActionName );
	if ( nIndex != m_DigitalActionMap.InvalidIndex() )
	{
		DWarning( "InputSystem", 1, "[INPUT]: Digital action %s already registered.\n", pszActionName );
		return nIndex;
	}

	InputDigitalActionHandle_t hAction = m_pSteamInput->GetDigitalActionHandle( pszActionName );
	if ( !hAction )
	{
		DWarning( "InputSystem", 1, "[INPUT]: Action '%s' not a valid digital action!\n", pszActionName );
		return -1;
	}

	int nAction = m_nDigitalActionCount;
	if ( nAction >= STEAM_INPUT_MAX_DIGITAL_ACTIONS )
	{
		DWarning( "InputSystem", 1, "[INPUT]: Digital action limit exceeded. Action '%s' not registered.\n", pszActionName );
		return -1;
	}

	DigitalAction_t &action = m_DigitalActions[nAction];
#ifdef BMS_SCOUT_INPUT
	Q_memset( &action, 0, sizeof( action ) );
#else
	memset( &action, 0, sizeof( action ) );
#endif
	action.m_pszName = pszActionName;
	action.m_Handle = hAction;
	m_DigitalActionMap.Insert( pszActionName, nAction );
	m_nDigitalActionCount++;
	DMsg( "InputSystem", 1, "[STEAM INPUT] Digital Action %s successfully registered.\n", pszActionName );
	return nAction;
}
