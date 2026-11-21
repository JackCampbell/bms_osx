//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client side of the Nihilanth: zap, heal and swipe beams.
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

class C_NPC_Nihilanth : public C_AI_BaseNPC
{
	DECLARE_CLASS( C_NPC_Nihilanth, C_AI_BaseNPC );
	DECLARE_CLIENTCLASS();

public:
	virtual void	OnDataChanged( DataUpdateType_t updateType );
	virtual void	ReceiveMessage( int classID, bf_read &msg );

private:
	int		m_iLeftHandAttachment;
	int		m_iRightHandAttachment;
	int		m_iLeftBeamswipeAttachment;
	int		m_iRightBeamswipeAttachment;
	int		m_iBrainAttachment;
	int		m_iHealBeamAttachment;
	int		m_iUnused;
};

IMPLEMENT_CLIENTCLASS_DT( C_NPC_Nihilanth, DT_NPC_Nihilanth, CNPC_Nihilanth )
END_RECV_TABLE()

#define NIHILANTHFX_ZAPBEAMS	0
#define NIHILANTHFX_HEALBEAM	2
#define NIHILANTHFX_BEAMSWIPE	3

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : updateType - 
//-----------------------------------------------------------------------------
void C_NPC_Nihilanth::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );

	m_iLeftHandAttachment = LookupAttachment( "Hand_L" );
	m_iRightHandAttachment = LookupAttachment( "Hand_R" );
	m_iLeftBeamswipeAttachment = LookupAttachment( "Beamswipe_L" );
	m_iRightBeamswipeAttachment = LookupAttachment( "Beamswipe_R" );
	m_iBrainAttachment = LookupAttachment( "brain" );
	m_iHealBeamAttachment = LookupAttachment( "brain" );
}

//-----------------------------------------------------------------------------
// Purpose: Receive messages from the server
//-----------------------------------------------------------------------------
inline void C_NPC_Nihilanth::ReceiveMessage( int classID, bf_read &msg )
{
	// Is the message for a sub-class?
	if ( classID != GetClientClass()->m_ClassID )
	{
		BaseClass::ReceiveMessage( classID, msg );
		return;
	}

	int messageType = msg.ReadByte();
	switch( messageType )
	{
	case NIHILANTHFX_ZAPBEAMS:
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
#ifdef _MSC_VER
				VectorNormalize( vecForward );
#else
				vecForward.NormalizeInPlace();
#endif

				Vector vecRight, vecUp;
				VectorVectors( vecForward, vecRight, vecUp );

				CNewParticleEffect *pEffect = ParticleProp()->Create( "nihilanth_beam", PATTACH_POINT_FOLLOW, nAttachment );
				if ( pEffect )
				{
					pEffect->SetControlPoint( 0, vecStart );
					pEffect->SetControlPoint( 1, vecEndPos );
					pEffect->SetControlPointOrientation( 0, vecForward, vecRight, vecUp );
					pEffect->SetControlPointOrientation( 1, -vecForward, -vecRight, -vecUp );
				}
				else
				{
					DevMsg( "NIHILANTH_ZAP_BEAMS Effect creation failure!\n" );
				}
			}
		}
		break;

	case NIHILANTHFX_HEALBEAM:
		{
			Vector vecEndPos;
			msg.ReadBitVec3Coord( vecEndPos );

			Vector vecStart;
			QAngle vecAngles;
			GetAttachment( m_iHealBeamAttachment, vecStart, vecAngles );

			Vector vecForward;
			vecForward = vecEndPos - vecStart;
#ifdef _MSC_VER
			VectorNormalize( vecForward );
#else
			vecForward.NormalizeInPlace();
#endif

			Vector vecRight, vecUp;
			VectorVectors( vecForward, vecRight, vecUp );

			CNewParticleEffect *pEffect = ParticleProp()->Create( "nihilanth_heal_beam", PATTACH_POINT_FOLLOW, m_iHealBeamAttachment );
			if ( pEffect )
			{
				pEffect->SetControlPoint( 0, vecStart );
				pEffect->SetControlPoint( 1, vecEndPos );
				pEffect->SetControlPointOrientation( 0, vecForward, vecRight, vecUp );
				pEffect->SetControlPointOrientation( 1, -vecForward, -vecRight, -vecUp );
			}
			else
			{
				DevMsg( "NIHILANTH_HEAL_BEAMS Effect creation failure!\n" );
			}
		}
		break;

	case NIHILANTHFX_BEAMSWIPE:
		{
			bool bRightHand = msg.ReadByte() != 0;
			int nAttachment = bRightHand ? m_iRightHandAttachment : m_iLeftHandAttachment;

			Vector vecEndPos;
			msg.ReadBitVec3Coord( vecEndPos );

			for ( int i = 0; i < 2; i++ )
			{
				Vector vecStart;
				QAngle vecAngles;
				GetAttachment( nAttachment, vecStart, vecAngles );

				Vector vecForward;
				vecForward = vecEndPos - vecStart;
#ifdef _MSC_VER
				VectorNormalize( vecForward );
#else
				vecForward.NormalizeInPlace();
#endif

				Vector vecRight, vecUp;
				VectorVectors( vecForward, vecRight, vecUp );

				CNewParticleEffect *pEffect = ParticleProp()->Create( "nihilanth_heal_beam", PATTACH_POINT_FOLLOW, nAttachment );
				if ( pEffect )
				{
					pEffect->SetControlPoint( 0, vecStart );
					pEffect->SetControlPoint( 1, vecEndPos );
					pEffect->SetControlPointOrientation( 0, vecForward, vecRight, vecUp );
					pEffect->SetControlPointOrientation( 1, -vecForward, -vecRight, -vecUp );
				}
				else
				{
					DevMsg( "nihilanth_beamswipe Effect creation failure!\n" );
				}
			}
		}
		break;
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
static void NihilanthDispelCallback( const CEffectData &data )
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

DECLARE_CLIENT_EFFECT( "NihilanthDispel", NihilanthDispelCallback );
