CInputSystem::CInputSystem()
#ifdef BMS_SCOUT_INPUT
	// Construct the maps here so Scout emits the event-vector cleanup first.
	: m_DigitalActionMap( UtlStringLessFunc ), m_AnalogActionMap( UtlStringLessFunc )
#endif
{
	m_StartupTimeTick = 0;
	m_nLastSampleTick = 0;
	m_nLastPollTick = 0;
	m_bEnabled = true;
	m_bPumpEnabled = true;
	m_bIsPolling = false;
	m_nPollCount = 0;
	m_hAttachedHWnd = 0;

#ifdef BMS_SCOUT_INPUT
	// Scout generates different exception tables for the inline tier1 wrapper.
	Q_memset( m_ControllerHandles, 0, sizeof( m_ControllerHandles ) );
	Q_memset( m_DigitalActions, 0, sizeof( m_DigitalActions ) );
	Q_memset( m_AnalogActions, 0, sizeof( m_AnalogActions ) );
	Q_memset( m_CurrentActionSet, 0, sizeof( m_CurrentActionSet ) );
#else
	memset( m_ControllerHandles, 0, sizeof( m_ControllerHandles ) );
	memset( m_DigitalActions, 0, sizeof( m_DigitalActions ) );
	memset( m_AnalogActions, 0, sizeof( m_AnalogActions ) );
	memset( m_CurrentActionSet, 0, sizeof( m_CurrentActionSet ) );
#endif

	if ( CommandLine()->CheckParm( "-nocontrollers" ) )
	{
		m_bSkipControllerInitialization = true;
	}

	if ( CommandLine()->CheckParm( "-inputdebug" ) )
	{
		m_bInputDebug = true;
	}
}
