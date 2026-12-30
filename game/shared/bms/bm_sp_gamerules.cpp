//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Singleplayer rules: difficulty, auto-aim and explosions. Damage to the player is worked out in
//			CBlackMesaPlayer::OnTakeDamage.
//
//=============================================================================//

#include "cbase.h"
#include "bm_sp_gamerules.h"
#include "ammodef.h"

#ifndef CLIENT_DLL
#include "bms_player.h"
#include "autoaimsystem.h"
#include "ai_basenpc.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern bool BlackMesaGlobalShouldCollide( int collisionGroup0, int collisionGroup1 );
#ifndef CLIENT_DLL
extern void BlackMesa_Relationship_Init( void );
extern ConVar sv_turbophysics;
#endif

ConVar sv_robust_explosions( "sv_robust_explosions", "1", FCVAR_REPLICATED );

// 1, 2, 3 = easy, normal, hard. Damage done by the player: 1.25, 1.0, 0.75 (skill.cfg)
ConVar sk_dmg_inflict_scale1( "sk_dmg_inflict_scale1", "1.50", FCVAR_REPLICATED );
ConVar sk_dmg_inflict_scale2( "sk_dmg_inflict_scale2", "1.00", FCVAR_REPLICATED );
ConVar sk_dmg_inflict_scale3( "sk_dmg_inflict_scale3", "0.75", FCVAR_REPLICATED );

// Damage done to the player: 0.5, 1.0, 1.5 (skill.cfg)
ConVar sk_dmg_take_scale1( "sk_dmg_take_scale1", "0.50", FCVAR_REPLICATED );
ConVar sk_dmg_take_scale2( "sk_dmg_take_scale2", "1.00", FCVAR_REPLICATED );
ConVar sk_dmg_take_scale3( "sk_dmg_take_scale3", "1.50", FCVAR_REPLICATED );

REGISTER_GAMERULES_CLASS( CBM_SP_GameRules );

IMPLEMENT_NETWORKCLASS_ALIASED( BM_SP_GameRulesProxy, DT_BM_SP_GameRulesProxy )

LINK_ENTITY_TO_CLASS( blackmesa_sp_gamerules, CBM_SP_GameRulesProxy );

BEGIN_NETWORK_TABLE_NOBASE( CBM_SP_GameRules, DT_BM_SP_GameRules )
END_NETWORK_TABLE()

#ifndef CLIENT_DLL
void *SendProxy_BMSPGameRules( const SendProp *pProp, const void *pStructBase, const void *pData, CSendProxyRecipients *pRecipients, int objectID )
{
	CBM_SP_GameRules *pRules = BlackMesaSPGameRules();
	Assert( pRules );
	if ( pRecipients )
	{
		pRecipients->SetAllRecipients();
	}
	return pRules;
}

BEGIN_SEND_TABLE( CBM_SP_GameRulesProxy, DT_BM_SP_GameRulesProxy )
	SendPropDataTable( "blackmesa_sp_gamerules_data", 0, &REFERENCE_SEND_TABLE( DT_BM_SP_GameRules ), SendProxy_BMSPGameRules ),
END_SEND_TABLE()

void CBM_SP_GameRulesProxy::Activate( void )
{
	BlackMesaSPGameRules()->Activate();
	BaseClass::Activate();
}
#endif

CBM_SP_GameRules::CBM_SP_GameRules()
{
}

CBM_SP_GameRules::~CBM_SP_GameRules()
{
}

bool CBM_SP_GameRules::ShouldCollide( int collisionGroup0, int collisionGroup1 )
{
	return BlackMesaGlobalShouldCollide( collisionGroup0, collisionGroup1 );
}

#ifndef CLIENT_DLL
void CBM_SP_GameRules::Precache( void )
{
	CBlackMesaPlayer::m_bBlackMesaPlayerNeedsPrecache = true;
}

void CBM_SP_GameRules::RefreshSkillData( bool forceUpdate )
{
	char szExec[256];

	ConVarRef skill( "skill" );
	SetSkillLevel( skill.IsValid() ? skill.GetInt() : 1 );

	// Puzzles have a difficulty of their own
	ConVarRef skill_puzzle( "skill_puzzle" );
	SetSkillPuzzleLevel( skill_puzzle.IsValid() ? skill_puzzle.GetInt() : 1 );

	Q_snprintf( szExec, sizeof( szExec ), "exec skill_manifest.cfg\n" );

	engine->ServerCommand( szExec );
	engine->ServerExecute();
}

const char *CBM_SP_GameRules::GetGameDescription( void )
{
	return "Black Mesa";
}

bool CBM_SP_GameRules::ShouldAutoAim( CBasePlayer *pPlayer, edict_t *target )
{
	return AutoAimSystem()->IsAutoAimAllowed();
}

// true = the slower, more exact check of whether an explosion reaches this NPC
bool CBM_SP_GameRules::ShouldUseRobustRadiusDamage( CBaseEntity *pEntity )
{
	if ( !sv_robust_explosions.GetBool() )
		return false;

	if ( !pEntity->IsNPC() )
		return false;

	CAI_BaseNPC *pNPC = pEntity->MyNPCPointer();
	if ( pNPC->CapabilitiesGet() & bits_CAP_SIMPLE_RADIUS_DAMAGE )
		return false;

	return true;
}

void CBM_SP_GameRules::PlayerSpawn( CBasePlayer *pPlayer )
{
}

void CBM_SP_GameRules::PlayerThink( CBasePlayer *pPlayer )
{
}

bool CBM_SP_GameRules::ClientCommand( CBaseEntity *pEdict, const CCommand &args )
{
	if ( BaseClass::ClientCommand( pEdict, args ) )
		return true;

	CBlackMesaPlayer *pPlayer = static_cast< CBlackMesaPlayer * >( pEdict );
	if ( pPlayer && pPlayer->ClientCommand( args ) )
		return true;

	return false;
}

void CBM_SP_GameRules::ClientSettingsChanged( CBasePlayer *pPlayer )
{
	CBlackMesaPlayer *pBlackMesaPlayer = ToBlackMesaPlayer( pPlayer );
	if ( pBlackMesaPlayer )
	{
		pBlackMesaPlayer->OnClientSettingsChanged();
	}
}

float CBM_SP_GameRules::AdjustPlayerDamageInflicted( float damage )
{
	switch ( GetSkillLevel() )
	{
	case SKILL_EASY:
		return damage * sk_dmg_inflict_scale1.GetFloat();

	case SKILL_MEDIUM:
		return damage * sk_dmg_inflict_scale2.GetFloat();

	case SKILL_HARD:
		return damage * sk_dmg_inflict_scale3.GetFloat();

	default:
		return damage;
	}
}

void CBM_SP_GameRules::AdjustPlayerDamageTaken( CTakeDamageInfo *pInfo )
{
	if ( pInfo->GetDamageType() & ( DMG_DROWN | DMG_CRUSH | DMG_FALL | DMG_POISON ) )
	{
		// Skill level doesn't affect these types of damage.
		return;
	}

	switch ( GetSkillLevel() )
	{
	case SKILL_EASY:
		pInfo->ScaleDamage( sk_dmg_take_scale1.GetFloat() );
		break;

	case SKILL_MEDIUM:
		pInfo->ScaleDamage( sk_dmg_take_scale2.GetFloat() );
		break;

	case SKILL_HARD:
		pInfo->ScaleDamage( sk_dmg_take_scale3.GetFloat() );
		break;
	}
}

void CBM_SP_GameRules::InitDefaultAIRelationships( void )
{
	int i, j;

	CBaseCombatCharacter::AllocateDefaultRelationships();

	for ( i = 0; i < NUM_AI_CLASSES; i++ )
	{
		for ( j = 0; j < NUM_AI_CLASSES; j++ )
		{
			CBaseCombatCharacter::SetDefaultRelationship( (Class_T)i, (Class_T)j, D_NU, 0 );
		}
	}

	BlackMesa_Relationship_Init();
}

const char *CBM_SP_GameRules::AIClassText( int classType )
{
	return "Black Mesa";
}

void CBM_SP_GameRules::CreateStandardEntities( void )
{
	BaseClass::CreateStandardEntities();

	CBaseEntity::Create( "blackmesa_sp_gamerules", vec3_origin, vec3_angle );
}

void CBM_SP_GameRules::Activate( void )
{
	// Only the tram ride (maps starting with bm_c0a0) runs with sv_turbophysics
	bool bTurboPhysics = !V_strncmp( STRING( gpGlobals->mapname ), "bm_c0a0", 7 );
	sv_turbophysics.SetValue( bTurboPhysics );
}
#endif

#ifdef CLIENT_DLL
void RecvProxy_BMSPGameRules( const RecvProp *pProp, void **pOut, void *pData, int objectID )
{
	CBM_SP_GameRules *pRules = BlackMesaSPGameRules();
	Assert( pRules );
	*pOut = pRules;
}

BEGIN_RECV_TABLE( CBM_SP_GameRulesProxy, DT_BM_SP_GameRulesProxy )
	RecvPropDataTable( "blackmesa_sp_gamerules_data", 0, 0, &REFERENCE_RECV_TABLE( DT_BM_SP_GameRules ), RecvProxy_BMSPGameRules ),
END_RECV_TABLE()
#endif
