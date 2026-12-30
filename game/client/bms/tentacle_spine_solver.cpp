//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Not used by anything. Bone chain for a tentacle spine: turns a list of world-space points into
//			parent-relative bone positions and rotations.
//
//=============================================================================//

#include "cbase.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define TENTACLE_SPINE_MAX_POINTS	128

class CTentacleSpineSolver
{
public:
	CTentacleSpineSolver();

	virtual void	Init() {}
	virtual void	Shutdown() {}

	void			BuildBones( Vector *pPos, Quaternion *pQ );

	vec_t			m_vecPoints[TENTACLE_SPINE_MAX_POINTS][3];
	float			m_flUnused;
	int				m_nBones;
	int				m_nTipPoint;
	EHANDLE			m_hEntity;
	CInterpolatedVarArray< Vector, TENTACLE_SPINE_MAX_POINTS > m_iv_vecPoints;
};

CTentacleSpineSolver::CTentacleSpineSolver()
{
	m_iv_vecPoints.Setup( m_vecPoints, LATCH_SIMULATION_VAR );
}

void CTentacleSpineSolver::BuildBones( Vector *pPos, Quaternion *pQ )
{
	C_BaseEntity *pEntity = m_hEntity.Get();
	if ( !pEntity )
		return;

	matrix3x4_t matParent = pEntity->EntityToWorldTransform();

	Vector vecPoint;
	Vector vecForward;
	Vector vecRight, vecUp;
	QAngle angles;

	Vector *pPoints = (Vector *)m_vecPoints;
	VectorVectors( pPoints[m_nTipPoint] - pPoints[0], vecRight, vecUp );

	Vector *pCurr = pPoints;
	for ( int i = 0; i < m_nBones; i++ )
	{
		VectorCopy( *pCurr, vecPoint );
		VectorITransform( vecPoint, matParent, pPos[i] );

		Vector *pNext = &pPoints[i + 1];
		vecForward = *pNext - vecPoint;
		VectorNormalize( vecForward );

		VectorMA( vecRight, -DotProduct( vecForward, vecRight ), vecForward, vecRight );
		VectorNormalize( vecRight );

		VectorAngles( vecForward, vecRight, angles );
		AngleQuaternion( TransformAnglesToLocalSpace( angles, matParent ), pQ[i] );
		AngleMatrix( angles, vecPoint, matParent );
		pCurr = pNext;
	}

	vecForward = pPoints[m_nTipPoint] - pPoints[m_nBones];
	VectorNormalize( vecForward );

	VectorAngles( vecForward, Vector( 0, 0, 1 ), angles );
	QAngle angLocal = TransformAnglesToLocalSpace( angles, matParent );
	AngleQuaternion( angLocal + QAngle( 0.0f, 15.0f, 90.0f ), pQ[m_nBones] );
}
