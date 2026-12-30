//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Dispenses one prop per Activate input (soda machines). "capacity" is how many it holds, 15 unless the
//			map says otherwise; a negative number never runs out. Without a "spawnmodel" the entity removes itself.
//
//=============================================================================//

#include "cbase.h"
#include "eventqueue.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CEnv_Dispenser : public CPointEntity
{
public:
	DECLARE_CLASS( CEnv_Dispenser, CBaseEntity );
	DECLARE_DATADESC();

	CEnv_Dispenser() :
		m_iCapacity( 15 ),
		m_iSkinMin( 0 ),
		m_iSkinMax( 0 ),
		m_bIsSoda( false )
	{
	}

	virtual bool KeyValue( const char *szKeyName, const char *szValue )
	{
		if ( FStrEq( szKeyName, "spawnangles" ) )
		{
			UTIL_StringToVector( (float *)GetLocalAngles().Base(), szValue );
			return true;
		}

		return BaseClass::KeyValue( szKeyName, szValue );
	}

	virtual void Spawn()
	{
		if ( m_iszSpawnModel == NULL_STRING )
		{
			UTIL_Remove( this );
			return;
		}

		PrecacheModel( STRING( m_iszSpawnModel ) );
		BaseClass::Spawn();

		// Soda cans become prop_soda, which heals. Everything else is a plain prop_physics_override.
		m_bIsSoda = m_bIsSoda || FStrEq( STRING( m_iszSpawnModel ), "models/props_junk/popcan01a.mdl" );
	}

	void InputActivate( inputdata_t &inputdata )
	{
		if ( !m_iCapacity )
		{
			// Fires on the next Activate after the last prop came out, not together with it.
			m_OnEmpty.FireOutput( this, this );
			return;
		}

		if ( inputdata.pActivator && inputdata.pActivator->IsPlayer() )
		{
			// Counted by the BMS_CAFFEINE_FREAK achievement (bms_achievements.cpp).
			IGameEvent *event = gameeventmanager->CreateEvent( "player_soda_machine" );
			if ( event )
			{
				gameeventmanager->FireEvent( event );
			}
		}

		CBaseEntity *pProp;
		if ( m_bIsSoda )
		{
			pProp = CBaseEntity::CreateNoSpawn( "prop_soda", GetLocalOrigin(), GetLocalAngles(), this );
		}
		else
		{
			pProp = CBaseEntity::CreateNoSpawn( "prop_physics_override", GetLocalOrigin(), GetLocalAngles(), this );
		}

		if ( !pProp )
			return;

		pProp->KeyValue( "model", STRING( m_iszSpawnModel ) );
		pProp->KeyValue( "skin", RandomInt( m_iSkinMin, m_iSkinMax ) );
		pProp->KeyValue( "fademindist", "850" );
		pProp->KeyValue( "fademaxdist", "1024" );
		DispatchSpawn( pProp );
		pProp->Activate();
		pProp->SetCollisionGroup( COLLISION_GROUP_WEAPON );

		m_iCapacity--;
	}

	void InputBreak( inputdata_t &inputdata )
	{
		m_OnBreak.FireOutput( this, this );

		for ( int i = m_iCapacity; i > 0; i-- )
		{
			// Throws out everything that is left, one every 0.05 s.
			g_EventQueue.AddEvent( this, "Activate", variant_t(), i * 0.05, this, this );
		}
	}

private:
	string_t m_iszSpawnModel;
	int m_iCapacity;
	int m_iSkinMin;
	int m_iSkinMax;
	COutputEvent m_OnBreak;
	COutputEvent m_OnEmpty;
	bool m_bIsSoda;
};

BEGIN_DATADESC( CEnv_Dispenser )
	DEFINE_KEYFIELD( m_iszSpawnModel, FIELD_STRING, "spawnmodel" ),
	DEFINE_KEYFIELD( m_iCapacity, FIELD_INTEGER, "capacity" ),
	DEFINE_KEYFIELD( m_iSkinMin, FIELD_INTEGER, "skinmin" ),
	DEFINE_KEYFIELD( m_iSkinMax, FIELD_INTEGER, "skinmax" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Activate", InputActivate ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Break", InputBreak ),
	DEFINE_OUTPUT( m_OnBreak, "OnBreak" ),
	DEFINE_OUTPUT( m_OnEmpty, "OnEmpty" ),
	DEFINE_KEYFIELD( m_bIsSoda, FIELD_BOOLEAN, "soda" ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( env_dispenser, CEnv_Dispenser );
