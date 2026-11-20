//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Brush volume that scatters env_mine entities over the ground below it
//
//=============================================================================//

#include "cbase.h"
#include "triggers.h"
#include "collisionutils.h"
#include "utlvector.h"
#include "saverestore_utlvector.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define SF_MINEFIELD_UNIFORM		0x1000
#define SF_MINEFIELD_ALLOW_OVERLAP	0x2000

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
			if ( !tr.startsolid && tr.DidHitWorld() )
			{
				if ( bCanRetry && CheckOverlap( tr.endpos ) )
				{
					nRetries--;
					i++;
					continue;
				}

				CBaseEntity *pMine = CBaseEntity::Create( "env_mine", tr.endpos - Vector( 0, 0, RandomFloat( 19.0f, 21.0f ) ), vec3_angle, this );
				if ( pMine )
				{
					m_vMineList.AddToTail( pMine );
				}
			}
			else if ( bCanRetry )
			{
				nRetries--;
				i++;
			}
		}
	}

	void GenerateUniformMinePositions( void )
	{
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
					CBaseEntity *pMine = CBaseEntity::Create( "env_mine", tr.endpos - Vector( 0, 0, RandomFloat( 19.0f, 21.0f ) ), vec3_angle, this );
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
		CBaseEntity *pMine = m_vMineList[j];
		if ( !pMine )
		{
			m_vMineList.FastRemove( j );
			continue;
		}

		const Vector &vecMineOrigin = pMine->GetAbsOrigin();
		if ( IsBoxIntersectingBox( vecMineOrigin - vecBounds, vecMineOrigin + vecBounds, vecPos - vecBounds, vecPos + vecBounds ) )
		{
			return true;
		}
	}

	return false;
}

LINK_ENTITY_TO_CLASS( func_minefield, CFuncMineField );

BEGIN_DATADESC( CFuncMineField )
	DEFINE_KEYFIELD( m_flRx, FIELD_FLOAT, "ranx" ),
	DEFINE_KEYFIELD( m_flRy, FIELD_FLOAT, "rany" ),
	DEFINE_KEYFIELD( m_iMineCount, FIELD_INTEGER, "minecount" ),
	DEFINE_INPUTFUNC( FIELD_EHANDLE, "MineDetonated", InputMineDetonated ),
	DEFINE_FIELD( m_bGeneratedMines, FIELD_BOOLEAN ),
	DEFINE_UTLVECTOR( m_vMineList, FIELD_EHANDLE ),
END_DATADESC()
