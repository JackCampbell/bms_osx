//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Brush volume that scatters "minecount" env_mine entities over the ground inside it when it
//			spawns. Mines are sunk 19 to 21 units into the floor, and only go on world geometry.
//
//=============================================================================//

#include "cbase.h"
#include "triggers.h"
#include "collisionutils.h"
#include "utlvector.h"
#include "saverestore_utlvector.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define SF_MINEFIELD_UNIFORM		0x1000				// even grid instead of random spots
#define SF_MINEFIELD_ALLOW_OVERLAP	0x2000				// random mode only

extern ConVar sk_mine_bounds_xy;

class CFuncMineField : public CBaseTrigger
{
public:
	DECLARE_CLASS( CFuncMineField, CBaseTrigger );
	DECLARE_DATADESC();

	virtual void Spawn( void )
	{
		BaseClass::Spawn();
		InitTrigger();

		if ( !m_bGeneratedMines )
		{
			m_bGeneratedMines = true;

			if ( HasSpawnFlags( SF_MINEFIELD_UNIFORM ) )
			{
				GenerateUniformMinePositions();
			}
			else
			{
				GenerateRandomMinePositions();
			}
		}

		m_takedamage = DAMAGE_NO;
	}

	void GenerateRandomMinePositions( void )
	{
		// Ten retries for the whole field, not per mine. After that mines may overlap, and spots that miss the
		// ground are dropped, so there can be fewer than "minecount".
		int nRetries = HasSpawnFlags( SF_MINEFIELD_ALLOW_OVERLAP ) ? 0 : 10;

		for ( int i = m_iMineCount; i > 0; i-- )
		{
			float x = random->RandomFloat( 0.0f, 1.0f );
			float y = random->RandomFloat( 0.0f, 1.0f );

			Vector vecStart, vecEnd;
			CollisionProp()->NormalizedToWorldSpace( Vector( x, y, 1.0f ), &vecStart );
			CollisionProp()->NormalizedToWorldSpace( Vector( x, y, 0.0f ), &vecEnd );

			trace_t tr;
			UTIL_TraceLine( vecStart, vecEnd, MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_NONE, &tr );

			bool bCanRetry = ( nRetries > 0 );
			if ( tr.startsolid || !tr.DidHitWorld() || ( bCanRetry && CheckOverlap( tr.endpos ) ) )
			{
				if ( bCanRetry )
				{
					nRetries--;
					i++;
				}
				continue;
			}

			CreateMine( tr.endpos );
		}
	}

	void GenerateUniformMinePositions( void )
	{
		// Always a full square grid, so there can be more than "minecount": 10 gives 4 x 4 = 16 mines.
		float flStep = 1.0f / ceilf( sqrtf( (float)m_iMineCount ) );
		float flStart = flStep * 0.5f;
		int nRetries = 10;

		Vector vecStart, vecEnd;
		for ( float x = flStart; x <= 1.0f; x += flStep )
		{
			for ( float y = flStart; y <= 1.0f; y += flStep )
			{
				float flX = clamp( random->RandomFloat( -m_flRx, m_flRx ) * 0.01f + x, 0.0f, 1.0f );
				float flY = clamp( random->RandomFloat( -m_flRy, m_flRy ) * 0.01f + y, 0.0f, 1.0f );

				CollisionProp()->NormalizedToWorldSpace( Vector( flX, flY, 1.0f ), &vecStart );
				CollisionProp()->NormalizedToWorldSpace( Vector( flX, flY, 0.0f ), &vecEnd );

				trace_t tr;
				UTIL_TraceLine( vecStart, vecEnd, MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_NONE, &tr );

				if ( !tr.startsolid && tr.DidHitWorld() )
				{
					Vector vecPos = tr.endpos - Vector( 0, 0, RandomFloat( 19.0f, 21.0f ) );
					CBaseEntity *pMine = CBaseEntity::Create( "env_mine", vecPos, vec3_angle, this );
					if ( pMine )
					{
						m_vMineList.AddToTail( pMine );
					}
				}
				else if ( nRetries > 0 )
				{
					nRetries--;
					y -= flStep;
				}
			}
		}
	}

	void InputMineDetonated( inputdata_t &inputdata )
	{
		CBaseEntity *pMine = inputdata.value.Entity();
		if ( pMine )
		{
			m_vMineList.FindAndRemove( pMine );
		}
	}

	inline bool CheckOverlap( const Vector &vecPos );
#ifndef _MSC_VER
	inline bool CheckMine( int j, const Vector &vecPos, const Vector &vecBounds );
#endif
	inline void CreateMine( const Vector &vecPos );

private:
	int		m_iMineCount;
	bool	m_bGeneratedMines;
	float	m_flRx;
	float	m_flRy;
	CUtlVector<EHANDLE> m_vMineList;
};

inline bool CFuncMineField::CheckOverlap( const Vector &vecPos )
{
	float flBoundsXY = sk_mine_bounds_xy.GetFloat() * 0.5f;
	float flBoundsZ = sk_mine_bounds_xy.GetFloat() * 0.5f;
	Vector vecBounds( flBoundsXY, flBoundsXY, flBoundsZ );

	for ( int j = m_vMineList.Count() - 1; j >= 0; j-- )
	{
#ifdef _MSC_VER
		if ( m_vMineList[j].Get() )
		{
			const Vector &vecMineOrigin = m_vMineList[j]->GetAbsOrigin();
			if ( IsBoxIntersectingBox( vecMineOrigin - vecBounds, vecMineOrigin + vecBounds, vecPos - vecBounds, vecPos + vecBounds ) )
			{
				return true;
			}
		}
		else
		{
			m_vMineList.FastRemove( j );
		}
#else
		if ( CheckMine( j, vecPos, vecBounds ) )
		{
			return true;
		}
#endif
	}

	return false;
}

#ifndef _MSC_VER
inline bool CFuncMineField::CheckMine( int j, const Vector &vecPos, const Vector &vecBounds )
{
	CBaseEntity *pMine = m_vMineList[j];
	if ( pMine )
	{
		const Vector &vecMineOrigin = pMine->GetAbsOrigin();
		return IsBoxIntersectingBox( vecMineOrigin - vecBounds, vecMineOrigin + vecBounds, vecPos - vecBounds, vecPos + vecBounds );
	}

	m_vMineList.FastRemove( j );
	return false;
}
#endif

inline void CFuncMineField::CreateMine( const Vector &vecPos )
{
	CBaseEntity *pMine = CBaseEntity::Create( "env_mine", vecPos - Vector( 0, 0, RandomFloat( 19.0f, 21.0f ) ), vec3_angle, this );
	if ( pMine )
	{
		m_vMineList.AddToTail( pMine );
	}
}

LINK_ENTITY_TO_CLASS( func_minefield, CFuncMineField );

BEGIN_DATADESC( CFuncMineField )
	DEFINE_KEYFIELD( m_flRx, FIELD_FLOAT, "ranx" ),		// grid only: random shift in percent of the brush size
	DEFINE_KEYFIELD( m_flRy, FIELD_FLOAT, "rany" ),
	DEFINE_KEYFIELD( m_iMineCount, FIELD_INTEGER, "minecount" ),
	DEFINE_INPUTFUNC( FIELD_EHANDLE, "MineDetonated", InputMineDetonated ),
	DEFINE_FIELD( m_bGeneratedMines, FIELD_BOOLEAN ),
	DEFINE_UTLVECTOR( m_vMineList, FIELD_EHANDLE ),
END_DATADESC()
