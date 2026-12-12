int CInputSystem::RegisterAnalogAction( const char *pszActionName )
{
	if ( !m_pSteamInput )
	{
		DWarning( "InputSystem", 1, "[INPUT]: RegisterAnalogAction failed. Steam Input not available!\n" );
		return -1;
	}

	if ( !pszActionName )
	{
		DWarning( "InputSystem", 1, "[INPUT]: Attempted to register an invalid analog action!\n" );
		return -1;
	}

	int nIndex = m_AnalogActionMap.Find( pszActionName );
	if ( nIndex != m_AnalogActionMap.InvalidIndex() )
	{
		DWarning( "InputSystem", 1, "[INPUT]: Analog action %s already registered.\n", pszActionName );
		return nIndex;
	}

	InputAnalogActionHandle_t hAction = m_pSteamInput->GetAnalogActionHandle( pszActionName );
	if ( !hAction )
	{
		DWarning( "InputSystem", 1, "[INPUT]: Action '%s' not a valid analog action!\n", pszActionName );
		return -1;
	}

	int nAction = m_nAnalogActionCount;
	if ( nAction >= STEAM_INPUT_MAX_ANALOG_ACTIONS )
	{
		DWarning( "InputSystem", 1, "[INPUT]: Analog action limit exceeded. Action '%s' not registered.\n", pszActionName );
		return -1;
	}

	AnalogAction_t &action = m_AnalogActions[nAction];
#ifdef BMS_SCOUT_INPUT
	Q_memset( &action, 0, sizeof( action ) );
#else
	memset( &action, 0, sizeof( action ) );
#endif
	action.m_pszName = pszActionName;
	action.m_Handle = hAction;
	m_AnalogActionMap.Insert( pszActionName, nAction );
	m_nAnalogActionCount++;
	DMsg( "InputSystem", 1, "[STEAM INPUT] Analog Action '%s' successfully registered.\n", pszActionName );
	return nAction;
}
