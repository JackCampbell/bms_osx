CON_COMMAND( campaigns_reload, "Reload campaign metadata" )
{
	s_GameTypes.Initialize();
}

#ifdef BMS_WIN32
#include "gametype_debug.inl"
#endif

CON_COMMAND( campaigns_debug_print, "Print all campaign metadata" )
{
	s_GameTypes.DebugPrint();
}
