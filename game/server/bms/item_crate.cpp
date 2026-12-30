//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Breakable crate that spews entities or props (from scripts/proplist.txt presets)
//			Keys: "spawnonbreak" is a list of entity classnames split by spaces or commas, "scriptpreset" is a
//			section of proplist.txt. Both can be used together. How much it takes to break comes from the model's propdata.
//
//=============================================================================//

#include "cbase.h"
#include "props.h"
#include "saverestore_utlvector.h"
#include "cratespewmanager.h"
#include "te.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern IBlackMesaCrateSpewManager *s_pBlackMesaCrateSpewManager;

struct SItemCrateSpew
{
	DECLARE_SIMPLE_DATADESC();

	SItemCrateSpew() : isEntity( true ), data( NULL_STRING ) {}

	bool		isEntity;
	string_t	data;
};

class CItem_Crate : public CPhysicsProp
{
public:
	DECLARE_CLASS( CItem_Crate, CPhysicsProp );
	DECLARE_DATADESC();

	virtual void Precache( void );
	virtual void Spawn( void );
	virtual bool KeyValue( const char *szKeyName, const char *szValue )
	{
		if ( FStrEq( szKeyName, "spawnonbreak" ) )
		{
			char *pszToken = strtok( (char *)szValue, " ," );
			while ( pszToken )
			{
				SItemCrateSpew spew;
				spew.isEntity = true;
				spew.data = AllocPooledString( pszToken );
				m_crateSpewList.AddToTail( spew );

				pszToken = strtok( NULL, " ," );
			}
			return true;
		}

		if ( FStrEq( szKeyName, "scriptpreset" ) )
		{
			const SPropSpew *pSpew = s_pBlackMesaCrateSpewManager->GetCrateSpew( szValue );
			if ( pSpew )
			{
				for ( int i = 0; i < pSpew->m_nNumProps; i++ )
				{
					SItemCrateSpew spew;
					spew.isEntity = false;
					spew.data = AllocPooledString( pSpew->m_szProps[i] );
					m_crateSpewList.AddToTail( spew );
				}
			}
			return true;
		}

		return BaseClass::KeyValue( szKeyName, szValue );
	}

	virtual void OnBreak( const Vector &vecVelocity, const AngularImpulse &angVel, CBaseEntity *pBreaker, const CTakeDamageInfo &info );

private:
	CUtlVector< SItemCrateSpew > m_crateSpewList;
};

BEGIN_SIMPLE_DATADESC( SItemCrateSpew )
	DEFINE_FIELD( isEntity, FIELD_BOOLEAN ),
	DEFINE_FIELD( data, FIELD_STRING ),
END_DATADESC()

BEGIN_DATADESC( CItem_Crate )
	DEFINE_UTLVECTOR( m_crateSpewList, FIELD_EMBEDDED ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( item_crate, CItem_Crate );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CItem_Crate::Precache( void )
{
	if ( NULL_STRING == GetModelName() )
	{
		SetModelName( AllocPooledString( "models/items/item_item_crate.mdl" ) );
	}

	PropBreakablePrecacheAll( GetModelName() );

	for ( int i = 0; i < m_crateSpewList.Count(); i++ )
	{
		if ( m_crateSpewList[i].isEntity )
		{
			UTIL_PrecacheOther( STRING( m_crateSpewList[i].data ) );
		}
		else
		{
			PropBreakablePrecacheAll( m_crateSpewList[i].data );
		}
	}

	BaseClass::Precache();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CItem_Crate::Spawn( void )
{
	DisableAutoFade();
	Precache();
	SetModel( STRING( GetModelName() ) );
	BaseClass::Spawn();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CItem_Crate::OnBreak( const Vector &vecVelocity, const AngularImpulse &angVel, CBaseEntity *pBreaker, const CTakeDamageInfo &info )
{
	for ( int i = 0; i < m_crateSpewList.Count(); i++ )
	{
		// Give a little randomness...
		Vector vecOrigin;
		CollisionProp()->RandomPointInBounds( Vector( 0.25, 0.25, 0.25 ), Vector( 0.75, 0.75, 0.75 ), &vecOrigin );

		QAngle vecAngles;
		vecAngles.x = RandomFloat( -20.0f, 20.0f );
		vecAngles.y = RandomFloat( 0.0f, 260.0f );
		vecAngles.z = RandomFloat( -20.0f, 20.0f );

		if ( m_crateSpewList[i].isEntity )
		{
			CBaseEntity::Create( STRING( m_crateSpewList[i].data ), vecOrigin, vecAngles );
		}
		else
		{
			int nModelIndex = modelinfo->GetModelIndex( STRING( m_crateSpewList[i].data ) );
			if ( nModelIndex < 0 )
				continue;

			CPASFilter filter( WorldSpaceCenter() );
			// Preset props exist on the clients only, for looks, and take the crate's skin number.
			te->PhysicsProp( filter, -1, nModelIndex, m_nSkin, vecOrigin, vecAngles, vecVelocity, 2, GetEffects() );
		}
	}
}
