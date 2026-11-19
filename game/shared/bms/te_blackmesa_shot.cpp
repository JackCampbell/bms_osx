//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"
#ifndef CLIENT_DLL
#include "basetempentity.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifndef CLIENT_DLL

class CBlackMesaFireBullets : public CBaseTempEntity
{
public:
	DECLARE_CLASS( CBlackMesaFireBullets, CBaseTempEntity );
	DECLARE_SERVERCLASS();

	CBlackMesaFireBullets( const char *name ) : CBaseTempEntity( name )
	{
		m_iAmmoID = 0;
		m_iSeed = 0;
		m_iShots = 0;
		m_iEntityIndex = 0;
		m_flSpread = 0;
		m_bDoImpacts = false;
		m_bDoTracers = false;
		m_vecOrigin.Init();
		m_vecDir.Init();
		m_flDamage = 0;
		m_bIsPlayer = false;
	}

	virtual ~CBlackMesaFireBullets( void )
	{
	}

public:
	CNetworkVector( m_vecOrigin );
	CNetworkVector( m_vecDir );
	CNetworkVar( int, m_iAmmoID );
	CNetworkVar( int, m_iSeed );
	CNetworkVar( int, m_iShots );
	CNetworkVar( int, m_iEntityIndex );
	CNetworkVar( float, m_flSpread );
	CNetworkVar( bool, m_bDoImpacts );
	CNetworkVar( bool, m_bDoTracers );
	CNetworkVar( float, m_flDamage );
	CNetworkVar( bool, m_bIsPlayer );
};

IMPLEMENT_SERVERCLASS_ST_NOBASE( CBlackMesaFireBullets, DT_BlackMesaFireBullets )
	SendPropVector( SENDINFO( m_vecOrigin ), -1, SPROP_COORD_MP ),
	SendPropVector( SENDINFO( m_vecDir ), -1 ),
	SendPropInt( SENDINFO( m_iAmmoID ), 5, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_iSeed ), 8, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_iShots ), 5, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_iEntityIndex ) ),
	SendPropFloat( SENDINFO( m_flSpread ), 10, 0, 0, 1 ),
	SendPropBool( SENDINFO( m_bDoImpacts ) ),
	SendPropBool( SENDINFO( m_bDoTracers ) ),
	SendPropFloat( SENDINFO( m_flDamage ), 10, SPROP_ROUNDDOWN, 0, 256 ),
	SendPropBool( SENDINFO( m_bIsPlayer ) ),
END_SEND_TABLE()

// Singleton
static CBlackMesaFireBullets g_BlackMesaFireBullets( "BlackMesa Shot" );

void TE_BlackMesaFireBullets( 
	bool bIsPlayer,
	int iEntityIndex,
	const Vector &vOrigin,
	const Vector &vDir,
	int	iAmmoID,
	int iSeed,
	int iShots,
	float flSpread,
	float flDamage,
	bool bDoTracers,
	bool bDoImpacts )
{
	CPASFilter filter( vOrigin );

	g_BlackMesaFireBullets.m_iEntityIndex = iEntityIndex;
	g_BlackMesaFireBullets.m_bIsPlayer = bIsPlayer;
	g_BlackMesaFireBullets.m_vecOrigin = vOrigin;
	g_BlackMesaFireBullets.m_vecDir = vDir;
	g_BlackMesaFireBullets.m_iSeed = iSeed;
	g_BlackMesaFireBullets.m_iShots = iShots;
	g_BlackMesaFireBullets.m_flSpread = flSpread;
	g_BlackMesaFireBullets.m_iAmmoID = iAmmoID;
	g_BlackMesaFireBullets.m_bDoTracers = bDoTracers;
	g_BlackMesaFireBullets.m_bDoImpacts = bDoImpacts;
	g_BlackMesaFireBullets.m_flDamage = flDamage;

	g_BlackMesaFireBullets.Create( filter, 0 );
}

#endif // !CLIENT_DLL
