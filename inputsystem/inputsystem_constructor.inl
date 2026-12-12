CInputSystem::CInputSystem()
{
	m_StartupTimeTick = 0;
	m_nLastSampleTick = 0;
	m_nLastPollTick = 0;
	m_bEnabled = true;
	m_bPumpEnabled = true;
	m_bIsPolling = false;
	m_nPollCount = 0;
	m_hAttachedHWnd = 0;

	memset( m_ControllerHandles, 0, sizeof( m_ControllerHandles ) );
	memset( m_DigitalActions, 0, sizeof( m_DigitalActions ) );
	memset( m_AnalogActions, 0, sizeof( m_AnalogActions ) );
	memset( m_CurrentActionSet, 0, sizeof( m_CurrentActionSet ) );

	if ( CommandLine()->CheckParm( "-nocontrollers" ) )
	{
		m_bSkipControllerInitialization = true;
	}

	if ( CommandLine()->CheckParm( "-inputdebug" ) )
	{
		m_bInputDebug = true;
	}
}
