static void steam_input_show_bindings( const CCommand &args )
{
	if ( SteamInput() && g_pInputSystem->IsSteamInputActive() )
	{
		SteamInput()->ShowBindingPanel( g_pInputSystem->GetSteamControllerHandle( g_pInputSystem->GetLastActiveController() ) );
	}
}
static ConCommand steam_input_show_bindings_command( "steam_input_show_bindings", steam_input_show_bindings, "Shows the Steam Input bindings panel (if a controller is plugged in)." );
