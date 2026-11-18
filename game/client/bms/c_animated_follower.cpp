//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client side of an animating entity that follows a bone of its move parent.
//
//=============================================================================//

#include "cbase.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class C_AnimatedFollower : public C_BaseAnimating
{
public:
	DECLARE_CLASS( C_AnimatedFollower, C_BaseAnimating );
	DECLARE_CLIENTCLASS();

	virtual ~C_AnimatedFollower() {}

	virtual void GetAimEntOrigin( IClientEntity *pAttachedTo, Vector *pAbsOrigin, QAngle *pAbsAngles );

private:
	Vector	m_vOriginBoneLocalSpace;
	QAngle	m_qAngleBoneLocalSpace;
	float	m_flDeathTime;
	int		m_nBone;
};

IMPLEMENT_CLIENTCLASS_DT( C_AnimatedFollower, DT_AnimatedFollower, CAnimatedFollower )
	RecvPropVector( RECVINFO( m_vOriginBoneLocalSpace ) ),
	RecvPropVector( RECVINFO( m_qAngleBoneLocalSpace ) ),
	RecvPropFloat( RECVINFO( m_flDeathTime ) ),
	RecvPropInt( RECVINFO( m_nBone ) ),
END_RECV_TABLE()

//-----------------------------------------------------------------------------
// Purpose: Place ourselves at our bone of the move parent
//-----------------------------------------------------------------------------
void C_AnimatedFollower::GetAimEntOrigin( IClientEntity *pAttachedTo, Vector *pAbsOrigin, QAngle *pAbsAngles )
{
	C_BaseEntity *pMoveParent = GetMoveParent();
	if ( pMoveParent && pMoveParent->GetBaseAnimating() )
	{
		matrix3x4_t parentBone, localTransform;
		MatrixCopy( GetMoveParent()->GetBaseAnimating()->GetBone( m_nBone ), parentBone );
		AngleMatrix( m_qAngleBoneLocalSpace, m_vOriginBoneLocalSpace, localTransform );
		ConcatTransforms( parentBone, localTransform, GetBoneForWrite( 0 ) );
		MatrixAngles( GetBone( 0 ), *pAbsAngles, *pAbsOrigin );
		return;
	}

	BaseClass::GetAimEntOrigin( pAttachedTo, pAbsOrigin, pAbsAngles );
}
