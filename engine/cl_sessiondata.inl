enum SessionDataType { SESSION_MODEL_DATA, SESSION_DATA_COUNT };

static const char *GetSessionDataName( int eType )
{
#if defined( _MSC_VER ) && defined( _M_IX86 )
	// VC12 keeps the session loops when the inlined lookup uses a switch.
	switch ( eType )
	{
	case SESSION_MODEL_DATA:
		return "ModelData";
	default:
		return "INVALID";
	}
#else
	return eType != 0 ? "INVALID" : "ModelData";
#endif
}
