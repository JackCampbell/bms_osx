void hk_Local_Constraint_System::write_to_blueprint(hk_Local_Constraint_System_BP* bpOut)
{
	bpOut->m_damp = 1.0f;
	bpOut->m_tau = 1.0f;
	bpOut->m_n_iterations = m_n_iterations - 2;
	bpOut->m_active = m_is_active;
	bpOut->m_minErrorTicks = m_minErrorTicks;
	bpOut->m_errorTolerance = m_errorTolerance;
}
