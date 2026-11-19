//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client side of the BotAI NextBot NPCs: sequence and overlay layers are
//			networked compactly and animated on the client.
//
//=============================================================================//

#include "cbase.h"
#include "NextBot/C_NextBot.h"
#include "BotAIAnimationLayer.h"
#include "dt_utlvector_recv.h"
#include "activitylist.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar nb_stop( "nb_stop", "0", FCVAR_REPLICATED | FCVAR_CHEAT, "Stop all NextBots" );
ConVar nb_debug_anim( "nb_debug_anim", "0", FCVAR_CHEAT );

extern ConVar cl_showanimstate;
extern int GetActivityFlags( Activity activity );

EXTERN_RECV_TABLE( DT_BotAIAnimationLayer );

class C_BotAI : public C_NextBotCombatCharacter
{
public:
	DECLARE_CLASS( C_BotAI, C_NextBotCombatCharacter );
	DECLARE_CLIENTCLASS();

	C_BotAI();

	virtual void UnknownVirtual80( bool bArg );
	virtual CStudioHdr *OnNewModel();
	virtual float GetInterpolationAmount( int flags );
	virtual void UpdateClientSideAnimation();

	bool HasActivityFlag( int nFlag ) const { return m_iActivity != ACT_INVALID && m_iActivity != ACT_RESET && ( GetActivityFlags( (Activity)m_iActivity ) & nFlag ); }

	void UpdateMovementAnimation();
	void UpdateSequenceAnimation( bool bVisible );

	static void RecvProxy_SequenceStartTime( const CRecvProxyData *pData, void *pStruct, void *pOut );
	static void ResizeClientAnimatedOverlay( void *pStruct, int offsetToUtlVector, int len );

	int									m_iActivity;
	float								m_sequenceStartTime;
	bool								m_bSequenceChanged;
	float								m_flLastUnknown80Time;
	CUtlVector<CBotAIAnimationLayer>	m_clientAnimatedOverlay;
	int									m_iMoveYawPoseParam;
};

void C_BotAI::RecvProxy_SequenceStartTime( const CRecvProxyData *pData, void *pStruct, void *pOut )
{
	C_BotAI *pBot = (C_BotAI *)pStruct;
	float flOldStartTime = pBot->m_sequenceStartTime;
	RecvProxy_FloatToFloat( pData, pStruct, pOut );
	if ( flOldStartTime != pBot->m_sequenceStartTime )
	{
		pBot->m_bSequenceChanged = true;
	}
}

void C_BotAI::ResizeClientAnimatedOverlay( void *pStruct, int offsetToUtlVector, int len )
{
	C_BotAI *pBot = (C_BotAI *)pStruct;
	pBot->m_clientAnimatedOverlay.SetCount( len );
	pBot->SetNumAnimOverlays( len );

	for ( int i = 0; i < pBot->m_clientAnimatedOverlay.Count(); i++ )
	{
		pBot->m_clientAnimatedOverlay[i].Bind( pBot, i );
	}
}

IMPLEMENT_CLIENTCLASS_DT( C_BotAI, DT_BotAI, CBotAI )
	RecvPropUtlVector( "m_clientAnimatedOverlay", offsetof( C_BotAI, m_clientAnimatedOverlay ), sizeof( CBotAIAnimationLayer ),
		C_BotAI::ResizeClientAnimatedOverlay, UtlVectorTemplate< CBotAIAnimationLayer, CUtlMemory<CBotAIAnimationLayer> >::EnsureCapacity, 6,
		RecvPropDataTable( NULL, 0, 0, &REFERENCE_RECV_TABLE( DT_BotAIAnimationLayer ) ) ),
	RecvPropInt( RECVINFO( m_fFlags ) ),
	RecvPropInt( RECVINFO( m_nWaterLevel ) ),
	RecvPropFloat( RECVINFO( m_sequenceStartTime ), 0, C_BotAI::RecvProxy_SequenceStartTime ),
	RecvPropVectorXY( RECVINFO_NAME( m_vecNetworkOrigin, m_vecOrigin ) ),
	RecvPropFloat( RECVINFO_NAME( m_vecNetworkOrigin[2], m_vecOrigin[2] ) ),
	RecvPropFloat( RECVINFO_NAME( m_angNetworkAngles[0], m_angRotation[0] ) ),
	RecvPropFloat( RECVINFO_NAME( m_angNetworkAngles[1], m_angRotation[1] ) ),
	RecvPropFloat( RECVINFO_NAME( m_angNetworkAngles[2], m_angRotation[2] ) ),
END_RECV_TABLE()

C_BotAI::C_BotAI() :
	m_iActivity( ACT_INVALID ),
	m_sequenceStartTime( 0.0f ),
	m_bSequenceChanged( false ),
	m_flLastUnknown80Time( 0.0f ),
	m_iMoveYawPoseParam( -1 )
{
}

void C_BotAI::UnknownVirtual80( bool bArg )
{
	if ( bArg )
	{
		m_flLastUnknown80Time = gpGlobals->curtime;
	}
}

void C_BotAI::UpdateMovementAnimation()
{
	Vector vecVelocity;
	EstimateAbsVelocity( vecVelocity );

	CStudioHdr *pStudioHdr = GetModelPtr();
	if ( pStudioHdr && m_iMoveYawPoseParam )
	{
		Vector vecDir = vecVelocity;
		VectorNormalize( vecDir );

		QAngle angDir;
		VectorAngles( vecDir, angDir );
		SetPoseParameter( pStudioHdr, m_iMoveYawPoseParam, UTIL_AngleDiff( angDir.y, GetLocalAngles().y ) );
	}

	float flGroundSpeed = GetGroundSpeed();
	float flSpeed = vecVelocity.Length();

	if ( HasActivityFlag( 0x10 ) )
	{
		m_flPlaybackRate = RemapVal( TableCos( entindex() ), -1.0f, 1.0f, 0.9f, 1.1f );
		return;
	}

	if ( !HasActivityFlag( 0x01 ) && flGroundSpeed < flSpeed && 0.0f < flGroundSpeed && ( GetFlags() & FL_ONGROUND ) )
	{
		m_flPlaybackRate = clamp( flSpeed / flGroundSpeed, -4.0f, 4.0f );
		return;
	}

	m_flPlaybackRate = 1.0f;
}

CStudioHdr *C_BotAI::OnNewModel()
{
	CStudioHdr *pStudioHdr = BaseClass::OnNewModel();
	if ( !pStudioHdr )
	{
		m_iMoveYawPoseParam = -1;
	}
	else
	{
		m_iMoveYawPoseParam = LookupAttachment( "move_yaw" );
	}

	return pStudioHdr;
}

float C_BotAI::GetInterpolationAmount( int flags )
{
	return BaseClass::GetInterpolationAmount( flags ) + 0.1f;
}

void C_BotAI::UpdateSequenceAnimation( bool bVisible )
{
	if ( bVisible )
	{
		UpdateMovementAnimation();
	}
	else
	{
		m_flPlaybackRate = 1.0f;
	}

	CStudioHdr *pStudioHdr = GetModelPtr();

	if ( bVisible )
	{
		if ( pStudioHdr && cl_showanimstate.GetInt() == entindex() )
		{
			int nLine = 30;
			for ( int i = 0; i < pStudioHdr->GetNumPoseParameters(); i++ )
			{
				const mstudioposeparamdesc_t &pose = pStudioHdr->pPoseParameter( i );
				float flStart = pose.start;
				float flEnd = pose.end;
				const char *pszName = pose.pszName();
				float flValue = GetPoseParameter( i );
				engine->Con_NPrintf( nLine++, "%s: %f", pszName, flEnd * flValue + flStart * ( 1.0f - flValue ) );
			}

			engine->Con_NPrintf( nLine++, "%s(%d) cycle %f", ActivityList_NameForIndex( m_iActivity ), GetSequence(), GetCycle() );

			for ( int i = 0; i < GetNumAnimOverlays() && i < m_clientAnimatedOverlay.Count(); i++ )
			{
				C_AnimationLayer *pLayer = GetAnimOverlay( i );
				if ( pLayer )
				{
					nLine = m_clientAnimatedOverlay[i].DrawDebugInfo( pLayer, nLine );
				}
			}
		}

		if ( nb_debug_anim.GetBool() )
		{
			static ConVarRef sv_showhitboxes( "sv_showhitboxes" );
			cl_showanimstate.SetValue( entindex() );

			static ConVarRef nb_debug_server_anim( "nb_debug_server_anim" );
			nb_debug_server_anim.SetValue( entindex() );

			if ( nb_debug_anim.GetInt() > 1 )
			{
				sv_showhitboxes.SetValue( entindex() );
			}
		}
	}

	if ( !m_bSequenceChanged )
	{
		if ( !IsSequenceFinished() || SequenceLoops() )
			return;

		m_bSequenceChanged = true;
		m_sequenceStartTime = gpGlobals->curtime;
		ResetSequenceInfo();

		if ( !m_bSequenceChanged )
			return;
	}

	m_bSequenceChanged = false;

	float flElapsed = MAX( 0.0f, gpGlobals->curtime - m_sequenceStartTime );
	if ( gpGlobals->curtime > m_flLastUnknown80Time + 1.0f && gpGlobals->curtime < m_sequenceStartTime + 1.0f )
	{
		flElapsed = 0.0f;
	}

	if ( pStudioHdr )
	{
		int nSequence = GetSequence();
		if ( nSequence >= 0 )
		{
			m_iActivity = GetSequenceActivity( nSequence );
			float flCycle = GetSequenceCycleRate( pStudioHdr, nSequence ) * flElapsed;
			SetCycle( flCycle - (int)flCycle );
			return;
		}

		m_iActivity = ACT_INVALID;
	}
}

void C_BotAI::UpdateClientSideAnimation()
{
	if ( IsDormant() || nb_stop.GetBool() || ( GetFlags() & FL_FROZEN ) )
		return;

	for ( int i = 0; i < GetNumAnimOverlays() && i < m_clientAnimatedOverlay.Count(); i++ )
	{
		C_AnimationLayer *pLayer = GetAnimOverlay( i );
		if ( pLayer )
		{
			m_clientAnimatedOverlay[i].Update( pLayer );
		}
	}

	bool bVisible = true;
	if ( TheClientNextBots().SetupInFrustumData() )
	{
		bVisible = IsInFrustum();
	}

	UpdateSequenceAnimation( bVisible );

	BaseClass::UpdateClientSideAnimation();
}
