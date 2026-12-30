//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client side of the alien slave (vortigaunt): arm and zap beams,
//			possession eye glow and the alien controller's telekinesis link.
//
//=============================================================================//

#include "cbase.h"
#include "c_ai_basenpc.h"
#include "c_te_effect_dispatch.h"
#include "fx_quad.h"
#include "particle_property.h"
#include "particles_new.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Only for npc_alien_slave_dummy. The vortigaunts in the maps are npc_xortEB and don't use this class.
class C_NPC_AlienSlave : public C_AI_BaseNPC
{
	DECLARE_CLASS( C_NPC_AlienSlave, C_AI_BaseNPC );
	DECLARE_CLIENTCLASS();

public:
	C_NPC_AlienSlave() : m_pEyeEffect( NULL ), m_pTelekinesisEffect( NULL )
	{
	}

	virtual void	OnDataChanged( DataUpdateType_t updateType );
	virtual void	ClientThink( void );
	virtual void	ReceiveMessage( int classID, bf_read &msg );

private:
	int					m_iLeftHandAttachment;
	int					m_iRightHandAttachment;
	CNewParticleEffect	*m_pEyeEffect;
	CNewParticleEffect	*m_pTelekinesisEffect;
	bool				m_bIsPossessed;
	EHANDLE				m_hAlienControllerOwner;
};

IMPLEMENT_CLIENTCLASS_DT( C_NPC_AlienSlave, DT_NPC_AlienSlave, CNPC_AlienSlave )
	RecvPropBool( RECVINFO( m_bIsPossessed ) ),
	RecvPropEHandle( RECVINFO( m_hAlienControllerOwner ) ),
END_RECV_TABLE()

#define ALIENSLAVEFX_ARMBEAM	0						// Arm to the ground, while charging
#define ALIENSLAVEFX_ZAPBEAM	1						// Both hands to the target

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : updateType - 
//-----------------------------------------------------------------------------
void C_NPC_AlienSlave::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );

	m_iLeftHandAttachment = LookupAttachment( "leftclaw" );
	m_iRightHandAttachment = LookupAttachment( "rightclaw" );

	if ( m_bIsPossessed )
	{
		if ( !m_pEyeEffect )
		{
			m_pEyeEffect = ParticleProp()->Create( "vortigaunt_evil_eye_test", PATTACH_POINT_FOLLOW, LookupAttachment( "eyes" ) );
		}
	}

	if ( !m_bIsPossessed && m_pEyeEffect )
	{
		ParticleProp()->StopEmission( m_pEyeEffect );
		m_pEyeEffect = NULL;
	}

	if ( m_hAlienControllerOwner && m_hAlienControllerOwner->IsAlive() && !m_pTelekinesisEffect )
	{
		m_pTelekinesisEffect = ParticleProp()->Create( "telekinesis", PATTACH_CUSTOMORIGIN, LookupAttachment( "eyes" ) );
	}

	if ( !( m_hAlienControllerOwner && m_hAlienControllerOwner->IsAlive() ) && m_pTelekinesisEffect )
	{
		ParticleProp()->StopEmission( m_pTelekinesisEffect );
		m_pTelekinesisEffect = NULL;
	}

	SetNextClientThink( CLIENT_THINK_ALWAYS );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void C_NPC_AlienSlave::ClientThink( void )
{
	if ( !IsAlive() || !m_hAlienControllerOwner || !m_hAlienControllerOwner->IsAlive() )
		return;

	if ( m_pTelekinesisEffect && m_pTelekinesisEffect->IsValid() && !m_pTelekinesisEffect->IsFinished() )
	{
		int iEyes = LookupAttachment( "eyes" );
		int iBrain = m_hAlienControllerOwner->LookupAttachment( "brain" );
		if ( iEyes == -1 || iBrain == -1 )
			return;

		Vector vecEyes, vecBrain;
		GetAttachment( iEyes, vecEyes );
		m_hAlienControllerOwner->GetAttachment( iBrain, vecBrain );

		Vector vecForward;
		vecForward = vecEyes - vecBrain;
		VectorNormalize( vecForward );

		Vector vecRight, vecUp;
		VectorVectors( vecForward, vecRight, vecUp );

		m_pTelekinesisEffect->SetControlPoint( 0, vecBrain );
		m_pTelekinesisEffect->SetControlPoint( 1, vecEyes );
		m_pTelekinesisEffect->SetControlPointOrientation( 0, vecForward, vecRight, vecUp );
		Vector vecNegUp = -vecUp;
		Vector vecNegRight = -vecRight;
		Vector vecNegForward = -vecForward;
		m_pTelekinesisEffect->SetControlPointOrientation( 1, vecNegForward, vecNegRight, vecNegUp );
	}
	else
	{
		m_pTelekinesisEffect = NULL;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Receive messages from the server
//-----------------------------------------------------------------------------
inline void C_NPC_AlienSlave::ReceiveMessage( int classID, bf_read &msg )
{
	// Is the message for a sub-class?
	if ( classID != GetClientClass()->m_ClassID )
	{
		BaseClass::ReceiveMessage( classID, msg );
		return;
	}

	if ( m_iLeftHandAttachment <= 0 || m_iRightHandAttachment <= 0 )
		return;

	int messageType = msg.ReadByte();
	switch( messageType )
	{
	case ALIENSLAVEFX_ARMBEAM:
		{
			int nIndex = msg.ReadLong();
			C_BaseEntity *pEnt = ClientEntityList().GetBaseEntityFromHandle( ClientEntityList().EntIndexToHandle( nIndex ) );
			if ( !pEnt )
				break;

			for ( int i = 0; i < 2; i++ )
			{
				int nAttachment = ( i ) ? m_iLeftHandAttachment : m_iRightHandAttachment;
				int nSide = ( i == 0 ) ? 1 : -1;

				Vector forward, right, up;
				AngleVectors( GetAbsAngles(), &forward, &right, &up );
				Vector vecSrc = GetAbsOrigin() + ( up * 36 + right * nSide * 16 + forward * 32 );

				trace_t *pBestTrace = NULL;
				float flDist = 1.0f;
				trace_t tr;
				for ( int j = 0; j < 4; j++ )
				{
					Vector vecAim;
					vecAim = forward * random->RandomFloat( -1, 1 ) + right * nSide * random->RandomFloat( 0, 1 ) + up * random->RandomFloat( -1, -0.25 );
					UTIL_TraceLine( vecSrc, vecSrc + vecAim * 256, MASK_SHOT, this, COLLISION_GROUP_NONE, &tr );

					if ( tr.DidHit() && !( tr.surface.flags & SURF_SKY ) && tr.fraction <= flDist )
					{
						// Points at tr, which the next try overwrites, so the last of the four traces is drawn, not the closest
						pBestTrace = &tr;
						flDist = tr.fraction;
					}
				}

				// Also skips the other hand
				if ( !pBestTrace || !pBestTrace->DidHit() )
					break;

				CNewParticleEffect *pEffect = pEnt->ParticleProp()->Create( "vortigaunt_beam_charge", PATTACH_POINT_FOLLOW, nAttachment );
				if ( pEffect )
				{
					Vector vecRight, vecUp;
					VectorVectors( pBestTrace->plane.normal, vecRight, vecUp );
					pEffect->SetControlPointOrientation( 1, pBestTrace->plane.normal, vecRight, vecUp );
					pEffect->SetControlPoint( 1, pBestTrace->endpos );
					UTIL_DecalTrace( pBestTrace, "ZapScorch" );
				}
			}
		}
		break;

	case ALIENSLAVEFX_ZAPBEAM:
		{
			int nIndex = msg.ReadLong();
			C_BaseEntity *pEnt = ClientEntityList().GetBaseEntityFromHandle( ClientEntityList().EntIndexToHandle( nIndex ) );
			if ( !pEnt )
				break;

			Vector vecEndPos;
			msg.ReadBitVec3Coord( vecEndPos );

			for ( int i = 0; i < 2; i++ )
			{
				int nAttachment = ( i ) ? m_iLeftHandAttachment : m_iRightHandAttachment;

				Vector vecStart;
				QAngle vecAngles;
				GetAttachment( nAttachment, vecStart, vecAngles );

				Vector vecForward;
				vecForward = vecEndPos - vecStart;
				VectorNormalize( vecForward );

				Vector vecRight, vecUp;
				VectorVectors( vecForward, vecRight, vecUp );

				CNewParticleEffect *pEffect = ParticleProp()->Create( "vortigaunt_beam", PATTACH_POINT_FOLLOW, nAttachment );
				if ( pEffect )
				{
					pEffect->SetControlPoint( 0, vecStart );
					pEffect->SetControlPoint( 1, vecEndPos );
					pEffect->SetControlPointOrientation( 0, vecForward, vecRight, vecUp );
					pEffect->SetControlPointOrientation( 1, -vecForward, -vecRight, -vecUp );
				}
			}
		}
		break;
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
// Green shock wave on the floor. Also used by the vortigaunts in npc_xort.cpp and npc_xortEB.cpp.
void DispelCallback( const CEffectData &data )
{
	// Kaboom!
	Vector startPos = data.m_vOrigin + Vector(0,0,16);
	Vector endPos = data.m_vOrigin + Vector(0,0,-64);

	trace_t tr;
	UTIL_TraceLine( startPos, endPos, MASK_SOLID_BRUSHONLY, NULL, COLLISION_GROUP_NONE, &tr );

	if ( tr.fraction < 1.0f )
	{
		//Add a ripple quad to the surface
		FX_AddQuad( tr.endpos + ( tr.plane.normal * 8.0f ), 
			Vector( 0, 0, 1 ), 
			64.0f, 
			600.0f, 
			0.8f,
			1.0f,	// start alpha
			0.0f,	// end alpha
			0.3f,
			random->RandomFloat( 0, 360 ),
			0.0f,
			Vector( 0.5f, 1.0f, 0.5f ), 
			0.75f, 
			"effects/ar2_altfire1b", 
			(FXQUAD_BIAS_SCALE|FXQUAD_BIAS_ALPHA|FXQUAD_COLOR_FADE) );
		
		//Add a ripple quad to the surface
		FX_AddQuad( tr.endpos + ( tr.plane.normal * 8.0f ), 
			Vector( 0, 0, 1 ), 
			16.0f, 
			300.0f,
			0.9f,
			1.0f,	// start alpha
			0.0f,	// end alpha
			0.9f,
			random->RandomFloat( 0, 360 ),
			0.0f,
			Vector( 0.5f, 1.0f, 0.5f ), 
			1.25f, 
			"effects/rollerglow", 
			(FXQUAD_BIAS_SCALE|FXQUAD_BIAS_ALPHA) );
	}
}

DECLARE_CLIENT_EFFECT( "VortDispel", DispelCallback );
