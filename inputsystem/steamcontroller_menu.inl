int CInputSystem::RegisterDigitalAction( const char *pszActionName, ButtonCode_t buttonCode )
{
	int nAction = RegisterDigitalAction( pszActionName );
	if ( nAction == -1 )
		return -1;

	m_DigitalActions[nAction].m_ButtonCode = buttonCode;
	DMsg( "InputSystem", 1, "[INPUT] Digital Action %s successfully registered.\n", pszActionName );
	return nAction;
}
