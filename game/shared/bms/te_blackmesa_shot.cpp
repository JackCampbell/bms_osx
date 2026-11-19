//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Bullet-fire temp entity: the client replays the shots (tracers, impacts)
//
//=============================================================================//

#include "cbase.h"
#ifdef CLIENT_DLL
#include "c_basetempentity.h"
#include <cliententitylist.h>
#include "ammodef.h"
#include "c_te_effect_dispatch.h"
#include "shot_manipulator.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifdef CLIENT_DLL
class CTraceFilterSkipPlayerAndViewModelOnly : public CTraceFilter
{
public:
	virtual bool ShouldHitEntity( IHandleEntity *pServerEntity, int contentsMask )
	{
		C_BaseEntity *pEntity = EntityFromEntityHandle( pServerEntity );
		if ( pEntity )
		{
			C_BaseViewModel *pViewModel = dynamic_cast<C_BaseViewModel *>( pEntity );
			if ( dynamic_cast<C_BasePlayer *>( pEntity ) != NULL || pViewModel != NULL )
				return false;
		}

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
				UTIL_TraceLine( m_vecOrigin, vecEnd, MASK_SHOT, &traceFilter, &tr );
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
