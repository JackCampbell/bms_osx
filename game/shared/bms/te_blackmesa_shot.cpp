//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Multiplayer only: draws the impacts and tracers of CBaseEntity::FireBullets() on the clients, for
//			example mounted guns and turrets. Player weapons use te_bullet.cpp instead.
//			Limits of the message: 31 ammo types, 31 pellets, 256 damage.
//
//=============================================================================//

#include "cbase.h"
#ifndef CLIENT_DLL
#include "basetempentity.h"
#else
#include "c_basetempentity.h"
#include <cliententitylist.h>
#include "ammodef.h"
#include "c_te_effect_dispatch.h"
#include "shot_manipulator.h"
#endif
#line 11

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

#ifdef CLIENT_DLL
class CTraceFilterSkipPlayerAndViewModelOnly : public CTraceFilter
{
public:
	virtual bool ShouldHitEntity( IHandleEntity *pServerEntity, int contentsMask )
	{
		C_BaseEntity *pEntity = EntityFromEntityHandle( pServerEntity );
		bool bIsViewModel = ( dynamic_cast<C_BaseViewModel *>( pEntity ) != NULL );
		bool bIsPlayer = ( dynamic_cast<C_BasePlayer *>( pEntity ) != NULL );
		if ( pEntity && ( bIsViewModel || bIsPlayer ) )
			return false;

		return true;
	}
};

class C_BlackMesaFireBullets : public C_BaseTempEntity
{
public:
	DECLARE_CLASS( C_BlackMesaFireBullets, C_BaseTempEntity );
	DECLARE_CLIENTCLASS();

	C_BlackMesaFireBullets()
	{
		m_iAmmoID = 0;
		m_iSeed = 0;
		m_iShots = 0;
		m_iEntityIndex = 0;
		m_flSpread = 0.0f;
		m_bDoImpacts = false;
		m_bDoTracers = false;
		m_vecOrigin.Init();
		m_vecDir.Init();
		m_flDamage = 0.0f;
		m_bIsPlayer = false;
	}

	virtual ~C_BlackMesaFireBullets() {}

	void NetworkStateChanged() {}
	void NetworkStateChanged( void *pVar ) {}

	void CreateEffects( void )
	{
		CAmmoDef *pAmmoDef = GetAmmoDef();

		if ( pAmmoDef == NULL )
			 return;

		C_BaseEntity *pEnt = ClientEntityList().GetBaseEntity( m_iEntityIndex );

		if ( m_bIsPlayer )
		{
			if ( !pEnt )
			{
				Warning( "Could not get player instance for prediction.\n" );
				return;
			}

			pEnt = static_cast<C_BasePlayer *>( pEnt )->GetActiveWeapon();
			if ( !pEnt )
				return;
		}

		int iSeed = m_iSeed;

		CShotManipulator Manipulator( m_vecDir );

		for ( int iShot = 0; iShot < m_iShots; iShot++ )
		{
			RandomSeed( iSeed );	// init random system with this seed

			Vector vecDir = Manipulator.ApplySpread( Vector( m_flSpread, m_flSpread, m_flSpread ) );
			Vector vecEnd = m_vecOrigin + vecDir * MAX_TRACE_LENGTH;
			trace_t tr;
			CTraceFilterSkipPlayerAndViewModelOnly traceFilter;

			if ( m_iShots > 1 && iShot % 2 )
			{
				// Half of the shotgun pellets are hulls that make it easier to hit targets with the shotgun.
				UTIL_TraceHull( m_vecOrigin, vecEnd, Vector( -3, -3, -3 ), Vector( 3, 3, 3 ), MASK_SHOT, &traceFilter, &tr );
			}
			else
			{
#ifdef _MSC_VER
				UTIL_TraceLine( m_vecOrigin, vecEnd, MASK_SHOT, &traceFilter, &tr );
#else
				Ray_t ray;
				ray.m_Delta.x = vecEnd.x - m_vecOrigin->x;
				ray.m_Delta.z = vecEnd.z - m_vecOrigin->z;
				ray.m_Delta.y = vecEnd.y - m_vecOrigin->y;
				ray.m_IsSwept = ( ( ray.m_Delta.x * ray.m_Delta.x + ray.m_Delta.z * ray.m_Delta.z + ray.m_Delta.y * ray.m_Delta.y ) != 0 );
				VectorClear( ray.m_Extents );
				ray.m_pWorldAxisTransform = NULL;
				ray.m_IsRay = true;
				VectorClear( ray.m_StartOffset );
				VectorCopy( m_vecOrigin.Get(), ray.m_Start );
				UTIL_TraceRay( ray, MASK_SHOT, &traceFilter, &tr );
#endif
			}

			if ( m_bDoTracers )
			{
				const char *pTracerName = pEnt->GetTracerType();

				CEffectData data;
				data.m_vStart = tr.startpos;
				data.m_vOrigin = tr.endpos;
				data.m_hEntity = pEnt->GetRefEHandle();
				data.m_flScale = 0.0f;
				data.m_fFlags |= TRACER_FLAG_USEATTACHMENT;
				// Stomp the start, since it's not going to be used anyway
				data.m_nAttachmentIndex = 1;

				if ( pTracerName )
				{
					DispatchEffect( pTracerName, data );
				}
				else
				{
					DispatchEffect( "Tracer", data );
				}
			}

			if ( m_bDoImpacts )
			{
				pEnt->DoImpactEffect( tr, m_flDamage, pAmmoDef->DamageType( m_iAmmoID ) );
			}

			iSeed++;
		}
	}

	virtual void PostDataUpdate( DataUpdateType_t updateType )
	{
		if ( m_bDoTracers || m_bDoImpacts )
		{
			CreateEffects();
		}
	}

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

IMPLEMENT_CLIENTCLASS_EVENT( C_BlackMesaFireBullets, DT_BlackMesaFireBullets, CBlackMesaFireBullets );

BEGIN_RECV_TABLE_NOBASE( C_BlackMesaFireBullets, DT_BlackMesaFireBullets )
	RecvPropVector( RECVINFO( m_vecOrigin ) ),
	RecvPropVector( RECVINFO( m_vecDir ) ),
	RecvPropInt( RECVINFO( m_iAmmoID ) ),
	RecvPropInt( RECVINFO( m_iSeed ) ),
	RecvPropInt( RECVINFO( m_iShots ) ),
	RecvPropInt( RECVINFO( m_iEntityIndex ) ),
	RecvPropFloat( RECVINFO( m_flSpread ) ),
	RecvPropBool( RECVINFO( m_bDoImpacts ) ),
	RecvPropBool( RECVINFO( m_bDoTracers ) ),
	RecvPropFloat( RECVINFO( m_flDamage ) ),
	RecvPropBool( RECVINFO( m_bIsPlayer ) ),
END_RECV_TABLE()
#endif // CLIENT_DLL
