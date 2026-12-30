//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Runs from grenades and other danger sounds. Used by the scientists and guards (ai_basecolleague) and by
//			npc_human_assassin. From a grenade the NPC shouts a warning and runs to an AI node outside the radius of
//			the danger sound, from other dangers it uses the normal cover schedule.
//
//=============================================================================//

#include "cbase.h"
#include "ai_behavior_fragevade.h"
#include "ai_network.h"
#include "ai_networkmanager.h"
#include "ai_node.h"
#include "ai_link.h"
#include "ai_pathfinder.h"
#include "ai_navigator.h"
#include "ai_hull.h"
#include "soundent.h"
#include "bms_basegrenade.h"
#include "tier1/utlpriorityqueue.h"
#include "bitvec.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar bm_debug_fragevade( "bm_debug_fragevade", "0", 0 );	// nothing reads this

const char *CAI_FragEvadeBehavior::GetName()
{
	return "FragEvade";
}

//-----------------------------------------------------------------------------
bool CAI_FragEvadeBehavior::IsInterruptable( void )
{
	if ( IsCurSchedule( SCHED_TAKE_COVER_FROM_GRENADE ) || IsCurSchedule( SCHED_TAKE_COVER_FROM_BEST_SOUND ) )
		return false;

	return BaseClass::IsInterruptable();
}

//-----------------------------------------------------------------------------
int CAI_FragEvadeBehavior::TranslateSchedule( int scheduleType )
{
	switch ( scheduleType )
	{
	case SCHED_ALERT_FACE_BESTSOUND:
		return SCHED_TAKE_COVER_FROM_BEST_SOUND;
	}

	return BaseClass::TranslateSchedule( scheduleType );
}

//-----------------------------------------------------------------------------
void CAI_FragEvadeBehavior::BuildScheduleTestBitsNotActive( void )
{
	if ( GetOuter()->IsInterruptable() )
	if ( HasCondition( COND_HEAR_DANGER ) && !IsCurSchedule( SCHED_TAKE_COVER_FROM_GRENADE ) && !IsCurSchedule( SCHED_TAKE_COVER_FROM_BEST_SOUND ) )
	{
		CSound *pSound = GetOuter()->GetBestSound( SOUND_DANGER );
		if ( pSound && pSound->FIsSound() && ( pSound->m_iType & SOUND_CONTEXT_PLAYER_VEHICLE ) )
		{
			if ( dynamic_cast< CBlackMesaBaseGrenade * >( (CBaseEntity *)pSound->m_hOwner ) )
			{
				GetOuter()->SetCustomInterruptCondition( COND_SEE_FEAR );
			}
		}
	}
}

//-----------------------------------------------------------------------------
int CAI_FragEvadeBehavior::SelectSchedule( void )
{
	if ( HasCondition( COND_HEAR_DANGER ) )
	{
		CSound *pSound = GetOuter()->GetBestSound( SOUND_DANGER );
		if ( pSound )
		{
			if ( pSound->FIsSound() && ( pSound->m_iType & SOUND_CONTEXT_PLAYER_VEHICLE ) )
			{
				CBlackMesaBaseGrenade *pGrenade = dynamic_cast< CBlackMesaBaseGrenade * >( (CBaseEntity *)pSound->m_hOwner );
				if ( pGrenade )
				{
					// The shout depends on who threw it: a friend (or nobody) or anyone else.
					if ( !pGrenade->GetOwnerEntity() || GetOuter()->IRelationType( pGrenade->GetOwnerEntity() ) == D_LI )
					{
						GetOuter()->SpeakSentence( FRAGEVADE_SENTENCE_FRIENDLY_GRENADE );
					}
					else
					{
						GetOuter()->SpeakSentence( FRAGEVADE_SENTENCE_ENEMY_GRENADE );
					}

					GetOuter()->SetTarget( pGrenade );
					return SCHED_TAKE_COVER_FROM_GRENADE;
				}
			}

			return SCHED_TAKE_COVER_FROM_BEST_SOUND;
		}
	}

	return BaseClass::SelectSchedule();
}

//-----------------------------------------------------------------------------
bool CAI_FragEvadeBehavior::CanSelectSchedule( void )
{
	if ( !GetOuter()->IsInterruptable() )
		return false;

	return HasCondition( COND_HEAR_DANGER ) ? true : false;
}

AI_BEGIN_CUSTOM_SCHEDULE_PROVIDER( CAI_FragEvadeBehavior )

	DECLARE_TASK( TASK_RUN_FIND_GRENADE_COVER )

	DEFINE_SCHEDULE
	(
		SCHED_TAKE_COVER_FROM_GRENADE,

		"\tTasks\t\tTASK_SET_FAIL_SCHEDULE\t\t\tSCHEDULE:SCHED_TAKE_COVER_FROM_BEST_SOUND\t\tTASK_STOP_MOVING\t\t\t\t0\t\tTASK_RUN_FIND_GRENADE_COVER\t\t0\t\tTASK_RUN_PATH\t\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t0\t\tTASK_FACE_REASONABLE\t\t\t0\t\tTASK_REMEMBER\t\t\t\t\tMEMORY:INCOVER\t\tTASK_FACE_SAVEPOSITION\t\t\t0\tInterrupts"
	)

AI_END_CUSTOM_SCHEDULE_PROVIDER()

BEGIN_DATADESC( CAI_FragEvadeBehavior )
END_DATADESC()

//-----------------------------------------------------------------------------
bool CAI_FragEvadeBehavior::FindGrenadeCover( CSound *pSound, Vector &vecCover )
{
	if ( !CAI_NetworkManager::NetworksLoaded() )
		return false;

	GetOuter()->Remember( bits_MEMORY_TASK_EXPENSIVE );

	Vector vecMyPos = GetOuter()->GetAbsOrigin();

	Vector vecGrenadePos, vecGrenadeVel;
	IPhysicsObject *pPhysObj = pSound->m_hOwner->VPhysicsGetObject();
	if ( pPhysObj )
	{
		pPhysObj->GetPosition( &vecGrenadePos, NULL );
		pPhysObj->GetVelocity( &vecGrenadeVel, NULL );
	}
	else
	{
		vecGrenadePos = pSound->m_hOwner->GetAbsOrigin();
		vecGrenadeVel = pSound->m_hOwner->GetAbsVelocity();
	}

	// Good nodes are between "sound radius + two body widths" and 1.5 times that distance away from the grenade.
	float flHullWidth = NAI_Hull::Width( GetOuter()->GetHullType() ) * 2;
	float flMinDist = pSound->Volume() + flHullWidth;
	float flMaxDist = flMinDist * 1.5f;

	Vector vecToGrenade = vecGrenadePos - vecMyPos;
	VectorNormalize( vecToGrenade );

	int iMyNode = GetOuter()->GetPathfinder()->NearestNodeToNPC();
	if ( iMyNode == NO_NODE )
	{
		DevWarning( 2, "FindGrenadeCover - %s has no nearest node! (Check near %f %f %f)\n", GetOuter()->GetClassname(), vecMyPos.x, vecMyPos.y, vecMyPos.z );
		return false;
	}

	AI_NearNode_t *pBuffer = (AI_NearNode_t *)stackalloc( sizeof( AI_NearNode_t ) * g_pBigAINet->NumNodes() );
	CNodeList list( pBuffer, g_pBigAINet->NumNodes() );
	CVarBitVec wasVisited( g_pBigAINet->NumNodes() );

	wasVisited.Set( iMyNode );
	list.Insert( AI_NearNode_t( iMyNode, 0 ) );

	static int nSearchRandomizer = 0;

	while ( list.Count() )
	{
		int nodeIndex = list.ElementAtHead().nodeIndex;
		list.RemoveAtHead();

		CAI_Node *pNode = g_pBigAINet->GetNode( nodeIndex );
		Activity nCoverActivity = GetOuter()->GetCoverActivity( pNode->GetHint() );
		Vector nodeOrigin = pNode->GetPosition( GetHullType() );
		Vector vEyePos = nodeOrigin + GetOuter()->EyeOffset( nCoverActivity );
		Vector vecDelta = GetOuter()->GetAbsOrigin() - nodeOrigin;

		if ( nodeIndex != iMyNode )
		if ( !g_pBigAINet->GetNode( nodeIndex )->IsLocked() && g_pBigAINet->GetNode( nodeIndex )->GetType() != NODE_CLIMB )
		{
			Vector vecToNode = nodeOrigin - vecGrenadePos;
			float flDist = VectorNormalize( vecToNode );
			// The dot product rules out nodes the grenade is flying or rolling towards.
			if ( flDist < flMaxDist && flDist > flMinDist && DotProduct( vecToNode, vecGrenadeVel ) <= 0.4 )
			{
				g_pBigAINet->GetNode( nodeIndex )->Lock( 1.0f );
				nSearchRandomizer = nodeIndex;
				vecCover = g_pBigAINet->GetNode( nodeIndex )->GetPosition( GetHullType() );
				return true;
			}
		}

		for ( int link = 0; link < g_pBigAINet->GetNode( nodeIndex )->NumLinks(); link++ )
		{
			int index = ( link + nSearchRandomizer ) % g_pBigAINet->GetNode( nodeIndex )->NumLinks();
			CAI_Link *nodeLink = g_pBigAINet->GetNode( nodeIndex )->GetLinkByIndex( index );

			if ( !GetOuter()->GetPathfinder()->IsLinkUsable( nodeLink, iMyNode ) )
				continue;

			int newID = nodeLink->DestNodeID( nodeIndex );
			if ( !wasVisited.IsBitSet( newID ) )
			{
				Vector vecNodePos = g_pBigAINet->GetNode( newID )->GetPosition( GetHullType() );
				float flDistSqr = ( GetOuter()->GetLocalOrigin() - vecNodePos ).LengthSqr();
				list.Insert( AI_NearNode_t( newID, flDistSqr ) );
				wasVisited.Set( newID );
			}
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
void CAI_FragEvadeBehavior::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_RUN_FIND_GRENADE_COVER:
		{
			CSound *pSound = GetOuter()->GetBestSound( SOUND_DANGER );
			if ( !pSound || !pSound->m_hOwner )
			{
				TaskComplete();
				return;
			}

			Vector vecCover;
			if ( !FindGrenadeCover( pSound, vecCover ) )
			{
				TaskFail( FAIL_NO_COVER );
				return;
			}

			if ( GetNavigator()->SetGoal( AI_NavGoal_t( GOALTYPE_LOCATION, vecCover, ACT_RUN, AIN_HULL_TOLERANCE ) ) )
			{
				TaskComplete();
			}
			else
			{
				TaskFail( FAIL_NO_ROUTE );
			}
			return;
		}
		break;

	default:
		BaseClass::StartTask( pTask );
		break;
	}
}
