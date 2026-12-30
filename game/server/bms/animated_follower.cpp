//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Animating entity that sticks to the nearest hitbox bone of another
//			animating entity and follows it.
//
//=============================================================================//

#include "cbase.h"
#include "baseanimating.h"
#include "bone_setup.h"
#include "collisionutils.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CAnimatedFollower : public CBaseAnimating
{
public:
	DECLARE_CLASS( CAnimatedFollower, CBaseAnimating );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CAnimatedFollower()
	{
		m_nParentEntIndex = -1;
		m_flHitBoxScale = 1.0f;
	}

	virtual void Spawn( void )
	{
		BaseClass::Spawn();

		if ( !AttachAnimatedFollower( dynamic_cast<CBaseAnimating *>( CBaseEntity::Instance( m_nParentEntIndex ) ) ) )
		{
			// No valid "followentindex" (an entity index, not a name)
			RemoveDeferred();
		}
	}

	mstudiobbox_t *FindClosestHitbox( const Vector &vecStart, CBaseAnimating *pParent )
	{
		CStudioHdr *pParentHdr = pParent->GetModelPtr();
		if ( !pParentHdr || pParentHdr->numbones() <= 0 )
			return NULL;

		mstudiohitboxset_t *set = pParentHdr->pHitboxSet( pParent->GetHitboxSet() );
		if ( !set || set->numhitboxes <= 0 )
			return NULL;

		mstudiobbox_t *pBestBox = NULL;
		float flBestDist = FLT_MAX;
		for ( int i = 0; i < set->numhitboxes; i++ )
		{
			mstudiobbox_t *pBox = set->pHitbox( i );
			if ( pBox->bone >= MAXSTUDIOBONES )
				continue;

			Vector vecBonePos;
			QAngle angBone;
			pParent->GetBonePosition( pBox->bone, vecBonePos, angBone );

			trace_t tr;
			IntersectRayWithBox( vecStart, vecBonePos, vecBonePos + pBox->bbmin, vecBonePos + pBox->bbmax, 0.0f, &tr );

			float flDist = ( tr.endpos - vecStart ).Length();
			if ( flDist < flBestDist )
			{
				flBestDist = flDist;
				pBestBox = pBox;
			}
		}

		return pBestBox;
	}

	bool AttachAnimatedFollower( CBaseAnimating *pParent )
	{
		if ( !pParent )
			return false;

		CStudioHdr *pStudioHdr = pParent->GetModelPtr();
		if ( !pStudioHdr || pStudioHdr->numbones() <= 0 )
			return false;

		Vector vecForward;
		AngleVectors( GetAbsAngles(), &vecForward );
		// Looks for the nearest hitbox from a point 16 units ahead of itself.
		Vector vecStart = GetAbsOrigin() + vecForward * 16.0f;

		mstudiobbox_t *pBestBox = FindClosestHitbox( vecStart, pParent );
		if ( !pBestBox )
			return false;

		CBoneCache *pCache = pParent->GetBoneCache();
		if ( !pCache )
			return false;

		matrix3x4_t *hitboxbones[MAXSTUDIOBONES];
		memset( hitboxbones, 0, sizeof( hitboxbones ) );
		pCache->ReadCachedBonePointers( hitboxbones, pStudioHdr->numbones() );

		matrix3x4_t *pBoneMatrix = hitboxbones[pBestBox->bone];
		if ( !pBoneMatrix )
			return false;

		m_nBone = pBestBox->bone;

		Vector vecWorldMins, vecWorldMaxs;
		TransformAABB( *pBoneMatrix, pBestBox->bbmin * m_flHitBoxScale, pBestBox->bbmax * m_flHitBoxScale, vecWorldMins, vecWorldMaxs );

		Vector vecClosest;
		CalcClosestPointOnAABB( vecWorldMins, vecWorldMaxs, GetAbsOrigin(), vecClosest );
		SetAbsOrigin( vecClosest );

		matrix3x4_t boneToWorld, localTransform;
		pParent->GetBoneTransform( m_nBone, boneToWorld );
		const matrix3x4_t &entToWorld = EntityToWorldTransform();
		{
			matrix3x4_t worldToBone;
			MatrixInvert( boneToWorld, worldToBone );
			ConcatTransforms( worldToBone, entToWorld, localTransform );
		}

		Vector vecLocal;
		QAngle angLocal;
		MatrixAngles( localTransform, angLocal, vecLocal );

		m_qAngleBoneLocalSpace.Set( angLocal );
		m_vOriginBoneLocalSpace.Set( vecLocal );

		FollowEntity( pParent, true );
		SetOwnerEntity( pParent );
		SetCollisionGroup( COLLISION_GROUP_DEBRIS );

		return true;
	}

	void InputChangeParent( inputdata_t &inputdata )
	{
		CBaseAnimating *pParent = dynamic_cast<CBaseAnimating *>( inputdata.value.Entity().Get() );
		if ( !pParent )
		{
			RemoveDeferred();
			return;
		}

		FollowEntity( pParent, true );
		SetOwnerEntity( pParent );
	}

private:
	CNetworkVar( Vector, m_vOriginBoneLocalSpace );
	CNetworkVar( QAngle, m_qAngleBoneLocalSpace );
	CNetworkVar( float, m_flDeathTime );
	CNetworkVar( int, m_nBone );
	int		m_nParentEntIndex;
	float	m_flHitBoxScale;
};

IMPLEMENT_SERVERCLASS_ST( CAnimatedFollower, DT_AnimatedFollower )
	SendPropVector( SENDINFO( m_vOriginBoneLocalSpace ), 8192 ),
	SendPropQAngles( SENDINFO( m_qAngleBoneLocalSpace ) ),
	SendPropFloat( SENDINFO( m_flDeathTime ) ),
	SendPropInt( SENDINFO( m_nBone ) ),
END_SEND_TABLE()

BEGIN_DATADESC( CAnimatedFollower )
	DEFINE_FIELD( m_vOriginBoneLocalSpace, FIELD_VECTOR ),
	DEFINE_FIELD( m_qAngleBoneLocalSpace, FIELD_VECTOR ),
	DEFINE_FIELD( m_flDeathTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_nBone, FIELD_INTEGER ),
	DEFINE_KEYFIELD( m_nParentEntIndex, FIELD_INTEGER, "followentindex" ),
	DEFINE_KEYFIELD( m_flHitBoxScale, FIELD_FLOAT, "hitboxscale" ),
	// Sent when the parent becomes a ragdoll (physics_prop_ragdoll.cpp), so the follower stays on the corpse.
	DEFINE_INPUTFUNC( FIELD_EHANDLE, "changeparent", InputChangeParent ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( animated_follower, CAnimatedFollower );
