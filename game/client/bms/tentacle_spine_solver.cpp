//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Bone chain for a tentacle spine: turns a list of world-space points into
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

	Vector			m_vecPoints[TENTACLE_SPINE_MAX_POINTS];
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

	Vector *pPoints = m_vecPoints;
	Vector vecDir = pPoints[m_nTipPoint] - pPoints[0];
	Vector vecRight, vecUp;
	VectorVectors( vecDir, vecRight, vecUp );

	for ( int i = 0; i < m_nBones; i++ )
	{
		Vector vecPoint = pPoints[i];
		VectorITransform( vecPoint, matParent, pPos[i] );

		Vector vecForward = pPoints[i + 1] - vecPoint;
		VectorNormalize( vecForward );

		VectorMA( vecRight, -DotProduct( vecForward, vecRight ), vecForward, vecRight );
		VectorNormalize( vecRight );

		QAngle angles;
		VectorAngles( vecForward, vecRight, angles );
		QAngle angLocal = TransformAnglesToLocalSpace( angles, matParent );
		AngleQuaternion( angLocal, pQ[i] );
		AngleMatrix( angles, vecPoint, matParent );
	}

	Vector vecForward = pPoints[m_nTipPoint] - pPoints[m_nBones];
	VectorNormalize( vecForward );

	QAngle angles;
	VectorAngles( vecForward, Vector( 0, 0, 1 ), angles );
	QAngle angLocal = TransformAnglesToLocalSpace( angles, matParent );
	AngleQuaternion( QAngle( angLocal.x, angLocal.y + 15.0f, angLocal.z + 90.0f ), pQ[m_nBones] );
}
