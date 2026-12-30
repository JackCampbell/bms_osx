//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Xen portals. env_xen_portal spawns an NPC by class name, env_xen_portal_template spawns a
//			template NPC, and both open an env_xen_portal_effect first. They work like npc makers.
//			After StartPortal: random wait between "min_delay" and "max_delay", portal opens (OnStartPortal),
//			0.6 s later it pushes the player away, 0.8 s later it pushes again and the NPC appears
//			(OnFinishPortal).
//			Trap: the maker must have a targetname. Without one the portal opens but no NPC ever comes.
//
//=============================================================================//

#include "cbase.h"
#include "monstermaker.h"
#include "ai_basenpc.h"
#include "ai_utils.h"
#include "ai_senses.h"
#include "ai_moveprobe.h"
#include "ai_motor.h"
#include "ai_behavior_force_leap.h"
#include "ai_memory.h"
#include "movevars_shared.h"
#include "mapentities.h"
#include "te_effect_dispatch.h"
#include "eventqueue.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

void DispatchActivate( CBaseEntity *pEntity );

// Spawnflags. The makers hand theirs on to the effect and always add REMOVE_AFTER_BURST.
#define SF_XENPORTAL_REMOVE_AFTER_BURST	0x10000
#define SF_XENPORTAL_NO_SOUND			0x20000
#define SF_XENPORTAL_LEAP_AT_ENEMY		0x40000			// see ChildPostSpawn
#define SF_XENPORTAL_RADIUS_SPAWN		0x100000		// only works together with SF_NPCMAKER_ALWAYSUSERADIUS (256)

//-----------------------------------------------------------------------------
// The visual portal: bursts, pushes the player away and wakes the npc maker
//-----------------------------------------------------------------------------
class CEnv_XenPortalEffect : public CBaseEntity
{
public:
	DECLARE_CLASS( CEnv_XenPortalEffect, CBaseEntity );
	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();

	CEnv_XenPortalEffect() :
		m_flSize( 40.0f ),
		m_iszSound( MAKE_STRING( "XenPortal.Sound" ) )
	{
	}

	virtual void Precache( void )
	{
		PrecacheParticleSystem( "xen_portal" );
		PrecacheParticleSystem( "xen_portal_lines" );
		PrecacheScriptSound( STRING( m_iszSound ) );
	}

	virtual void Spawn( void )
	{
		BaseClass::Spawn();

		AddEFlags( EFL_FORCE_CHECK_TRANSMIT );

		if ( !HasSpawnFlags( SF_XENPORTAL_NO_SOUND ) && m_iszSound != NULL_STRING )
		{
			EmitSound( STRING( m_iszSound ) );
		}

		CEffectData data;
		data.m_nEntIndex = entindex();
		data.m_vOrigin = GetAbsOrigin();
		data.m_flScale = ( m_flSize > 0.0f ) ? m_flSize : 40.0f;
		DispatchEffect( "XenPortalFx", data );

		g_EventQueue.AddEvent( this, "PushAway", 0.6f, this, this );
		g_EventQueue.AddEvent( this, "Burst", 0.8f, this, this );
	}

	virtual void UpdateOnRemove( void )
	{
		BaseClass::UpdateOnRemove();
	}

	void InputBurst( inputdata_t &inputdata )
	{
		m_OnBurst.FireOutput( this, this );

		inputdata_t emptyData;
		InputPushPlayerAway( emptyData );

		if ( HasSpawnFlags( SF_XENPORTAL_REMOVE_AFTER_BURST ) )
		{
			UTIL_Remove( this );
		}
	}

	// Singleplayer only. Reaches twice "size" (80 units by default): 2048 units/s at the centre, fading to 0 at
	// the edge, plus whatever cancels the speed the player was coming in with.
	void InputPushPlayerAway( inputdata_t &inputdata )
	{
		CBasePlayer *pPlayer = AI_GetSinglePlayer();
		if ( pPlayer )
		{
			Vector vecDir = pPlayer->GetAbsOrigin() - GetAbsOrigin();
			float flRadius = m_flSize + m_flSize;
			float flDist = vecDir.NormalizeInPlace();
			if ( flDist < 0.0f || flDist >= flRadius )
				return;

			if ( flDist <= 0.01f )
			{
				vecDir.x = random->RandomFloat( 0.1f, 1.0f );
				vecDir.y = random->RandomFloat( 0.1f, 1.0f );
				vecDir.z = 0.0f;
				flDist = vecDir.NormalizeInPlace();
			}

			float flForce = RemapValClamped( flDist, flRadius, 0.0f, 0.0f, 2048.0f );
			if ( flForce > 0.0f )
			{
				float flDot = -DotProduct( pPlayer->GetAbsVelocity(), vecDir );
				if ( flDot >= 0.0f )
				{
					flForce += flDot;
				}

				pPlayer->ApplyAbsVelocityImpulse( vecDir * flForce );
			}
		}
#line 124
	}

	float			m_flSize;
	string_t		m_iszSound;
	COutputEvent	m_OnBurst;
};

BEGIN_DATADESC( CEnv_XenPortalEffect )
	DEFINE_KEYFIELD( m_flSize, FIELD_FLOAT, "size" ),
	DEFINE_KEYFIELD( m_iszSound, FIELD_SOUNDNAME, "sound" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Burst", InputBurst ),
	DEFINE_INPUTFUNC( FIELD_VOID, "PushAway", InputPushPlayerAway ),
	DEFINE_OUTPUT( m_OnBurst, "OnBurst" ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CEnv_XenPortalEffect, DT_Env_XenPortalEffect )
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( env_xen_portal_effect, CEnv_XenPortalEffect );

//-----------------------------------------------------------------------------
// The two npc makers differ in how they pick a spot and spawn the child;
// these give CEnv_XenPortal one interface to both.
//-----------------------------------------------------------------------------
class CNPCMakerHack : public CNPCMaker
{
public:
	DECLARE_CLASS( CNPCMakerHack, CNPCMaker );

	string_t GetPortalChildName( void ) { return m_iszNPCClassname; }
	CBaseEntity *GetPortalDestination( void ) { return this; }
	// The radius flags are no use on env_xen_portal: the portal opens 666 units away, the NPC at the maker.
	float GetPortalRadius( void ) { return 666.0f; }

	void MakePortalNPC( CBaseEntity *pDestination, bool bUseSpawnPos, Vector vecSpawnPos )
	{
		CNPCMaker::MakeNPC();
	}
};

class CNPCTemplateMakerHack : public CTemplateNPCMaker
{
public:
	DECLARE_CLASS( CNPCTemplateMakerHack, CTemplateNPCMaker );

	string_t GetPortalChildName( void ) { return m_iszTemplateName; }
	CBaseEntity *GetPortalDestination( void ) { CBaseEntity *pDest = FindSpawnDestination(); return pDest ? pDest : this; }
	float GetPortalRadius( void ) { return m_flRadius; }

	void MakePortalNPC( CBaseEntity *pDestination, bool bUseSpawnPos, Vector vecSpawnPos )
	{
		CBaseEntity *pEntity = NULL;
		MapEntity_ParseEntity( pEntity, STRING( m_iszTemplateData ), NULL );

		CAI_BaseNPC *pent = dynamic_cast< CAI_BaseNPC * >( pEntity );
		if ( pent )
		{
			pent->SetAbsOrigin( pDestination->GetAbsOrigin() );
			pent->SetAbsAngles( pDestination->GetAbsAngles() );

			if ( bUseSpawnPos )
			{
				pent->SetAbsOrigin( vecSpawnPos );
			}

			if ( HasSpawnFlags( SF_NPCMAKER_ALWAYSUSERADIUS ) )
			{
				if ( !HasSpawnFlags( SF_XENPORTAL_RADIUS_SPAWN ) )
					PlaceNPCInRadius( pent );
			}

			if ( HasSpawnFlags( SF_NPCMAKER_FADE ) )
			{
				pent->AddSpawnFlags( SF_NPC_FADE_CORPSE );
			}

			if ( !HasSpawnFlags( SF_NPCMAKER_NO_DROP ) )
			{
				pent->RemoveSpawnFlags( SF_NPC_FALL_TO_GROUND );
			}

			pent->RemoveSpawnFlags( SF_NPC_TEMPLATE );

			pent->SetOwnerEntity( this );
			ChildPreSpawn( pent );
			DispatchSpawn( pent );
			DispatchActivate( pent );
			ChildPostSpawn( pent );

			m_nLiveChildren++;

			if ( !HasSpawnFlags( SF_NPCMAKER_INF_CHILD ) )
			{
				m_nMaxNumNPCs--;

				if ( IsDepleted() )
				{
					m_OnAllSpawned.FireOutput( this, this );

					SetUse( NULL );
					SetThink( NULL );
				}
			}

			CNPCSpawnDestination *pSpawnDestination = dynamic_cast< CNPCSpawnDestination * >( pDestination );
			if ( pSpawnDestination )
			{
				pSpawnDestination->OnSpawnedNPC( pent );
			}

			m_OnSpawnNPC.Set( pEntity, pEntity, this );
		}
		else
		{
			Warning( "Failed to create NPC for env_xen_portal_template!\n" );
		}
	}

	int m_nUnused;
};

//-----------------------------------------------------------------------------
// Npc maker that opens a portal before each child and makes it leap out
//-----------------------------------------------------------------------------
template< class T >
class CEnv_XenPortal : public T
{
public:
	typedef T BaseClass;

	CEnv_XenPortal() :
		m_flJumpDistance( 0.0f ),
		m_flMaxHorzVelocity( 800.0f ),
		m_flSize( 40.0f ),
		m_flMinDelay( 0.0f ),
		m_flMaxDelay( 0.0f ),
		m_iszSound( MAKE_STRING( "XenPortal.Sound" ) )
	{
	}

	virtual void Spawn( void )
	{
		BaseClass::Spawn();
	}

	virtual void Precache( void )
	{
		PrecacheParticleSystem( "xen_portal" );
		PrecacheParticleSystem( "xen_portal_lines" );
		this->PrecacheScriptSound( STRING( m_iszSound ) );

		BaseClass::Precache();
	}

	virtual void MakeNPC( void )
	{
		if ( this->m_nMaxLiveChildren > 0 && m_nPendingChildren + this->m_nLiveChildren >= this->m_nMaxLiveChildren )
			return;

		bool bIgnore = false;
		if ( this->GetPortalChildName() == NULL_STRING )
			bIgnore = true;

		if ( !this->CanMakeNPC( bIgnore ) )
			return;

		m_nPendingChildren++;
		g_EventQueue.AddEvent( this, "InternalStartPortal", RandomFloat( m_flMinDelay, m_flMaxDelay ), this, this );
	}

	virtual void ChildPreSpawn( CAI_BaseNPC *pChild )
	{
		if ( !pChild )
			return;

		pChild->AddSpawnFlags( SF_NPC_FALL_TO_GROUND );

		// The portal is centred on the NPC's middle, not its feet.
		if ( pChild->Classify() != CLASS_ALIEN_PREY )
		{
			Vector vecOrigin;
			VectorCopy( pChild->GetAbsOrigin(), vecOrigin );
			VectorMA( vecOrigin, NAI_Hull::Height( pChild->GetHullType() ) * -0.5f, Vector( 0, 0, 1 ), vecOrigin );
			pChild->SetAbsOrigin( vecOrigin );
		}
	}

	virtual void ChildPostSpawn( CAI_BaseNPC *pChild )
	{
		if ( !pChild )
			return;

		pChild->GetEnemies()->SetFreeKnowledgeDuration( 1.0f );
		pChild->GetSenses()->Look( 1024 );

		// It comes out facing the player if it can see them, otherwise facing the best enemy it can see.
		if ( AI_GetSinglePlayer() && AI_GetSinglePlayer()->IsAlive() && pChild->FVisible( AI_GetSinglePlayer() ) &&
			 pChild->EnemyDistance( AI_GetSinglePlayer() ) < pChild->GetSenses()->GetDistLook() )
		{
			pChild->SetEnemy( AI_GetSinglePlayer() );
		}

		if ( !pChild->GetEnemy() )
		{
			AISightIter_t iter;
			for ( CBaseEntity *pSeen = pChild->GetSenses()->GetFirstSeenEntity( &iter ); pSeen; pSeen = pChild->GetSenses()->GetNextSeenEntity( &iter ) )
			{
				if ( pChild->IRelationType( pSeen ) == D_HT )
				{
					pChild->GetEnemies()->SetTimeValidEnemy( pSeen, 0.0f );
				}
			}

			pChild->SetEnemy( pChild->BestEnemy() );
		}

		if ( pChild->GetEnemy() )
		{
			QAngle angles = pChild->GetAbsAngles();
			angles.y = pChild->CalcIdealYaw( pChild->GetEnemy()->GetAbsOrigin() );
			pChild->SetState( NPC_STATE_ALERT );
			pChild->SetIdealState( NPC_STATE_COMBAT );
			pChild->SetAbsAngles( angles );
			pChild->GetMotor()->SetIdealYaw( angles.y );
		}

		CAI_ForceLeapBehavior *pLeapBehavior;
		// Alien grunts, vortigaunts, houndeyes and xorts can leap out; other NPCs just drop to the ground.
		if ( pChild->GetBehavior( &pLeapBehavior ) )
		{
			Vector vecTarget( 0, 0, 0 );
			if ( this->HasSpawnFlags( SF_XENPORTAL_LEAP_AT_ENEMY ) && pChild->GetEnemy() )
			{
				vecTarget = pChild->GetEnemy()->GetAbsOrigin();
			}
			// "jump_distance" units straight ahead, measured from the maker.
			else if ( m_flJumpDistance > 0.0f )
			{
				Vector vecForward;
				AngleVectors( pChild->GetAbsAngles(), &vecForward );
				VectorMA( this->GetAbsOrigin(), m_flJumpDistance, vecForward, vecTarget );
			}

			Vector vecVelocity( 0, 0, 0 );
			if ( !vecTarget.IsZero() )
			{
				float flGravity = sv_gravity.GetFloat() * pChild->GetJumpGravity();
				AIMoveTrace_t moveTrace;
				float flMinHeight = 0.0f;
				Vector vecApex;
				vecVelocity = pChild->GetMoveProbe()->CalcJumpLaunchVelocity( pChild->GetAbsOrigin(), vecTarget, flGravity, &flMinHeight, m_flMaxHorzVelocity, &vecApex );
			}

			pLeapBehavior->Initiate( vecVelocity, ACT_INVALID );
		}
	}

	// A random point exactly flRadius away (not anywhere inside), or the centre if something is in between.
	Vector FindRadiusSpawnPos( Vector vecStart, float flRadius )
	{
		QAngle angDir;
		angDir.x = 0;
		angDir.z = 0;
		angDir.y = RandomFloat( 0, 1 ) * 360.0f;
		Vector vecDir;
		AngleVectors( angDir, &vecDir );

		trace_t tr;
		UTIL_TraceLine( vecStart, vecStart + vecDir * flRadius, MASK_SHOT, NULL, COLLISION_GROUP_NONE, &tr );
		if ( tr.fraction == 1.0f )
		{
			return tr.endpos;
		}

		DevMsg( "Radius spawn failed! LD: Lower the radius!\n" );
		return vecStart;
	}

	void InputInternalStartPortal( inputdata_t &inputdata )
	{
		CBaseEntity *pDestination = this->GetPortalDestination();

		m_vecSpawnPos = pDestination->GetAbsOrigin();
		QAngle angles = pDestination->GetAbsAngles();

#ifdef _MSC_VER
		if ( this->HasSpawnFlags( SF_NPCMAKER_ALWAYSUSERADIUS ) && this->HasSpawnFlags( SF_XENPORTAL_RADIUS_SPAWN ) )
#else
		if ( ( this->m_spawnflags & ( SF_NPCMAKER_ALWAYSUSERADIUS | SF_XENPORTAL_RADIUS_SPAWN ) ) == ( SF_NPCMAKER_ALWAYSUSERADIUS | SF_XENPORTAL_RADIUS_SPAWN ) )
#endif
		{
			m_vecSpawnPos = FindRadiusSpawnPos( m_vecSpawnPos, this->GetPortalRadius() );
		}

		CBaseEntity *pEffect = CBaseEntity::CreateNoSpawn( "env_xen_portal_effect", m_vecSpawnPos, angles, pDestination );
		if ( pEffect )
		{
			pEffect->KeyValue( "size", m_flSize );
			pEffect->KeyValue( "sound", STRING( m_iszSound ) );

			variant_t value;
			value.SetString( MAKE_STRING( UTIL_VarArgs( "OnBurst %s,InternalFinishPortal,,0,1", STRING( this->GetEntityName() ) ) ) );
			pEffect->AcceptInput( "AddOutput", this, this, value, 0 );

			pEffect->AddSpawnFlags( SF_XENPORTAL_REMOVE_AFTER_BURST | this->m_spawnflags );
			pEffect->Spawn();
			pEffect->Activate();

			m_OnStartPortal.FireOutput( this, this );
		}
		else
		{
			m_nPendingChildren--;
			Warning( "Failed to create env_xen_portal_effect!\n" );
		}
	}

	void InputInternalFinishPortal( inputdata_t &inputdata )
	{
		if ( this->HasSpawnFlags( SF_NPCMAKER_ALWAYSUSERADIUS ) && this->HasSpawnFlags( SF_XENPORTAL_RADIUS_SPAWN ) )
		{
			this->MakePortalNPC( inputdata.pCaller ? ( inputdata.pCaller->GetOwnerEntity() ? inputdata.pCaller->GetOwnerEntity() : inputdata.pCaller ) : this, true, m_vecSpawnPos );
		}
		else
		{
			this->MakePortalNPC( inputdata.pCaller ? ( inputdata.pCaller->GetOwnerEntity() ? inputdata.pCaller->GetOwnerEntity() : inputdata.pCaller ) : this, false, Vector( 0, 0, 0 ) );
		}

		m_nPendingChildren--;
		m_OnFinishPortal.FireOutput( this, this );
	}

	int				m_nPendingChildren;
	float			m_flJumpDistance;
	float			m_flMaxHorzVelocity;
	float			m_flSize;
	float			m_flMinDelay;
	float			m_flMaxDelay;
	Vector			m_vecSpawnPos;
	string_t		m_iszSound;
	COutputEvent	m_OnStartPortal;
	COutputEvent	m_OnFinishPortal;
	bool			m_bFlyingSpawn;
};

class CEnv_XenPortalMaker : public CEnv_XenPortal< CNPCMakerHack >
{
public:
	DECLARE_CLASS( CEnv_XenPortalMaker, CEnv_XenPortal< CNPCMakerHack > );
	DECLARE_DATADESC();
};

BEGIN_DATADESC( CEnv_XenPortalMaker )
	DEFINE_FIELD( m_nPendingChildren, FIELD_INTEGER ),
	DEFINE_KEYFIELD( m_flMinDelay, FIELD_FLOAT, "min_delay" ),
	DEFINE_KEYFIELD( m_flMaxDelay, FIELD_FLOAT, "max_delay" ),
	DEFINE_KEYFIELD( m_flSize, FIELD_FLOAT, "size" ),
	DEFINE_KEYFIELD( m_iszSound, FIELD_SOUNDNAME, "sound" ),
	DEFINE_KEYFIELD( m_flJumpDistance, FIELD_FLOAT, "jump_distance" ),
	DEFINE_KEYFIELD( m_flMaxHorzVelocity, FIELD_FLOAT, "jump_hmaxspeed" ),
	DEFINE_KEYFIELD( m_bFlyingSpawn, FIELD_BOOLEAN, "flying_spawn" ),	// never read
	DEFINE_INPUTFUNC( FIELD_VOID, "StartPortal", InputSpawnNPC ),
	DEFINE_INPUTFUNC( FIELD_VOID, "InternalStartPortal", InputInternalStartPortal ),
	DEFINE_INPUTFUNC( FIELD_VOID, "InternalFinishPortal", InputInternalFinishPortal ),
	DEFINE_OUTPUT( m_OnStartPortal, "OnStartPortal" ),
	DEFINE_OUTPUT( m_OnFinishPortal, "OnFinishPortal" ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( env_xen_portal, CEnv_XenPortalMaker );

class CEnv_XenPortalTemplate : public CEnv_XenPortal< CNPCTemplateMakerHack >
{
public:
	DECLARE_CLASS( CEnv_XenPortalTemplate, CEnv_XenPortal< CNPCTemplateMakerHack > );
	DECLARE_DATADESC();
};

BEGIN_DATADESC( CEnv_XenPortalTemplate )
	DEFINE_FIELD( m_nPendingChildren, FIELD_INTEGER ),
	DEFINE_KEYFIELD( m_flMinDelay, FIELD_FLOAT, "min_delay" ),
	DEFINE_KEYFIELD( m_flMaxDelay, FIELD_FLOAT, "max_delay" ),
	DEFINE_KEYFIELD( m_flSize, FIELD_FLOAT, "size" ),
	DEFINE_KEYFIELD( m_iszSound, FIELD_SOUNDNAME, "sound" ),
	DEFINE_KEYFIELD( m_flJumpDistance, FIELD_FLOAT, "jump_distance" ),
	DEFINE_KEYFIELD( m_flMaxHorzVelocity, FIELD_FLOAT, "jump_hmaxspeed" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "StartPortal", InputSpawnNPC ),
	DEFINE_INPUTFUNC( FIELD_VOID, "InternalStartPortal", InputInternalStartPortal ),
	DEFINE_INPUTFUNC( FIELD_VOID, "InternalFinishPortal", InputInternalFinishPortal ),
	DEFINE_OUTPUT( m_OnStartPortal, "OnStartPortal" ),
	DEFINE_OUTPUT( m_OnFinishPortal, "OnFinishPortal" ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( env_xen_portal_template, CEnv_XenPortalTemplate );

#if defined( LINUX ) && !defined( PLATFORM_64BITS )
COMPILE_TIME_ASSERT( sizeof( CEnv_XenPortalEffect ) == 904 );
#endif
#if defined( LINUX ) && !defined( PLATFORM_64BITS )
COMPILE_TIME_ASSERT( sizeof( CEnv_XenPortalMaker ) == 1116 );
#endif
#if defined( LINUX ) && !defined( PLATFORM_64BITS )
COMPILE_TIME_ASSERT( sizeof( CEnv_XenPortalTemplate ) == 1124 );
#endif
