//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Base of the NextBot NPCs. They need a nav mesh, not info_nodes, and are separate from CAI_BaseNPC. The only
//			one is bot_zombie, which co-op survival spawns.
//
// Behavior: CBotMainAction > CBotTacticalMonitor > CBotScenarioMonitor > CBotSeekAndDestroy, which suspends for
// CBotAttack, which suspends for CBotAttackMelee (all ai_bot_*.cpp). "nb_debug BEHAVIOR" shows what they are doing.
//
//=============================================================================//

#include "cbase.h"
#include "BotAI.h"
#include "ai_bot_attack_melee.h"
#include "NextBotUtil.h"
#include "NextBot/Path/NextBotPath.h"
#include "tier2/resourceprecacher.h"
#include "datacache/imdlcache.h"
#include "dt_utlvector_send.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern ConVar bm_bot_path_lookahead_range;
extern ConVar r_visualizetraces;

extern void SendProxy_CropFlagsToPlayerFlagBitsLength( const SendProp *pProp, const void *pStruct, const void *pVarData, DVariant *pOut, int iElement, int objectID );
extern void SendProxy_BreakAngle( const SendProp *pProp, const void *pStruct, const void *pVarData, DVariant *pOut, int iElement, int objectID );

ConVar NextDebugAnims( "nb_debug_server_anim", "0", FCVAR_CHEAT );	// entity index of the bot to show
// Bot models and sounds are only precached in co-op. Set this to 1 before the map loads to use bots in other modes.
ConVar NextForceCache( "nb_force_cache", "0", 0 );

IMPLEMENT_AUTO_LIST( IBotAIAutoList );

IMPLEMENT_SERVERCLASS_ST( CBotAI, DT_BotAI )
	SendPropExclude( "DT_BaseAnimatingOverlay", "overlay_vars" ),
	SendPropExclude( "DT_BaseAnimating", "m_flPoseParameter" ),
	SendPropExclude( "DT_BaseAnimating", "m_flPlaybackRate" ),
	SendPropExclude( "DT_BaseAnimating", "serveranimdata" ),
	SendPropExclude( "DT_BaseAnimating", "m_nResetEventsParity" ),
	SendPropExclude( "DT_BaseAnimating", "m_nMuzzleFlashParity" ),
	SendPropExclude( "DT_BaseFlex", "m_flexWeight" ),
	SendPropExclude( "DT_BaseFlex", "m_blinktoggle" ),
	SendPropExclude( "DT_BaseEntity", "m_nRenderMode" ),
	SendPropExclude( "DT_BaseEntity", "m_fEffects" ),
	SendPropExclude( "DT_BaseEntity", "m_flElasticity" ),
	SendPropExclude( "DT_BaseEntity", "m_flShadowCastDistance" ),
	SendPropExclude( "DT_BaseEntity", "m_hOwnerEntity" ),
	SendPropExclude( "DT_BaseEntity", "m_hMoveParent" ),
	SendPropExclude( "DT_BaseEntity", "m_iParentAttachment" ),
	SendPropExclude( "DT_BaseEntity", "m_MoveType" ),
	SendPropExclude( "DT_BaseEntity", "m_MoveCollide" ),
	SendPropExclude( "DT_BaseEntity", "m_iTextureFrameIndex" ),
	SendPropExclude( "DT_BaseEntity", "predictable_id" ),
	SendPropExclude( "DT_BaseEntity", "m_bAlternateSorting" ),
	SendPropExclude( "DT_BaseEntity", "m_angRotation" ),
	SendPropExclude( "DT_BaseAnimating", "m_nHitboxSet" ),
	SendPropExclude( "DT_BaseAnimating", "m_hLightingOrigin" ),
	SendPropExclude( "DT_BaseAnimating", "m_flModelWidthScale" ),
	SendPropExclude( "DT_BaseAnimating", "m_fadeMinDist" ),
	SendPropExclude( "DT_BaseAnimating", "m_fadeMaxDist" ),
	SendPropExclude( "DT_BaseAnimating", "m_flFadeScale" ),
	SendPropExclude( "DT_BaseCombatCharacter", "bcc_localdata" ),
	SendPropExclude( "DT_BaseCombatCharacter", "m_hActiveWeapon" ),
	SendPropUtlVector( SENDINFO_UTLVECTOR( m_clientAnimatedOverlay ), 6, SendPropDataTable( NULL, 0, &REFERENCE_SEND_TABLE( DT_BotAIAnimationLayer ) ) ),
	SendPropInt( SENDINFO( m_nWaterLevel ), 2, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_fFlags ), 11, SPROP_UNSIGNED | SPROP_CHANGES_OFTEN, SendProxy_CropFlagsToPlayerFlagBitsLength ),
	SendPropFloat( SENDINFO( m_sequenceStartTime ) ),
	SendPropExclude( "DT_BaseEntity", "m_vecOrigin" ),
	SendPropVectorXY( SENDINFO( m_vecOrigin ), -1, SPROP_CHANGES_OFTEN | SPROP_COORD_MP_LOWPRECISION, 0.0f, HIGH_DEFAULT, SendProxy_OriginXY, 2 ),
	SendPropFloat( SENDINFO_VECTORELEM( m_vecOrigin, 2 ), -1, SPROP_CHANGES_OFTEN | SPROP_COORD_MP_LOWPRECISION, 0.0f, HIGH_DEFAULT, SendProxy_OriginZ, 6 ),
	SendPropAngle( SENDINFO_VECTORELEM( m_angRotation, 0 ), 8, 0, SendProxy_BreakAngle ),
	SendPropAngle( SENDINFO_VECTORELEM( m_angRotation, 1 ), 8, SPROP_CHANGES_OFTEN, SendProxy_BreakAngle, 7 ),
	SendPropAngle( SENDINFO_VECTORELEM( m_angRotation, 2 ), 8, 0, SendProxy_BreakAngle ),
END_SEND_TABLE()

class CBotAIPrecacher : public CBaseResourcePrecacher
{
public:
	CBotAIPrecacher() : CBaseResourcePrecacher( GLOBAL, "CBotAIPrecacher" ) { m_bPrecached = false; }

	virtual void Cache( IPrecacheHandler *pPrecacheHandler, bool bPrecache, ResourceList_t hResourceList, bool bIgnoreConditionals )
	{
		bool bCache = false;
		if ( bPrecache )
		{
			bCache = NextForceCache.GetBool() || ( g_pGameRules && g_pGameRules->IsCoOp() );
			m_bPrecached = bPrecache;
		}
		else
		{
			bPrecache = m_bPrecached;
		}

		if ( bCache || bIgnoreConditionals )
		{
			for ( IBotAIRegister *pRegister = IBotAIRegister::GetHead(); pRegister; pRegister = pRegister->m_pNext )
			{
				pRegister->Precache( pPrecacheHandler, bPrecache, hResourceList );
			}

			pPrecacheHandler->CacheResource( ENTITY, "entity_player_base", bPrecache, hResourceList, NULL );
		}
	}

private:
	bool m_bPrecached;
};

static CBotAIPrecacher s_botAIPrecacher;

bool CBotAI::IsAbleToBlockMovementOf( const INextBot *botInMotion ) const
{
	return false;
}

bool CBotAI::IsEnemy( const CBaseEntity *them ) const
{
	return const_cast< CBotAI * >( this )->IRelationType( const_cast< CBaseEntity * >( them ) ) == D_HT;
}

bool CBotAI::IsFriend( const CBaseEntity *them ) const
{
	return const_cast< CBotAI * >( this )->IRelationType( const_cast< CBaseEntity * >( them ) ) == D_FR;
}

Action< CBotAI > *CBotAIDefaultIntention::InitialAction( void ) const
{
	return new CBotMainAction();
}

void CBotAI::Spawn( void )
{
	m_hAttentionFocus = NULL;

	CreateComponents();

	const char *pszModelName = SelectModelName();
	if ( !pszModelName )
	{
		UTIL_Remove( this );
		return;
	}

	SetModel( pszModelName );

	BaseClass::Spawn();

	CollisionProp()->SetSurroundingBoundsType( USE_ROTATION_EXPANDED_SEQUENCE_BOUNDS );
	SetAIWalkable( false );
	AddFlag( FL_NPC );
	AddFlag( FL_AIMTARGET );
}

bool CBotAI::IsCandiateForMeleeAttack( const CKnownEntity *threat ) const
{
	if ( !threat || threat->IsObsolete() )
		return false;

	if ( !GetLocomotionInterface()->IsOnGround() )
		return false;

	float flRange = GetMeleeAttackRange();
	if ( IsRangeGreaterThan( threat->GetEntity(), flRange ) )
		return false;

	float flCone = GetMeleeAttackCone();

	Vector to = threat->GetEntity()->GetAbsOrigin() - GetAbsOrigin();
	to.z = 0.0f;
	to.NormalizeInPlace();

	Vector forward = GetEntity()->BodyDirection2D();
	if ( flCone >= DotProduct( to, forward ) )
		return false;

	return true;
}

void CBotAI::OnSequenceChanged( int nOldSequence, int nNewSequence )
{
	m_sequenceStartTime = gpGlobals->curtime;
}

const CKnownEntity *CBotAI::SelectMoreDangerousThreat( const CBaseCombatCharacter *subject, const CKnownEntity *threat1, const CKnownEntity *threat2 ) const
{
	const CKnownEntity *closerThreat = SelectCloserThreat( threat1, threat2 );

	bool isImmediateThreat1 = IsImmediateThreat( subject, threat1 );
	bool isImmediateThreat2 = IsImmediateThreat( subject, threat2 );

	if ( isImmediateThreat1 && !isImmediateThreat2 )
		return threat1;

	if ( !isImmediateThreat1 && isImmediateThreat2 )
		closerThreat = threat2;

	return closerThreat;
}

CBotAI::~CBotAI()
{
	if ( m_locomotor )
		delete m_locomotor;

	if ( m_body )
		delete m_body;

	if ( m_intention )
		delete m_intention;

	if ( m_vision )
		delete m_vision;
}

void CBotAI::Update( void )
{
	VPROF_BUDGET( "CBotAI::Update", "NextBot" );

	INextBot::Update();

	if ( NextDebugAnims.GetBool() )
	{
		if ( IsAlive() )
		{
			MDLCACHE_CRITICAL_SECTION();

			CStudioHdr *pStudioHdr = GetModelPtr();
			if ( pStudioHdr && NextDebugAnims.GetInt() == entindex() )
			{
				int iLine = 10;
				for ( int i = 0; i < pStudioHdr->GetNumPoseParameters(); i++ )
				{
					const char *pszName = pStudioHdr->pPoseParameter( i ).pszName();
					float flVal = GetPoseParameter( i );
					engine->Con_NPrintf( iLine++, "%s: %f", pszName, flVal );
				}
			}
		}
	}

	UpdateClientAnimationLayers();
}

void CBotAI::UpdateClientAnimationLayers( void )
{
	for ( unsigned int i = 0; i < 6; i++ )
	{
		CAnimationLayer *pLayer = GetAnimOverlay( i );
		if ( pLayer )
		{
			m_clientAnimatedOverlay[i].Update( pLayer );
		}
	}
}

float CBotAI::GetDesiredPathLookAheadRange( void ) const
{
	return bm_bot_path_lookahead_range.GetFloat() * GetModelScale();
}

// Units. An enemy it knows about inside this range is attacked.
float CBotAI::GetDesiredEngageRange( void ) const
{
	return 6000.0f;
}

float CBotAI::GetAttackRange( void ) const
{
	return GetMeleeAttackRange();
}

bool CBotAI::IsLineOfFireClear( const Vector &from, const Vector &to ) const
{
	trace_t trace;
	NextBotTraceFilterIgnoreActors botFilter( NULL, COLLISION_GROUP_NONE );
	CTraceFilterSimple simpleFilter( this, COLLISION_GROUP_NONE );
	CTraceFilterChain filter( &botFilter, &simpleFilter );

	UTIL_TraceLine( from, to, MASK_SOLID_BRUSHONLY, &filter, &trace );

	return !trace.DidHit();
}

bool CBotAI::IsLineOfFireClear( const Vector &to ) const
{
	return IsLineOfFireClear( const_cast< CBotAI * >( this )->EyePosition(), to );
}

bool CBotAI::IsLineOfFireClear( const Vector &from, CBaseEntity *who ) const
{
	trace_t trace;
	NextBotTraceFilterIgnoreActors botFilter( NULL, COLLISION_GROUP_NONE );
	CTraceFilterSimple simpleFilter( this, COLLISION_GROUP_NONE );
	CTraceFilterChain filter( &botFilter, &simpleFilter );

	UTIL_TraceLine( from, who->WorldSpaceCenter(), MASK_SOLID_BRUSHONLY, &filter, &trace );

	return !trace.DidHit() || trace.m_pEnt == who;
}

// Seen recently, a free line and within 500 units. These win over threats that are not.
bool CBotAI::IsImmediateThreat( const CBaseCombatCharacter *subject, const CKnownEntity *threat ) const
{
	if ( !threat->GetEntity()->IsAlive() )
		return false;

	if ( !threat->IsVisibleRecently() )
		return false;

	if ( !IsLineOfFireClear( threat->GetEntity() ) )
		return false;

	if ( !ToBasePlayer( threat->GetEntity() ) && threat->GetEntity()->Classify() == CLASS_PLAYER )
		return false;

	Vector to = GetAbsOrigin() - threat->GetLastKnownPosition();
	float threatRange = to.NormalizeInPlace();

	const float nearbyRange = 500.0f;
#ifdef _MSC_VER
	if ( threatRange < nearbyRange )
		return true;

	return false;
#else
	return threatRange < nearbyRange;
#endif
}

bool CBotAI::IsLineOfFireClear( CBaseEntity *who ) const
{
	return IsLineOfFireClear( const_cast< CBotAI * >( this )->EyePosition(), who );
}

void CBotAI::SetAttentionFocus( CBaseEntity *pFocus )
{
	m_hAttentionFocus = pFocus;
}

void CBotAI::ClearAttentionFocus( void )
{
	m_hAttentionFocus = NULL;
}

bool CBotAI::IsAttentionFocused( void ) const
{
	return m_hAttentionFocus.Get() != NULL;
}

bool CBotAI::IsAttentionFocusedOn( CBaseEntity *pEntity ) const
{
#ifdef BMS_WIN32_SERVER
	if ( IsAttentionFocused() && pEntity )
	{
		// Keeping the comparison in a bool makes VC12 emit SETE at both exits.
		const bool bFocused = m_hAttentionFocus->entindex() == pEntity->entindex();
		return bFocused;
	}
	return false;
#else
	return m_hAttentionFocus.Get() && pEntity && m_hAttentionFocus->entindex() == pEntity->entindex();
#endif
}

const CKnownEntity *CBotAI::SelectCloserThreat( const CKnownEntity *threat1, const CKnownEntity *threat2 ) const
{
	float rangeSq1 = GetRangeSquaredTo( threat1->GetEntity() );
	float rangeSq2 = GetRangeSquaredTo( threat2->GetEntity() );

	if ( rangeSq1 < rangeSq2 )
		return threat1;

	return threat2;
}

CBotAI::CBotAI() :
	m_locomotor( NULL ),
	m_body( NULL ),
	m_intention( NULL ),
	m_vision( NULL ),
	m_iDifficulty( 1 ),									// nothing changes it. 0 to 3, only sets the reaction time in BotAIVision.cpp.
	m_iUnknown968( 0 ),
	m_bIsMeleeAttacking( false )
{
	UseClientSideAnimation();

	m_clientAnimatedOverlay.SetCount( 6 );
	SetNumAnimOverlays( 6 );

	for ( unsigned int i = 0; i < 6; i++ )
	{
		m_clientAnimatedOverlay[i].Bind( this, i );
	}
}
