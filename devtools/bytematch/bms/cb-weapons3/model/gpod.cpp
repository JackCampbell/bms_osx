#include "cbase.h"
#include "props.h"
#include "tier0/memdbgon.h"

// grunt pod spawn-position variants; compare each with retail CXenGruntPod::InputBreakNSpawn (0x824110)
struct GP : public CBreakableProp
{
	void V0( inputdata_t &inputdata );
	void VA( inputdata_t &inputdata );
	void VB( inputdata_t &inputdata );
	void VC( inputdata_t &inputdata );
	void VD( inputdata_t &inputdata );
	void VE( inputdata_t &inputdata );
	void VF( inputdata_t &inputdata );
	void VG( inputdata_t &inputdata );
	void VH( inputdata_t &inputdata );
	void VI( inputdata_t &inputdata );
	void VJ( inputdata_t &inputdata );
	void VK( inputdata_t &inputdata );
	string_t m_szSpawnEntityName;
};

void GP::V0( inputdata_t &inputdata )
{
	CBaseEntity *pEntity = CreateEntityByName( STRING( m_szSpawnEntityName ) );
	if ( pEntity )
	{
		const Vector &vecOrigin = GetAbsOrigin();
		pEntity->SetAbsOrigin( Vector( vecOrigin.x, vecOrigin.y, vecOrigin.z + 100 ) );
		DispatchSpawn( pEntity );
	}
	CTakeDamageInfo info;
	Break( this, info );
}

void GP::VA( inputdata_t &inputdata )
{
	CBaseEntity *pEntity = CreateEntityByName( STRING( m_szSpawnEntityName ) );
	if ( pEntity )
	{
		Vector vecOrigin = GetAbsOrigin();
		pEntity->SetAbsOrigin( Vector( vecOrigin.x, vecOrigin.y, vecOrigin.z + 100 ) );
		DispatchSpawn( pEntity );
	}
	CTakeDamageInfo info;
	Break( this, info );
}

void GP::VB( inputdata_t &inputdata )
{
	CBaseEntity *pEntity = CreateEntityByName( STRING( m_szSpawnEntityName ) );
	if ( pEntity )
	{
		const Vector &vecOrigin = GetAbsOrigin();
		Vector vecPos( vecOrigin.x, vecOrigin.y, vecOrigin.z + 100 );
		pEntity->SetAbsOrigin( vecPos );
		DispatchSpawn( pEntity );
	}
	CTakeDamageInfo info;
	Break( this, info );
}

void GP::VC( inputdata_t &inputdata )
{
	CBaseEntity *pEntity = CreateEntityByName( STRING( m_szSpawnEntityName ) );
	if ( pEntity )
	{
		const Vector &vecOrigin = GetAbsOrigin();
		pEntity->SetAbsOrigin( Vector( vecOrigin.x, vecOrigin.y, 100 + vecOrigin.z ) );
		DispatchSpawn( pEntity );
	}
	CTakeDamageInfo info;
	Break( this, info );
}

void GP::VD( inputdata_t &inputdata )
{
	CBaseEntity *pEntity = CreateEntityByName( STRING( m_szSpawnEntityName ) );
	if ( pEntity )
	{
		const Vector &vecOrigin = GetAbsOrigin();
		float z = vecOrigin.z + 100;
		pEntity->SetAbsOrigin( Vector( vecOrigin.x, vecOrigin.y, z ) );
		DispatchSpawn( pEntity );
	}
	CTakeDamageInfo info;
	Break( this, info );
}

void GP::VE( inputdata_t &inputdata )
{
	CBaseEntity *pEntity = CreateEntityByName( STRING( m_szSpawnEntityName ) );
	if ( pEntity )
	{
		const Vector &vecOrigin = GetAbsOrigin();
		pEntity->SetAbsOrigin( vecOrigin + Vector( 0, 0, 100 ) );
		DispatchSpawn( pEntity );
	}
	CTakeDamageInfo info;
	Break( this, info );
}

void GP::VF( inputdata_t &inputdata )
{
	CBaseEntity *pEntity = CreateEntityByName( STRING( m_szSpawnEntityName ) );
	if ( pEntity )
	{
		Vector vecPos;
		vecPos.z = GetAbsOrigin().z + 100;
		vecPos.y = GetAbsOrigin().y;
		vecPos.x = GetAbsOrigin().x;
		pEntity->SetAbsOrigin( vecPos );
		DispatchSpawn( pEntity );
	}
	CTakeDamageInfo info;
	Break( this, info );
}

void GP::VG( inputdata_t &inputdata )
{
	CBaseEntity *pEntity = CreateEntityByName( STRING( m_szSpawnEntityName ) );
	if ( pEntity )
	{
		const Vector &vecOrigin = GetAbsOrigin();
		const float flHeight = 100.0f;
		pEntity->SetAbsOrigin( Vector( vecOrigin.x, vecOrigin.y, vecOrigin.z + flHeight ) );
		DispatchSpawn( pEntity );
	}
	CTakeDamageInfo info;
	Break( this, info );
}

void GP::VH( inputdata_t &inputdata )
{
	CBaseEntity *pEntity = CreateEntityByName( STRING( m_szSpawnEntityName ) );
	if ( pEntity )
	{
		const Vector &vecOrigin = GetAbsOrigin();
		float z = vecOrigin.z;
		z += 100;
		pEntity->SetAbsOrigin( Vector( vecOrigin.x, vecOrigin.y, z ) );
		DispatchSpawn( pEntity );
	}
	CTakeDamageInfo info;
	Break( this, info );
}

void GP::VI( inputdata_t &inputdata )
{
	CBaseEntity *pEntity = CreateEntityByName( STRING( m_szSpawnEntityName ) );
	if ( pEntity )
	{
		const Vector &vecOrigin = GetAbsOrigin();
		pEntity->SetAbsOrigin( Vector( vecOrigin.x, vecOrigin.y, vecOrigin.z + 100.0 ) );
		DispatchSpawn( pEntity );
	}
	CTakeDamageInfo info;
	Break( this, info );
}

void GP::VJ( inputdata_t &inputdata )
{
	CBaseEntity *pEntity = CreateEntityByName( STRING( m_szSpawnEntityName ) );
	if ( pEntity )
	{
		const Vector &vecOrigin = GetAbsOrigin();
		pEntity->SetAbsOrigin( Vector( vecOrigin[0], vecOrigin[1], vecOrigin[2] + 100 ) );
		DispatchSpawn( pEntity );
	}
	CTakeDamageInfo info;
	Break( this, info );
}

void GP::VK( inputdata_t &inputdata )
{
	CBaseEntity *pEntity = CreateEntityByName( STRING( m_szSpawnEntityName ) );
	if ( pEntity )
	{
		const Vector &vecOrigin = GetAbsOrigin();
		Vector vecUp( 0, 0, 100 );
		pEntity->SetAbsOrigin( vecOrigin + vecUp );
		DispatchSpawn( pEntity );
	}
	CTakeDamageInfo info;
	Break( this, info );
}
