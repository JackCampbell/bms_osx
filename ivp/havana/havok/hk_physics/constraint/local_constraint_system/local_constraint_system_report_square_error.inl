void hk_Local_Constraint_System::report_square_error(float errSq)
{
	if ( errSq > m_errorTolerance * m_errorTolerance )
	{
		m_errorThisTick = true;
	}
}
