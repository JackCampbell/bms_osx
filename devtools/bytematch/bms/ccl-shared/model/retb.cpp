// Return-value shapes: which forms keep a tested bool live (retail DidLongJump / DidAirBoostJump).
extern void Msg( const char *, ... );
extern bool Enabled();
extern bool Fly();
extern float Cost();
extern void Emit( const char * );
struct Data { bool m_bHas; float m_flMana; float m_flNext; };
extern Data *g_pData;

bool S1()
{
	if ( !Enabled() ) { Msg( "dis" ); return false; }
	bool b = g_pData->m_bHas;
	if ( !b ) { Msg( "nomod" ); return false; }
	float c = Cost();
	if ( !Fly() && g_pData->m_flMana < c ) { Emit( "deny" ); return false; }
	if ( g_pData->m_flNext < 0.001f ) { Msg( "time" ); return false; }
	Msg( "ok %f", g_pData->m_flMana );
	return b;
}

bool S2()
{
	if ( !Enabled() ) { Msg( "dis" ); return false; }
	bool b = g_pData->m_bHas;
	if ( b )
	{
		float c = Cost();
		if ( !Fly() && g_pData->m_flMana < c ) { Emit( "deny" ); return false; }
		if ( g_pData->m_flNext < 0.001f ) { Msg( "time" ); return false; }
		Msg( "ok %f", g_pData->m_flMana );
	}
	else
		Msg( "nomod" );
	return b;
}

bool S3()
{
	if ( !Enabled() ) { Msg( "dis" ); return false; }
	bool b = g_pData->m_bHas;
	if ( !b )
	{
		Msg( "nomod" );
		return b;
	}
	float c = Cost();
	if ( !Fly() && g_pData->m_flMana < c ) { Emit( "deny" ); return false; }
	if ( g_pData->m_flNext < 0.001f ) { Msg( "time" ); return false; }
	Msg( "ok %f", g_pData->m_flMana );
	return b;
}

bool S4()
{
	bool b = false;
	if ( !Enabled() ) { Msg( "dis" ); return b; }
	b = g_pData->m_bHas;
	if ( !b ) { Msg( "nomod" ); return b; }
	float c = Cost();
	if ( !Fly() && g_pData->m_flMana < c ) { Emit( "deny" ); return false; }
	if ( g_pData->m_flNext < 0.001f ) { Msg( "time" ); return false; }
	Msg( "ok %f", g_pData->m_flMana );
	return b;
}

bool S5()
{
	if ( !Enabled() ) { Msg( "dis" ); return false; }
	bool b = g_pData->m_bHas;
	if ( !b ) Msg( "nomod" );
	else
	{
		float c = Cost();
		if ( !Fly() && g_pData->m_flMana < c ) { Emit( "deny" ); return false; }
		if ( g_pData->m_flNext < 0.001f ) { Msg( "time" ); return false; }
		Msg( "ok %f", g_pData->m_flMana );
	}
	return b;
}

bool A7( bool bDucked )
{
	bool b = g_pData->m_bHas;
	if ( b )
	{
		if ( bDucked && g_pData->m_flNext <= 0 ) { Msg( "boost %f", Cost() ); g_pData->m_bHas = false; }
		else b = false;
	}
	return b;
}

bool A9( bool bDucked )
{
	bool b = g_pData->m_bHas;
	if ( b )
	{
		if ( !bDucked || g_pData->m_flNext > 0 ) b = false;
		else { Msg( "boost %f", Cost() ); g_pData->m_bHas = false; }
	}
	return b;
}
