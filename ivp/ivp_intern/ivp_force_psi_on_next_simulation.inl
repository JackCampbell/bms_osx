void IVP_Environment::force_psi_on_next_simulation( void )
{
	time_manager->update_event( time_manager->psi_event, current_time ); //move the psi event to happen NOW
}
