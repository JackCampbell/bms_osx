//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: The server side of the player: damage and armour, picking things up, spawning and default items,
//			zoom, flashlight checks, spectating, teams and domination.
//
//			Speed, sprint and recoil are in bms_player_shared.cpp, jumping in bms_gamemovement.cpp, and carrying
//			objects in bms_pickup_controller.cpp.
//
//=============================================================================//

#include "cbase.h"
#include "bms_player.h"
#include "bms_weapon_base.h"
#include "bms_viewmodel.h"
#include "bms_shareddefs.h"
#include "bm_playeranimstate.h"
#include "ai_basenpc.h"
#include "ai_speech.h"
#include "AI_ResponseSystem.h"
#include "sceneentity.h"
#include "in_buttons.h"
#include "ilagcompensationmanager.h"
#include "player_pickup.h"
#include "predicted_viewmodel.h"
#include "tier2/resourceprecacher.h"
#include "physics.h"
#include "vphysics/player_controller.h"
#include "gib.h"
#include "team.h"
#include "viewport_panel_names.h"
#include "engine/IEngineSound.h"
#include "SoundEmitterSystem/isoundemittersystembase.h"
#include "hl2_player.h"
#include "datacache/imdlcache.h"
#include "bm_mp_gamerules.h"
#include "bm_mp_teamplay_gamerules.h"
#include "bms_game_instance_data.h"
#include "ai_interactions.h"
#include "trains.h"
#include "particle_parse.h"
#include "env_zoom.h"
#include "props.h"
#include "physobj.h"
#include "bone_setup.h"
#include "eventqueue.h"
#include "info_camera_link.h"
#include "point_camera.h"
#include "script_intro.h"
#include "ammodef.h"
#include "bms_ragdoll_manager.h"
#include "autoaimsystem.h"
#include "info_observer_menu.h"
#include "logic_playerproxy.h"
#include "npc_alien_slave.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sv_mp_spawneffect_player( "sv_mp_spawneffect_player", "1", 0 );
ConVar sv_speed_usedampen_allow( "sv_speed_usedampen_allow", "1", FCVAR_NOTIFY, "Allow the use key to slow down airborne players." );
ConVar sv_speed_usedampen( "sv_speed_usedampen", "0.975", 0, "Factor to slow airborne players down by when they hold the use key.", false, 1.0f, true, 1.0f );
ConVar player_respawn_protection_time( "player_respawn_protection_time", "3", FCVAR_NOTIFY, "Spawn protection time." );
ConVar player_respawn_alpha( "player_respawn_alpha", "24", FCVAR_HIDDEN, "[0, 255]" );
// player_model_scale, player_voice_chance and autoaim_unlock_target change nothing in the game, and
// player_debug_hulls does nothing either
ConVar player_model_scale( "player_model_scale", "1", FCVAR_DEVELOPMENTONLY | FCVAR_CHEAT );
ConVar player_debug_hulls( "player_debug_hulls", "0", FCVAR_DEVELOPMENTONLY | FCVAR_CHEAT );
ConVar autoaim_unlock_target( "autoaim_unlock_target", "0.8666" );
ConVar player_state_transitions( "player_state_transitions", "-2", FCVAR_CHEAT, "player_state_transitions <ent index or -1 for all>. Show player state transitions." );
ConVar player_voice_chance( "player_voice_chance", "2", 0, "", true, 0.0f, true, 100.0f );
ConVar rr_debugplayer( "rr_debugplayer", "-1", 0, "Player entindex for which to print speech attempts (0 for all)" );
ConVar sk_player_friendly_check_range( "sk_player_friendly_check_range", "600", FCVAR_CHEAT, "Max distance between a player and friendly npc before the weapon lowers." );
ConVar bm_domination_streak( "bm_domination_streak", "5", FCVAR_CHEAT, "Number of times a player is killed in a row before they are dominated.", true, 0.0f, false, 0.0f );

IResponseSystem *s_BlackMesaPlayerResponseSystem = NULL;

extern CBaseEntity *FindPickerEntity( CBasePlayer *pPlayer );

//-----------------------------------------------------------------------------
// Purpose: Run a vcd on the player under the crosshair
//-----------------------------------------------------------------------------
void TestVCD( const CCommand &args )
{
	CBaseEntity *pEntity = FindPickerEntity( UTIL_GetCommandClient() );
	if ( pEntity && pEntity->IsPlayer() )
	{
		CBlackMesaPlayer *pPlayer = ToBlackMesaPlayer( pEntity );
		if ( pPlayer )
		{
			if ( args.ArgC() >= 2 )
			{
				InstancedScriptedScene( pPlayer, args[1], NULL, 0.0f, false, NULL, true );
			}
		}
	}
}
static ConCommand player_testvcd( "player_testvcd", TestVCD, "Run a vcd on the player currently under your crosshair. Format is player_testvcd <vcd>. ", FCVAR_CHEAT );

//-----------------------------------------------------------------------------
// Purpose: Make the player under the crosshair speak a concept
//-----------------------------------------------------------------------------
// The console command is player_testrr, not tf_testrr as the message below says
void TestRR( const CCommand &args )
{
	if ( args.ArgC() < 2 )
	{
		Msg( "No concept specified. Format is tf_testrr <concept>\n" );
		return;
	}

	CBaseEntity *pEntity = NULL;
	const char *pszConcept = args[1];

	if ( args.ArgC() == 3 )
	{
		pszConcept = args[2];
		pEntity = UTIL_PlayerByName( args[1] );
	}

	if ( !pEntity || !pEntity->IsPlayer() )
	{
		pEntity = FindPickerEntity( UTIL_GetCommandClient() );
		if ( !pEntity || !pEntity->IsPlayer() )
		{
			pEntity = ToBasePlayer( UTIL_GetCommandClient() );
		}
	}

	if ( pEntity && pEntity->IsPlayer() )
	{
		CBlackMesaPlayer *pPlayer = ToBlackMesaPlayer( pEntity );
		if ( pPlayer )
		{
			pPlayer->SpeakIfAllowed( pszConcept, SPEECH_PRIORITY_NORMAL );
		}
	}
}
static ConCommand player_testrr( "player_testrr", TestRR, "Force the player under your crosshair to speak a response rule concept. Format is player_testrr <concept>, or player_testrr <player name> <concept>", FCVAR_CHEAT );

//-----------------------------------------------------------------------------
// Purpose: Ragdoll entity the client turns a dead player into
//-----------------------------------------------------------------------------
class CBlackMesaRagdoll : public CBaseAnimatingOverlay
{
public:
	DECLARE_CLASS( CBlackMesaRagdoll, CBaseAnimatingOverlay );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual ~CBlackMesaRagdoll();

	virtual int ObjectCaps( void ) { return BaseClass::ObjectCaps() | FCAP_DONT_SAVE; }
	virtual int UpdateTransmitState() { return SetTransmitState( FL_EDICT_ALWAYS ); }

	void PruneThink( void );
#ifdef _MSC_VER
	void InitRagdoll( CBlackMesaPlayer *pPlayer, int nDeathFlags );
#endif

public:
	CNetworkHandle( CBaseEntity, m_hPlayer );
	CNetworkVector( m_vecRagdollVelocity );
	CNetworkVector( m_vecRagdollOrigin );
	CNetworkVar( int, m_iDeathPose );
	CNetworkVar( int, m_iDeathFrame );
	CNetworkVar( bool, m_bInterpOrigin );
};

LINK_ENTITY_TO_CLASS( player_ragdoll, CBlackMesaRagdoll );

IMPLEMENT_SERVERCLASS_ST_NOBASE( CBlackMesaRagdoll, DT_BlackMesaRagdoll )
	SendPropArray3( SENDINFO_ARRAY3( m_ModulationColors ), SendPropInt( SENDINFO_ARRAY( m_ModulationColors ), 32, SPROP_UNSIGNED, SendProxy_Color32ToInt ) ),
	SendPropVector( SENDINFO( m_vecOrigin ), -1, SPROP_CHANGES_OFTEN | SPROP_COORD_MP, 0.0f, HIGH_DEFAULT, SendProxy_Origin ),
	SendPropVector( SENDINFO( m_vecRagdollOrigin ), -1, SPROP_COORD_MP ),
	SendPropEHandle( SENDINFO( m_hPlayer ) ),
	SendPropModelIndex( SENDINFO( m_nModelIndex ) ),
	SendPropInt( SENDINFO( m_nForceBone ), 8, 0 ),
	SendPropVector( SENDINFO( m_vecForce ), -1, SPROP_NOSCALE ),
	SendPropVector( SENDINFO( m_vecRagdollVelocity ) ),
	SendPropInt( SENDINFO( m_iDeathPose ), 13, 0 ),
	SendPropInt( SENDINFO( m_iDeathFrame ), 5 ),
	SendPropInt( SENDINFO( m_iTeamNum ), TEAMNUM_NUM_BITS, 0 ),
	SendPropInt( SENDINFO( m_bClientSideAnimation ), 1, SPROP_UNSIGNED ),
	SendPropBool( SENDINFO( m_bInterpOrigin ) ),
	SendPropInt( SENDINFO( m_nDeathFlags ), 2, SPROP_UNSIGNED ),
END_SEND_TABLE()

BEGIN_DATADESC( CBlackMesaRagdoll )
	DEFINE_THINKFUNC( PruneThink ),
END_DATADESC()

static const char *s_pszPlayerModels[] =
{
	"models/player.mdl",
	"models/Player/mp_scientist_hev.mdl",
	"models/weapons/v_hands.mdl",
};

static const char *s_pszPlayerSounds[] =
{
	"Multiplayer.HevImpact1",
	"Multiplayer.HevImpact2",
	"Multiplayer.HevImpact3",
	"Multiplayer.HevImpact4",
	"HUDQuickInfo.LowAmmo",
	"HUDQuickInfo.LowHealth",
	"Bullets.DefaultNearmiss",
	"Geiger.BeepHigh",
	"Geiger.BeepLow",
	"Player.LongJump",
	"Player.DoubleJump",
	"Player.AirBoostJump",
	"Player.Break",
	"HL2Player.SprintStart",
	"HL2Player.FlashLightOn",
	"HL2Player.FlashLightOff",
	"HL2Player.TrainUse",
	"HL2Player.BurnPain",
	"Multiplayer.BurnPain",
	"Multiplayer.FallDamage",
	"Multiplayer.Drownstart",
	"Multiplayer.DrownContinue",
	"item_spawnplayer.pick",
};

static const char *s_pszPlayerParticles[] =
{
	"grenade_explosion_01",
	"flashlight_firstperson",
	"flashlight_thirdperson",
	"blood_impact_red_01",
	"shield_effect_1",
	"shield_effect_2",
	"shield_effect_3",
	"shield_effect_4",
	"xen_portal",
	"xen_portal_lines",
};

static const char *s_pszPlayerEntities[] =
{
	ItemIDToClassname( 27 ),	// item_ammo_box
};

PRECACHE_REGISTER_BEGIN( GLOBAL, PlayerPrecache )
	for ( int i = 0; i < ARRAYSIZE( s_pszPlayerParticles ); i++ )
	{
		PRECACHE( PARTICLE_SYSTEM, s_pszPlayerParticles[i] );
	}
	for ( int i = 0; i < ARRAYSIZE( s_pszPlayerSounds ); i++ )
	{
		PRECACHE( GAMESOUND, s_pszPlayerSounds[i] );
	}
	for ( int i = 0; i < ARRAYSIZE( s_pszPlayerModels ); i++ )
	{
		PRECACHE( MODEL, s_pszPlayerModels[i] );
	}
	for ( int i = 0; i < ARRAYSIZE( s_pszPlayerEntities ); i++ )
	{
		PRECACHE( ENTITY, s_pszPlayerEntities[i] );
	}
PRECACHE_REGISTER_END()

ConVar bm_lagcompensation_max_usercmds( "bm_lagcompensation_max_usercmds", "5", FCVAR_NOTIFY | FCVAR_CHEAT );
ConVar bm_lagcompensation_speedmult( "bm_lagcompensation_speedmult", "1.5", FCVAR_NOTIFY | FCVAR_CHEAT );
ConVar bm_lagcompensation_default_maxspeed( "bm_lagcompensation_default_maxspeed", "300", FCVAR_NOTIFY | FCVAR_CHEAT );
ConVar bm_lagcompensation_playerdist( "bm_lagcompensation_playerdist", "0", FCVAR_NOTIFY | FCVAR_CHEAT );

//-----------------------------------------------------------------------------
// Purpose: Toggle the suit zoom
//-----------------------------------------------------------------------------
void CC_ToggleZoom( void )
{
	CBasePlayer *pPlayer = UTIL_GetCommandClient();
	if ( pPlayer )
	{
		CBlackMesaPlayer *pBMPlayer = dynamic_cast< CBlackMesaPlayer * >( pPlayer );
		if ( pBMPlayer && pBMPlayer->IsSuitEquipped() )
		{
			pBMPlayer->ToggleZoom();
		}
	}
}
static ConCommand toggle_zoom( "toggle_zoom", CC_ToggleZoom, "Toggles zoom display" );

class CPhysicsPlayerCallback : public IPhysicsPlayerControllerEvent
{
public:
	int ShouldMoveTo( IPhysicsObject *pObject, const Vector &position )
	{
		CBlackMesaPlayer *pPlayer = (CBlackMesaPlayer *)pObject->GetGameData();
		if ( pPlayer )
		{
			if ( pPlayer->TouchedPhysics() )
			{
				return 0;
			}
		}
		return 1;
	}
};

static CPhysicsPlayerCallback playerCallback;

//==============================================================================================
// CAPPED PLAYER PHYSICS DAMAGE TABLE
//==============================================================================================
// Used instead of the normal physics damage table after a logic_playerproxy gets EnableCappedPhysicsDamage:
// { speed squared, damage }, so a flying object does 30 damage at most
static impactentry_t cappedPlayerLinearTable[] =
{
	{ 150*150, 5 },
	{ 250*250, 10 },
	{ 450*450, 20 },
	{ 550*550, 30 },
};

static impactentry_t cappedPlayerAngularTable[] =
{
	{ 100*100, 10 },
	{ 150*150, 20 },
	{ 200*200, 30 },
};

static impactdamagetable_t gCappedPlayerImpactDamageTable =
{
	cappedPlayerLinearTable,
	cappedPlayerAngularTable,

	ARRAYSIZE(cappedPlayerLinearTable),
	ARRAYSIZE(cappedPlayerAngularTable),

	24*24.0f,	// minimum linear speed
	360*360.0f,	// minimum angular speed
	2.0f,		// can't take damage from anything under 2kg

	5.0f,		// anything less than 5kg is "small"
	5.0f,		// never take more than 5 pts of damage from anything under 5kg
	36*36.0f,	// <5kg objects must go faster than 36 in/s to do damage

	0.0f,		// large mass in kg (no large mass effects)
	1.0f,		// large mass scale
	2.0f,		// large mass falling scale
	320.0f,		// min velocity for player speed to cause damage

};

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::StateThink_ACTIVE(  )
{
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::StateThink_INTRO(  )
{
	TryToPutPlayerInGame();
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::StateThink_OBSERVER(  )
{
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::StateEnter_DYING(  )
{
	RemoveAllItems( true );
	SetMoveType( MOVETYPE_NONE );
	AddSolidFlags( FSOLID_NOT_SOLID );

	if ( VPhysicsGetObject() )
	{
		VPhysicsGetObject()->Sleep();
	}

	m_bPlayedFreezeCamSound = false;
	m_bAbortFreezeCam = false;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::StateEnter_INTRO(  )
{
	RemoveAllItems( true );
	StartObserverMode( OBS_MODE_ROAMING );
	SetViewOffset( vec3_origin );
	SetMoveType( MOVETYPE_NONE );
	AddSolidFlags( FSOLID_NOT_SOLID );
	AddEffects( EF_NODRAW | EF_NOSHADOW );

	if ( VPhysicsGetObject() )
	{
		VPhysicsGetObject()->Sleep();
	}

	m_Local.m_iHideHUD = HIDEHUD_WEAPONSELECTION | HIDEHUD_HEALTH | HIDEHUD_MISCSTATUS;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::StateEnter_ACTIVE(  )
{
	SetMoveType( MOVETYPE_WALK );
	RemoveEffects( EF_NODRAW | EF_NOSHADOW );
	RemoveSolidFlags( FSOLID_NOT_SOLID );
	m_Local.m_iHideHUD = 0;

	if ( VPhysicsGetObject() )
	{
		VPhysicsGetObject()->Wake();
	}
}

//-----------------------------------------------------------------------------
// Vortigaunts that are not mind controlled count as friends, so the player's weapon lowers when aimed at them
Disposition_t CBlackMesaPlayer::IRelationType( CBaseEntity *pTarget )
{
	CNPC_AlienSlave *pSlave = dynamic_cast< CNPC_AlienSlave * >( pTarget );
	if ( pSlave )
	{
		if ( !pSlave->IsPossessed() )
			return D_LI;
	}
	return BaseClass::IRelationType( pTarget );
}

//-----------------------------------------------------------------------------
CBlackMesaPlayer * CBlackMesaPlayer::CreatePlayer( const char *className, edict_t *ed )
{
	CBlackMesaPlayer::s_PlayerEdict = ed;
	return (CBlackMesaPlayer*)CreateEntityByName( className );
}

//-----------------------------------------------------------------------------
CAI_Expresser			* CBlackMesaPlayer::CreateExpresser(  )
{
	m_pExpresser = new CMultiplayer_Expresser( this );
	if ( !m_pExpresser )
		return NULL;

	m_pExpresser->Connect( this );
	return m_pExpresser;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::SetRadiationChargeState( bool bState )
{
	m_bRadiationChargeState = bState;
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::GetRadiationChargeState(  )
{
	return m_bRadiationChargeState;
}

//-----------------------------------------------------------------------------
// Draws the weapon with its first-time pickup animation. Goes through every other weapon first, so that it is
// a real switch even if the weapon is already out.
void CBlackMesaPlayer::PerformForcedWeaponDeployByID( BMWeaponID iWeaponID )
{
	m_iForcedWeaponDeployID = -1;

	if ( iWeaponID > WEAPON_MAX - 1 )
		return;

	const char *pszClassname = WeaponIDToClassname( iWeaponID );
	CBaseCombatWeapon *pWeapon = Weapon_OwnsThisType( pszClassname );
	if ( !pWeapon )
		return;

	for ( int i = 0; i < MAX_WEAPONS; i++ )
	{
		CBaseCombatWeapon *pOther = GetWeapon( i );
		if ( !pOther )
			continue;

		// Compares a place in the inventory with a weapon ID, so it skips an unrelated weapon
		if ( i == (int)iWeaponID )
			continue;

		Weapon_Switch( pOther );
	}

	m_iForcedWeaponDeployID = iWeaponID;
	Weapon_Switch( pWeapon );
	m_iForcedWeaponDeployID = -1;
}

//-----------------------------------------------------------------------------
BMWeaponID CBlackMesaPlayer::GetForcedWeaponDeployID(  )
{
	return (BMWeaponID)m_iForcedWeaponDeployID;
}

//-----------------------------------------------------------------------------
// Input on the player, with a weapon class name such as weapon_crowbar. Does nothing if they don't have it.
void CBlackMesaPlayer::InputPerformForcedWeaponDeploy( inputdata_t &inputdata )
{
	PerformForcedWeaponDeployByID( (BMWeaponID)ClassnameToWeaponID( inputdata.value.String() ) );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::PostConstructor( const char *szClassname )
{
	BaseClass::PostConstructor( szClassname );

	if ( g_pGameRules->IsMultiplayer() )
	{
		CreateExpresser();
	}
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::ModifyOrAppendPlayerCriteria( AI_CriteriaSet& set )
{
	set.AppendCriteria( "playersuit", IsSuitEquipped() ? "1" : "0" );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::ModifyOrAppendCriteria( AI_CriteriaSet& set )
{
	BaseClass::ModifyOrAppendCriteria( set );

	ModifyOrAppendPlayerCriteria( set );

	bool bSpeaking = GetExpresser()->IsSpeaking();
	set.AppendCriteria( "speaking", bSpeaking ? "1" : "0" );
	bool bDrowning = ( gpGlobals->curtime >= PlayerDrownTime() );
	set.AppendCriteria( "drowning", bDrowning ? "1" : "0" );

	string_t iszClass = NULL_STRING;
	const CUtlVector< SPlayerModelData > &models = GetBlackMesaGameInstanceData().GetAcceptablePlayerModels()->GetModelDataVector();
	for ( int i = 0; i < models.Count(); i++ )
	{
		if ( models[i].m_iszModel == GetModelName() )
		{
			iszClass = models[i].m_iszCriteria;
			break;
		}
	}

	set.AppendCriteria( "class", ( iszClass != NULL_STRING ) ? STRING( iszClass ) : "default" );
}

//-----------------------------------------------------------------------------
IResponseSystem * CBlackMesaPlayer::GetResponseSystem(  )
{
	return s_BlackMesaPlayerResponseSystem;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::OnSpokeConcept( AIConcept_t concept, AI_Response *response )
{
	if ( developer.GetInt() > 1 )
	{
		Msg( "%3.1f: %s Say( %s, %d )\n", gpGlobals->curtime, GetPlayerName(), concept, m_iPendingSpeechPriority );
	}

	m_iCurrentSpeechPriority = m_iPendingSpeechPriority;
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::SpeakIfAllowed( AIConcept_t concept, SpeechPriorityType priority, const char *modifiers, char *pszOutResponseChosen, size_t bufsize, IRecipientFilter *filter )
{
	if ( !IsAlive() || !g_pGameRules->IsMultiplayer() )
	{
		return false;
	}

	if ( priority < m_iCurrentSpeechPriority )
	{
		if ( rr_debugplayer.GetInt() == entindex() || rr_debugplayer.GetInt() == 0 )
		{
			DevMsg( "%s not speaking %s - priority %d is too low to interrupt\n", GetPlayerName(), concept, priority );
		}
		return false;
	}

	if ( rr_debugplayer.GetInt() == entindex() || rr_debugplayer.GetInt() == 0 )
	{
		Msg( "%3.1f: %s SpeakIfAllowed( %s, %d )\n", gpGlobals->curtime, GetPlayerName(), concept, priority );
	}

	m_iPendingSpeechPriority = priority;
	return GetExpresser()->Speak( concept, modifiers, pszOutResponseChosen, bufsize, filter );
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::Speak( AIConcept_t concept, const char *modifiers, char *pszOutResponseChosen, size_t bufsize, IRecipientFilter *filter )
{
	if ( IsAlive() && g_pGameRules->IsMultiplayer() )
		return GetExpresser()->Speak( concept, modifiers, pszOutResponseChosen, bufsize, filter );

	return false;
}

//-----------------------------------------------------------------------------
float CBlackMesaPlayer::PlayScene( const char *pszScene, float flDelay, AI_Response *response, IRecipientFilter *filter )
{
	MDLCACHE_CRITICAL_SECTION();
	return InstancedScriptedScene( this, pszScene, NULL, flDelay, false, response, true, filter );
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::GetResponseSceneFromConcept( AIConcept_t concept, char *pszScene, int nBufSize )
{
	AI_Response response;
	if ( GetExpresser()->SpeakFindResponse( response, concept ) )
	{
		if ( response.IsApplyContextToWorld() )
		{
			CBaseEntity *pEntity = CBaseEntity::Instance( engine->PEntityOfEntIndex( 0 ) );
			if ( pEntity )
			{
				pEntity->AddContext( response.GetContext() );
			}
		}
		else
		{
			AddContext( response.GetContext() );
		}

		V_memcpy( pszScene, response.GetResponsePtr(), nBufSize );
		return true;
	}

	return false;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::UpdateExpression(  )
{
	char szScene[ MAX_PATH ];
	szScene[0] = 0;
	if ( !GetResponseSceneFromConcept( "TLK_PLAYER_EXPRESSION", szScene, sizeof( szScene ) ) )
	{
		ClearExpression();
		m_flNextRandomExpressionTime = gpGlobals->curtime + RandomFloat( 30, 40 );
		return;
	}

	// Ignore updates that choose the same scene
	if ( m_iszExpressionScene != NULL_STRING && stricmp( STRING( m_iszExpressionScene ), szScene ) == 0 )
		return;

	if ( m_hExpressionSceneEnt )
	{
		ClearExpression();
	}

	m_iszExpressionScene = AllocPooledString( szScene );
	float flDuration = InstancedScriptedScene( this, szScene, &m_hExpressionSceneEnt, 0.0, true, NULL, true );
	m_flNextRandomExpressionTime = gpGlobals->curtime + flDuration;
}

//-----------------------------------------------------------------------------
// Runs every tick, because its next think is set to the current time
void CBlackMesaPlayer::PlayerThink(  )
{
	GetViewModel();

	if ( g_pGameRules->IsMultiplayer() )
	{
		if ( m_pCurStateInfo && m_pCurStateInfo->pfnThink )
		{
			(this->*m_pCurStateInfo->pfnThink)();
		}

		if ( IsAlive() && m_flNextRandomExpressionTime >= 0 && gpGlobals->curtime > m_flNextRandomExpressionTime )
		{
			ClearExpression();
			m_iszExpressionScene = NULL_STRING;
			UpdateExpression();
		}

		if ( m_PainSoundTimer.IsElapsed() )
		{
			SetRenderMode( kRenderNormal );
		}
	}

	SetContextThink( &CBlackMesaPlayer::PlayerThink, gpGlobals->curtime, "PlayerThink" );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::ClearExpression(  )
{
	if ( m_hExpressionSceneEnt != NULL )
	{
		StopScriptedScene( this, m_hExpressionSceneEnt );
	}
	m_flNextRandomExpressionTime = gpGlobals->curtime;
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::IsReadyToPlay(  )
{
	if ( g_pGameRules && g_pGameRules->IsTeamplay() && GetTeamNumber() <= TEAM_SPECTATOR )
		return false;

	if ( g_pGameRules && g_pGameRules->IsMultiplayer() && !g_pGameRules->IsTeamplay() && GetTeamNumber() != TEAM_UNASSIGNED )
		return false;

	return true;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::CreateViewModel( int viewmodelindex )
{
	if ( GetViewModel( viewmodelindex ) )
		return;

	CBaseViewModel *vm = ( CBaseViewModel * )CreateEntityByName( "blackmesa_viewmodel" );
	if ( vm )
	{
		vm->SetAbsOrigin( GetAbsOrigin() );
		vm->SetOwner( this );
		vm->SetIndex( viewmodelindex );
		DispatchSpawn( vm );
		vm->FollowEntity( this, false );
		m_hViewModel.Set( viewmodelindex, vm );
	}
}

//-----------------------------------------------------------------------------
#line 714
// Gives back health lost to poison and drowning, up to 10 every 2 seconds
void CBlackMesaPlayer::CheckTimeBasedDamage(  )
{
	// If we don't have any time based damage return.
	if ( !g_pGameRules->Damage_IsTimeBased( m_bitsDamageType ) )
		return;

	// only check for time based damage approx. every 2 seconds
	if ( fabs( gpGlobals->curtime - m_tbdPrev ) < 2.0 )
		return;

	m_tbdPrev = gpGlobals->curtime;

	for ( int i = 0; i < CDMG_TIMEBASED; i++ )
	{
		int iDamage = g_timedBasedDamage[i].bitsDamage;

		// make sure bit is set for damage type
		if ( !( m_bitsDamageType & iDamage ) )
			continue;

		byte bDuration = g_timedBasedDamage[i].nDuration;
		switch ( i )
		{
		case itbd_PoisonRecover:
			// NOTE: this hack is actually used to RESTORE health
			// after the player has been poisoned.
			if ( m_nPoisonDmg > m_nPoisonRestored )
			{
				int nDif = MIN( m_nPoisonDmg - m_nPoisonRestored, 10 );
				TakeHealth( nDif, DMG_GENERIC );
				m_nPoisonRestored += nDif;
			}
			break;

		case itbd_DrownRecover:
			// NOTE: this hack is actually used to RESTORE health
			// after the player has been drowning and finally takes a breath
			if ( m_idrowndmg > m_idrownrestored )
			{
				int idif = MIN( m_idrowndmg - m_idrownrestored, 10 );
				TakeHealth( idif, DMG_GENERIC );
				m_idrownrestored += idif;
			}
			break;
		}

		if ( m_rgbTimeBasedDamage[i] )
		{
			// decrement damage duration, detect when done.
			if ( !m_rgbTimeBasedDamage[i] || --m_rgbTimeBasedDamage[i] == 0 )
			{
				m_rgbTimeBasedDamage[i] = 0;
				// if we're done, clear damage bits
				m_bitsDamageType &= ~iDamage;
			}
		}
		else
		{
			// first time taking this damage type - init damage duration
			m_rgbTimeBasedDamage[i] = bDuration;
		}
	}
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::GetCharacterModelData( const char *pszCharacter, const char **ppszModel, const SPlayerModelData **ppData )
{
	*ppData = NULL;

	if ( g_pGameRules->IsMultiplayer() )
	{
		*ppszModel = "models/Player/mp_scientist_hev.mdl";

		if ( m_nPlayerState == STATE_ACTIVE )
		{
			pszCharacter = BlackMesaMPGameRules()->GetOverrideCharacter( pszCharacter, GetTeamNumber() );
		}
	}

	const CUtlVector< SPlayerModelData > &models = GetBlackMesaGameInstanceData().GetAcceptablePlayerModels()->GetModelDataVector();
	for ( int i = 0; i < models.Count(); i++ )
	{
		if ( !strcmp( STRING( models[i].m_iszName ), pszCharacter ) )
		{
			if ( models.IsValidIndex( i ) )
			{
				*ppData = &models[i];
				if ( models.IsValidIndex( i ) )
					*ppszModel = STRING( ( *ppData )->m_iszModel );
			}

			break;
		}
	}
}

//-----------------------------------------------------------------------------
int CBlackMesaPlayer::ValidatePlayerSkin( int nSkin )
{
	return clamp( nSkin, 0, GetModelPtr()->numskinfamilies() );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::SetCharacterSkin( int nSkin )
{
	m_nSkin = ValidatePlayerSkin( nSkin );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::SetCharacterType( const char *pszCharacter )
{
	if ( !pszCharacter || !*pszCharacter )
		return;

	char szCharacter[32];
	V_strncpy( szCharacter, pszCharacter, sizeof( szCharacter ) );
	Q_RemoveAllEvilCharacters( szCharacter );

	const CUtlVector< SPlayerModelData > &models = GetBlackMesaGameInstanceData().GetAcceptablePlayerModels()->GetModelDataVector();
	for ( int i = 0; i < models.Count(); i++ )
	{
		if ( !strcmp( STRING( models[i].m_iszName ), szCharacter ) )
		{
			V_strncpy( m_szCharacterName, szCharacter, sizeof( m_szCharacterName ) );
			break;
		}
	}
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::SetCharacterColors( color32 (&colors)[3] )
{
	for ( int i = 0; i < 3; i++ )
	{
		m_CharacterColors[i].r = colors[i].r;
		m_CharacterColors[i].g = colors[i].g;
		m_CharacterColors[i].b = colors[i].b;
		m_CharacterColors[i].a = colors[i].a;
	}
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::OnFullyConnected(  )
{
}

//-----------------------------------------------------------------------------
extern int g_interactionBeneathicleVictimGrab;
extern int g_interactionBeneathicleVictimReleased;

bool CBlackMesaPlayer::HandleInteraction( int interactionType, void *data, CBaseCombatCharacter* sourceEnt )
{
	if ( interactionType == g_interactionBarnacleVictimDangle )
		return false;

	if ( interactionType == g_interactionBarnacleVictimReleased || interactionType == g_interactionBeneathicleVictimReleased )
	{
		m_afPhysicsFlags &= ~PFLAG_ONBARNACLE;
		SetMoveType( MOVETYPE_WALK );
		return true;
	}
	else if ( interactionType == g_interactionBarnacleVictimGrab || interactionType == g_interactionBeneathicleVictimGrab )
	{
		m_afPhysicsFlags |= PFLAG_ONBARNACLE;
		ClearUseEntity();
		return true;
	}

	return false;
}

//-----------------------------------------------------------------------------
// What the player starts with. Singleplayer has an empty loadout, so there it comes from the map or the save.
// Multiplayer: the loadout in CPlayerWeaponLoadout::Init (bms_game_instance_data.cpp), unless the spawn point
// has "itemstogive" or the map has a game_player_equip.
void CBlackMesaPlayer::GiveDefaultItems(  )
{
	bool bGiveLoadout = g_pGameRules->IsMultiplayer() ? !UsesSpawnpointWeapons() : true;

	if ( g_pGameRules->IsMultiplayer() )
	{
		EquipSuit();

		CBaseEntity *pEquip = NULL;
		while ( ( pEquip = gEntList.FindEntityByClassname( pEquip, "game_player_equip" ) ) != NULL )
		{
			bGiveLoadout = false;
			pEquip->Touch( this );
		}
	}

	if ( bGiveLoadout )
	{
		const CUtlVector< SAmmoLoadout > &ammo = GetBlackMesaGameInstanceData().GetPlayerWeaponLoadout()->GetAmmoLoadoutList();
		for ( int i = 0; i < ammo.Count(); i++ )
		{
			GiveAmmo( ammo[i].m_nCount, STRING( ammo[i].m_iszAmmo ) );
		}

		const CUtlVector< SWeaponLoadout > &weapons = GetBlackMesaGameInstanceData().GetPlayerWeaponLoadout()->GetWeaponLoadoutList();
		for ( int i = 0; i < weapons.Count(); i++ )
		{
			GiveNamedItem( STRING( weapons[i].m_iszWeapon ) );
		}
	}

	SwitchToDefaultWeapon();
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::SwitchToDefaultWeapon(  )
{
	const char *pszWeapon = engine->GetClientConVarValue( entindex(), "cl_defaultweapon" );
	CBaseCombatWeapon *pWeapon = Weapon_OwnsThisType( pszWeapon );
	if ( pWeapon )
	{
		Weapon_Switch( pWeapon );
	}
	else
	{
		Weapon_Switch( Weapon_OwnsThisType( "weapon_crowbar" ) );
	}
}

//-----------------------------------------------------------------------------
extern int gEvilImpulse101;

// impulse 101
void CBlackMesaPlayer::GiveAllItems(  )
{
	if ( !sv_cheats->GetBool() )
		return;

	gEvilImpulse101 = true;

	EquipSuit();

	for ( int i = 0; i <= WEAPON_MAX - 1; i++ )
	{
		if ( i == WEAPON_HEADCRAB )
			continue;

		if ( i != WEAPON_ASSASSIN_GLOCK )
		{
			GiveNamedItem( WeaponIDToClassname( i ) );
		}
	}

	for ( int i = 1; i <= AMMO_MAX - 1; i++ )
	{
		GiveAmmo( 999, AmmoIDToAmmoName( i ) );
	}

	gEvilImpulse101 = false;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::PlayerUse(  )
{
	// Was use pressed or released?
	if ( ! ((m_nButtons | m_afButtonPressed | m_afButtonReleased) & IN_USE) )
		return;

	// In the air the use key brakes instead of using things: x 0.975 per command, so stronger at high tick rates
	if ( !( GetFlags() & FL_ONGROUND ) && !( GetFlags() & FL_INWATER ) && sv_speed_usedampen_allow.GetBool() )
	{
		// Slow airborne players down
		float flDampen = sv_speed_usedampen.GetFloat();
#ifdef _MSC_VER
		SetAbsVelocity( Vector( GetLocalVelocity().x * flDampen, GetLocalVelocity().y * flDampen, GetLocalVelocity().z ) );
#else
		Vector vecVelocity;
		vecVelocity.x = GetLocalVelocity().x * flDampen;
		vecVelocity.y = GetLocalVelocity().y * flDampen;
		vecVelocity.z = GetLocalVelocity().z;
		SetAbsVelocity( vecVelocity );
#endif
	}
	else
	{
		if ( m_afButtonPressed & IN_USE )
		{
			// Currently using a latched entity?
			if ( ClearUseEntity() )
			{
				return;
			}
			else
			{
				if ( m_afPhysicsFlags & PFLAG_DIROVERRIDE )
				{
					m_afPhysicsFlags &= ~PFLAG_DIROVERRIDE;
					m_iTrain = TRAIN_NEW|TRAIN_OFF;
					return;
				}
				else
				{	// Start controlling the train!
					CBaseEntity *pTrain = GetGroundEntity();
					if ( pTrain && !( pTrain->ObjectCaps() & FCAP_DIRECTIONAL_USE ) )
					{
						pTrain = pTrain->GetParent();
						if ( pTrain && !( pTrain->ObjectCaps() & FCAP_DIRECTIONAL_USE ) )
							pTrain = NULL;
					}

					if ( pTrain && !(m_nButtons & IN_JUMP) && (GetFlags() & FL_ONGROUND) && pTrain->OnControls(this) )
					{
						m_afPhysicsFlags |= PFLAG_DIROVERRIDE;
						m_iTrain = TrainSpeed(pTrain->m_flSpeed, ((CFuncTrackTrain*)pTrain)->GetMaxSpeed());
						m_iTrain |= TRAIN_NEW;
						EmitSound( "HL2Player.TrainUse" );
						return;
					}
				}
			}

			// Tracker 3926:  We can't +USE something if we're climbing a ladder
			if ( GetMoveType() == MOVETYPE_LADDER )
			{
				return;
			}
		}

		if( m_flTimeUseSuspended > gpGlobals->curtime )
		{
			// Something has temporarily stopped us being able to USE things.
			// Obviously, this should be used very carefully.(sjb)
			return;
		}

		CBaseEntity *pUseEntity = FindUseEntity();

		// Found an object
		if ( pUseEntity )
		{
			//!!!UNDONE: traceline here to prevent +USEing buttons through walls			
			int caps = pUseEntity->ObjectCaps();
			variant_t emptyVariant;

			if ( m_afButtonPressed & IN_USE )
			{
				// Robin: Don't play sounds for NPCs, because NPCs will allow respond with speech.
				if ( !pUseEntity->MyNPCPointer() )
				{
					EmitSound( "HL2Player.Use" );
				}
			}

			if ( ( (m_nButtons & IN_USE) && (caps & FCAP_CONTINUOUS_USE) ) ||
				 ( (m_afButtonPressed & IN_USE) && (caps & (FCAP_IMPULSE_USE|FCAP_ONOFF_USE)) ) )
			{
				if ( caps & FCAP_CONTINUOUS_USE )
					m_afPhysicsFlags |= PFLAG_USING;

				pUseEntity->AcceptInput( "Use", this, this, emptyVariant, USE_TOGGLE );
			}
			// UNDONE: Send different USE codes for ON/OFF.  Cache last ONOFF_USE object to send 'off' if you turn away
			else if ( (m_afButtonReleased & IN_USE) && (pUseEntity->ObjectCaps() & FCAP_ONOFF_USE) )	// BUGBUG This is an "off" use
			{
				pUseEntity->AcceptInput( "Use", this, this, emptyVariant, USE_TOGGLE );
			}
			else
			{
				return;
			}

			// Debounce the use key
			m_Local.m_nOldButtons |= IN_USE;
			m_afButtonPressed &= ~IN_USE;
		}
		else if ( m_afButtonPressed & IN_USE )
		{
			// Signal that we want to play the deny sound, unless the user is +USEing on a ladder!
			// The sound is emitted in ItemPostFrame, since that occurs after GameMovement::ProcessMove which
			// lets the ladder code unset this flag.
			m_bPlayUseDenySound = true;
		}
	}
}

//-----------------------------------------------------------------------------
extern ConVar sk_player_head;
extern ConVar sk_player_chest;
extern ConVar sk_player_stomach;
extern ConVar sk_player_arm;
extern ConVar sk_player_leg;

// Extra damage for head shots and so on. Multiplayer only: in singleplayer every hit on the player counts x1.
float CBlackMesaPlayer::GetHitgroupDamageScale( int iHitGroup, const CTakeDamageInfo &info )
{
	if ( g_pGameRules && g_pGameRules->IsMultiplayer() )
	{
		switch ( iHitGroup )
		{
#ifndef _MSC_VER
		case HITGROUP_GENERIC:
			return 1.0f;
#endif

		case HITGROUP_HEAD:
			return sk_player_head.GetFloat();

		case HITGROUP_CHEST:
			return sk_player_chest.GetFloat();

		case HITGROUP_STOMACH:
			return sk_player_stomach.GetFloat();

		case HITGROUP_LEFTARM:
		case HITGROUP_RIGHTARM:
			return sk_player_arm.GetFloat();

		case HITGROUP_LEFTLEG:
		case HITGROUP_RIGHTLEG:
			return sk_player_leg.GetFloat();

		default:
			return 1.0f;
		}
	}

	return 1.0f;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::TraceBloodEffect( float flDamage, const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr )
{
	Vector vecNegDir = vecDir * -1;
	QAngle angles;
	VectorAngles( vecNegDir, angles );

	const Vector &vecVelocity = GetAbsVelocity();
	TraceBleed( flDamage, vecDir, ptr, info.GetDamageType() );
	DispatchParticleEffect( "blood_impact_red_01", ptr->endpos, vecVelocity, angles );
}

//-----------------------------------------------------------------------------
extern void UTIL_ArmorImpactEffect( const Vector &vecOrigin, const Vector &vecNormal, int iArmor, CBaseEntity *pEntity );

void CBlackMesaPlayer::TraceArmorEffect( int iArmor, const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr )
{
	static const char *hevEffects[] =
	{
		"shield_effect_1",
		"shield_effect_2",
		"shield_effect_3",
		"shield_effect_4",
	};

	static const char *soundEffects[] =
	{
		"Multiplayer.HevImpact1",
		"Multiplayer.HevImpact2",
		"Multiplayer.HevImpact3",
		"Multiplayer.HevImpact4",
	};

	const Vector &vecVelocity = GetAbsVelocity();

	Vector vecInvDir = vecDir * -1;
	QAngle angles;
	VectorAngles( vecInvDir, angles );

	// One effect and sound per 25 armour
	int iLevel = clamp( (int)( ( (float)iArmor / (float)GetMaxBattery() ) * 4.0f ), 0, 3 );

	{
		CReliableBroadcastRecipientFilter filter;
		filter.AddRecipientsByPAS( GetAbsOrigin() );
		EmitSound( filter, entindex(), soundEffects[iLevel] );
	}

	UTIL_ArmorImpactEffect( ptr->endpos, -ptr->plane.normal, ArmorValue(), this );
	DispatchParticleEffect( hevEffects[iLevel], ptr->endpos, vecVelocity, angles );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::TraceAttack( const CTakeDamageInfo &inputInfo, const Vector &vecDir, trace_t *ptr, CDmgAccumulator *pAccumulator )
{
	// Spawn protection. Only damage with custom bit 2 goes through it, which is the gluon gun.
	if ( g_pGameRules->IsMultiplayer() && !m_PainSoundTimer.IsElapsed() && !( inputInfo.GetDamageCustom() & 2 ) )
		return;

	if ( m_takedamage != DAMAGE_YES )
		return;

	CTakeDamageInfo info = inputInfo;
	info.ScaleDamage( GetHitgroupDamageScale( ptr->hitgroup, info ) );

	CBaseEntity *pAttacker = info.GetAttacker();
	if ( pAttacker && pAttacker->IsPlayer() )
	{
		// Prevent team damage here so blood doesn't appear
		if ( info.GetAttacker()->IsPlayer() && !g_pGameRules->FPlayerCanTakeDamage( this, pAttacker, info ) )
			return;
	}

	m_nForceBone = ptr->physicsbone;
	SetLastHitGroup( ptr->hitgroup );

	CDisablePredictionFiltering disabler;

	if ( inputInfo.GetDamage() > 0 )
	{
		// In multiplayer an armoured player shows shield sparks and no blood
		if ( g_pGameRules->IsMultiplayer() && ArmorValue() )
		{
			TraceArmorEffect( ArmorValue(), info, vecDir, ptr );
		}
		else
		{
			TraceBloodEffect( info.GetDamage(), info, vecDir, ptr );
		}
	}

	AddMultiDamage( info, this );
}

//-----------------------------------------------------------------------------
extern ConVar player_debug_print_damage;
extern bool IsInCommentaryMode( void );

// All damage to the player, in this order: spawn protection, god mode, friendly fire, skill scale
// (sk_dmg_take_scale1 to 3), then armour, then health
int CBlackMesaPlayer::OnTakeDamage( const CTakeDamageInfo &inputInfo )
{
	if ( !m_PainSoundTimer.IsElapsed() && inputInfo.GetDamageType() != -1 && !( inputInfo.GetDamageCustom() & 2 ) )
		return 0;

	if ( GetFlags() & FL_GODMODE )
		return 0;

	// Already dead
	if ( !IsAlive() )
		return 0;

	CTakeDamageInfo info = inputInfo;

	if ( IsInCommentaryMode() )
	{
		if ( !ShouldTakeDamageInCommentaryMode( info ) )
			return 0;
	}

	if ( !g_pGameRules->FPlayerCanTakeDamage( this, info.GetAttacker(), info ) )
	{
		// Refuse the damage
		return 0;
	}

	if ( info.GetDamageType() & DMG_BLAST_SURFACE )
	{
		if ( GetWaterLevel() > 2 )
		{
			// Don't take blast damage from anything above the surface.
			if ( info.GetInflictor()->GetWaterLevel() == 0 )
				return 0;
		}
	}

	// Early out if there's no damage
	if ( !info.GetDamage() )
		return 0;

	m_iHealthBeforeDamage = m_iHealth;

	if ( m_debugOverlays & OVERLAY_BUDDHA_MODE )
	{
		if ( ( m_iHealth - info.GetDamage() ) <= 0 )
		{
			m_iHealth = 1;
			return 0;
		}
	}

	if ( info.GetDamage() > 0 )
	{
		if ( info.GetAttacker() )
			NotifyFriendsOfDamage( info.GetAttacker() );
	}

	if ( info.GetDamageType() != DMG_GENERIC || info.GetAttacker() != this || info.GetInflictor() != this )
	{
		info.AdjustPlayerDamageTakenForSkillLevel();
	}

	int ffound = true;
	int fmajor;
	int fcritical;
	int fTookDamage;
	int ftrivial;
	// The share of the damage that gets past the armour
	float flRatio = 0.2f;

	float flHealthPrev = m_iHealth;
	int bitsDamage = inputInfo.GetDamageType();
	// Armour used up per point it absorbs: 100 armour absorbs 200 damage
	float flBonus = 0.5f;

	if ( ( info.GetDamageType() & DMG_BLAST ) && g_pGameRules->IsMultiplayer() )
	{
		// blasts damage armor more.
		flBonus *= 2;
	}

	// print to console if the appropriate cvar is set
	if ( player_debug_print_damage.GetBool() && info.GetDamage() > 0 )
	{
		char dmgtype[64];
		CTakeDamageInfo::DebugGetDamageTypeString( info.GetDamageType(), dmgtype, 512 );
		char outputString[256];
		Q_snprintf( outputString, 256, "%f: Player %s at [%0.2f %0.2f %0.2f] took %f damage from %s, type %s\n", gpGlobals->curtime, GetDebugName(),
			GetAbsOrigin().x, GetAbsOrigin().y, GetAbsOrigin().z, info.GetDamage(), info.GetInflictor()->GetDebugName(), dmgtype );
		Msg( "%s\n", outputString );
	}

	// keep track of amount of damage last sustained
	m_lastDamageAmount = info.GetDamage();

	// With armour left, health takes 20% of the damage and armour loses 40% (80% for multiplayer explosions)
	if ( ArmorValue() && !( info.GetDamageType() & ( DMG_FALL | DMG_DROWN | DMG_POISON | DMG_RADIATION ) ) )// armor doesn't protect against fall or drown damage!
	{
		float flNew = info.GetDamage() * flRatio;

		float flArmor;

		flArmor = ( info.GetDamage() - flNew ) * flBonus;

		// Does this use more armor than we have?
		if ( flArmor > ArmorValue() )
		{
			flArmor = ArmorValue();
			flArmor *= ( 1 / flBonus );
			flNew = info.GetDamage() - flArmor;
			m_DmgSave = ArmorValue();
			SetArmorValue( 0 );
		}
		else
		{
			m_DmgSave = flArmor;
			SetArmorValue( ArmorValue() - flArmor );
		}

		info.SetDamage( flNew );
	}

	// Call up to the base class
	fTookDamage = CBaseCombatCharacter::OnTakeDamage( info );

	// Early out if the base class took no damage
	if ( !fTookDamage )
		return 0;

	// add to the damage total for clients, which will be sent as a single
	// message at the end of the frame
	if ( info.GetInflictor() && info.GetInflictor()->edict() )
		m_DmgOrigin = info.GetInflictor()->GetAbsOrigin();

	m_DmgTake += (int)info.GetDamage();

	// Reset damage time countdown for each type of time based damage player just sustained
	for ( int i = 0; i < CDMG_TIMEBASED; i++ )
	{
		int iDamage = g_timedBasedDamage[i].bitsDamage;
		if ( ( info.GetDamageType() & iDamage ) && g_pGameRules->Damage_IsTimeBased( iDamage ) )
		{
			m_rgbTimeBasedDamage[i] = 0;
		}
	}

	if ( gpGlobals->curtime > m_flNextFlinchTime )
	{
		// 6 is BM_PLAYERANIMEVENT_CUSTOM_GESTURE. PlayerAnimEvent_t's own numbers are different, hence the cast.
		DoAnimationEvent( (PlayerAnimEvent_t)6, GetFlinchActivity() );
		m_flNextFlinchTime = gpGlobals->curtime + 1.0f;
	}

	// Display any effect associate with this damage type
	DamageEffect( info.GetDamage(), bitsDamage );

	// how bad is it, doc?
	ftrivial = ( m_iHealth > 75 || m_lastDamageAmount < 5 );
	fmajor = ( m_lastDamageAmount > 25 );
	fcritical = ( m_iHealth < 30 );

	m_bitsDamageType |= bitsDamage; // Save this so we can report it to the client
	m_bitsHUDDamage = -1;  // make sure the damage bits get resent

	while ( fTookDamage && ( !ftrivial || g_pGameRules->Damage_IsTimeBased( bitsDamage ) ) && ffound && bitsDamage )
	{
		ffound = false;

		if ( bitsDamage & DMG_CLUB )
		{
			if ( fmajor )
				SetSuitUpdate( "!HEV_DMG4", false, SUIT_NEXT_IN_30SEC );	// minor fracture
			bitsDamage &= ~DMG_CLUB;
			ffound = true;
		}
		if ( bitsDamage & ( DMG_FALL | DMG_CRUSH ) )
		{
			if ( fmajor )
				SetSuitUpdate( "!HEV_DMG5", false, SUIT_NEXT_IN_30SEC );	// major fracture
			else
				SetSuitUpdate( "!HEV_DMG4", false, SUIT_NEXT_IN_30SEC );	// minor fracture

			bitsDamage &= ~( DMG_FALL | DMG_CRUSH );
			ffound = true;
		}

		if ( bitsDamage & DMG_BULLET )
		{
			if ( m_lastDamageAmount > 5 )
				SetSuitUpdate( "!HEV_DMG6", false, SUIT_NEXT_IN_30SEC );	// blood loss detected

			bitsDamage &= ~DMG_BULLET;
			ffound = true;
		}

		if ( bitsDamage & DMG_SLASH )
		{
			if ( fmajor )
				SetSuitUpdate( "!HEV_DMG1", false, SUIT_NEXT_IN_30SEC );	// major laceration
			else
				SetSuitUpdate( "!HEV_DMG0", false, SUIT_NEXT_IN_30SEC );	// minor laceration

			bitsDamage &= ~DMG_SLASH;
			ffound = true;
		}

		if ( bitsDamage & DMG_SONIC )
		{
			if ( fmajor )
				SetSuitUpdate( "!HEV_DMG2", false, SUIT_NEXT_IN_1MIN );	// internal bleeding
			bitsDamage &= ~DMG_SONIC;
			ffound = true;
		}

		if ( bitsDamage & ( DMG_POISON | DMG_PARALYZE ) )
		{
			if ( bitsDamage & DMG_POISON )
			{
				m_nPoisonDmg += info.GetDamage();
				m_tbdPrev = gpGlobals->curtime;
				m_rgbTimeBasedDamage[itbd_PoisonRecover] = 0;
			}

			SetSuitUpdate( "!HEV_DMG3", false, SUIT_NEXT_IN_1MIN );	// blood toxins detected
			bitsDamage &= ~( DMG_POISON | DMG_PARALYZE );
			ffound = true;
		}

		if ( bitsDamage & DMG_ACID )
		{
			SetSuitUpdate( "!HEV_DET1", false, SUIT_NEXT_IN_1MIN );	// hazardous chemicals detected
			bitsDamage &= ~DMG_ACID;
			ffound = true;
		}

		if ( bitsDamage & DMG_NERVEGAS )
		{
			SetSuitUpdate( "!HEV_DET0", false, SUIT_NEXT_IN_1MIN );	// biohazard detected
			bitsDamage &= ~DMG_NERVEGAS;
			ffound = true;
		}

		if ( bitsDamage & DMG_RADIATION )
		{
			SetSuitUpdate( "!HEV_DET2", false, SUIT_NEXT_IN_1MIN );	// radiation detected
			bitsDamage &= ~DMG_RADIATION;
			ffound = true;
		}
		if ( bitsDamage & DMG_SHOCK )
		{
			bitsDamage &= ~DMG_SHOCK;
			ffound = true;
		}
	}

	float flPunch = RandomFloat( -2, -3.5 );

	if ( hl2_episodic.GetBool() && info.GetAttacker() && !FInViewCone( info.GetAttacker() ) )
	{
		if ( info.GetDamage() > 10.0f )
			flPunch = -10;
		else
			flPunch = RandomFloat( -5, -7 );
	}

	float flForceScale = Clamp( info.GetDamageForce().Length() / 2048.0f, 0.0625f, 16.0f );

	m_Local.m_vecPunchAngle.SetX( flPunch * sqrtf( flForceScale ) );
	m_Local.m_vecPunchAngle.SetY( RandomFloat( 1, -1 ) * sqrtf( flForceScale ) );

	if ( fTookDamage && !ftrivial && fmajor && flHealthPrev >= 75 )
	{
		// first time we take major damage...
		// turn automedic on if not on
		SetSuitUpdate( "!HEV_MED1", false, SUIT_NEXT_IN_30MIN );	// automedic on

		// give morphine shot if not given recently
		SetSuitUpdate( "!HEV_HEAL7", false, SUIT_NEXT_IN_30MIN );	// morphine shot
	}

	if ( fTookDamage && !ftrivial && fcritical && flHealthPrev < 75 )
	{
		// already took major damage, now it's critical...
		if ( m_iHealth < 6 )
			SetSuitUpdate( "!HEV_HLTH3", false, SUIT_NEXT_IN_10MIN );	// near death
		else if ( m_iHealth < 20 )
			SetSuitUpdate( "!HEV_HLTH2", false, SUIT_NEXT_IN_10MIN );	// health critical

		// give critical health warnings
		if ( !random->RandomInt( 0, 3 ) && flHealthPrev < 50 )
			SetSuitUpdate( "!HEV_DMG7", false, SUIT_NEXT_IN_5MIN ); //seek medical attention
	}

	// if we're taking time based damage, warn about its continuing effects
	if ( fTookDamage && g_pGameRules->Damage_IsTimeBased( info.GetDamageType() ) && flHealthPrev < 75 )
	{
		if ( flHealthPrev < 50 )
		{
			if ( !random->RandomInt( 0, 3 ) )
				SetSuitUpdate( "!HEV_DMG7", false, SUIT_NEXT_IN_5MIN ); //seek medical attention
		}
		else
			SetSuitUpdate( "!HEV_HLTH1", false, SUIT_NEXT_IN_10MIN );	// health dropping
	}

	// Do special explosion damage effect
	if ( bitsDamage & DMG_BLAST )
	{
		OnDamagedByExplosion( info );
	}

	return fTookDamage;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::PainSound( const CTakeDamageInfo &info )
{
	CBaseEntity *pAttacker = info.GetAttacker();
	if ( pAttacker && pAttacker != this && m_RespawnTimer.IsElapsed() )
	{
		if ( SpeakIfAllowed( "TLK_PLAYER_HURT", SPEECH_PRIORITY_NORMAL ) )
		{
			m_RespawnTimer.Start( 1.5f );
		}
	}
}

//-----------------------------------------------------------------------------
// "Seize" means cease: said when the head comes out of the water after the air had run out
void CBlackMesaPlayer::SpeakSeizeDrowning(  )
{
	SpeakIfAllowed( "TLK_PLAYER_SEIZE_DROWNING", SPEECH_PRIORITY_NORMAL );
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::ShouldPlayerGib( const CTakeDamageInfo &info )
{
	return ShouldGib( info );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::StartAdmireGlovesAnimation(  )
{
	MDLCACHE_CRITICAL_SECTION();

	CBaseViewModel *pViewModel = GetViewModel( 0 );
	if ( pViewModel && !GetActiveWeapon() )
	{
		pViewModel->SetWeaponModel( "models/weapons/v_hands.mdl", NULL );
		ShowViewModel( true );

		int iSequence = pViewModel->SelectWeightedSequence( ACT_VM_IDLE );
		if ( iSequence >= 0 )
		{
			pViewModel->SendViewModelMatchingSequence( iSequence );
			m_flAdmireGlovesAnimTime = gpGlobals->curtime + pViewModel->SequenceDuration( iSequence );
		}
	}
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::HandleAdmireGlovesAnimation(  )
{
	CBaseViewModel *pViewModel = GetViewModel( 0 );
	if ( !pViewModel || pViewModel->GetOwningWeapon() )
	{
		m_flAdmireGlovesAnimTime = 0;
		return;
	}

	if ( m_flAdmireGlovesAnimTime == 0 )
		return;

	if ( m_flAdmireGlovesAnimTime > gpGlobals->curtime )
	{
		pViewModel->m_flPlaybackRate = 1.0f;
		pViewModel->StudioFrameAdvance();
	}
	else if ( m_flAdmireGlovesAnimTime < gpGlobals->curtime )
	{
		m_flAdmireGlovesAnimTime = 0;
		pViewModel->SetWeaponModel( NULL, NULL );
	}
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::NoteWeaponFired(  )
{
	Assert( m_pCurrentCommand );
	if ( m_pCurrentCommand )
	{
		m_iLastWeaponFireUsercmd = m_pCurrentCommand->command_number;
	}

	// Firing a weapon ends spawn protection
	m_PainSoundTimer.Invalidate();
}

//-----------------------------------------------------------------------------
extern ConVar sv_maxunlag;

// true = move this entity back to where the shooter saw it. Only near or in front of someone who is shooting.
bool CBlackMesaPlayer::WantsLagCompensationOnEntity( const CBaseEntity *pEntity, const CUserCmd *pCmd, const CBitVec<MAX_EDICTS> *pEntityTransmitBits ) const
{
	// No need to lag compensate at all if we're not attacking in this command and
	// we haven't attacked recently.
	bool bAttacking = ( pCmd->buttons & IN_ATTACK ) || ( pCmd->buttons & IN_ATTACK2 );
	bool bTooOld = ( pCmd->command_number - m_iLastWeaponFireUsercmd ) > bm_lagcompensation_max_usercmds.GetInt();
	if ( !bAttacking && bTooOld )
		return false;

	// If this entity hasn't been transmitted to us and acked, then don't bother lag compensating it.
	if ( pEntityTransmitBits && !pEntityTransmitBits->Get( pEntity->entindex() ) )
		return false;

	const Vector &vMyOrigin = GetAbsOrigin();
	const Vector &vHisOrigin = pEntity->GetAbsOrigin();

	// get max distance player could have moved within max lag compensation time, 
	// multiply by 1.5 to to avoid "dead zones"  (sqrt(2) would be the exact value)
	float flMaxSpeed = ToBasePlayer( const_cast< CBaseEntity * >( pEntity ) ) ? ToBasePlayer( const_cast< CBaseEntity * >( pEntity ) )->MaxSpeed() : bm_lagcompensation_default_maxspeed.GetFloat();

	float flMaxDistance = bm_lagcompensation_speedmult.GetFloat() * flMaxSpeed * sv_maxunlag.GetFloat();
	if ( bm_lagcompensation_playerdist.GetFloat() > 0.0f )
	{
		flMaxDistance = bm_lagcompensation_playerdist.GetFloat();
	}

	// If the player is within this distance, lag compensate them in case they're running past us.
	if ( ( vHisOrigin - vMyOrigin ).Length() < flMaxDistance )
		return true;

	// If their origin is not within a 45 degree cone in front of us, no need to lag compensate.
	Vector vForward;
	AngleVectors( pCmd->viewangles, &vForward );

	Vector vDiff = vHisOrigin - vMyOrigin;
	VectorNormalize( vDiff );

	float flCosAngle = 0.707107f;	// 45 degree angle
	if ( vForward.Dot( vDiff ) < flCosAngle )
		return false;

	return true;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::CmdJoinTeam( int iTeam )
{
	if ( g_pGameRules->IsTeamplay() && BlackMesaMPTeamplayGameRules() )
	{
		if ( BlackMesaMPTeamplayGameRules()->ShouldBlockTeamChange( iTeam, GetTeamNumber() ) )
		{
			ClientPrint( this, HUD_PRINTCENTER, "Team is full" );
			engine->ClientCommand( edict(), "chooseteam" );
			return;
		}

		// "jointeam -2" = auto-assign
		if ( iTeam == -2 )
		{
			iTeam = BlackMesaMPTeamplayGameRules()->GetTeamWithFewestPlayers();
		}
	}
	else if ( g_pGameRules->IsMultiplayer() && BlackMesaMPGameRules() && iTeam > TEAM_SPECTATOR )
	{
		ClientPrint( this, HUD_PRINTCENTER, "Team is full" );
		engine->ClientCommand( edict(), "chooseteam" );
		return;
	}

	ChangeTeam( iTeam );
}

//-----------------------------------------------------------------------------
// Adds armour, up to 100. Returns false (so the battery stays) without the suit or when already full.
bool CBlackMesaPlayer::ApplyBattery( float flPower, bool bSilent )
{
	if ( flPower > 0 && ArmorValue() < GetMaxBattery() && IsSuitEquipped() )
	{
#ifdef _MSC_VER
		char szcharge[64];
#endif
		IncrementArmorValue( (int)flPower, GetMaxBattery() );

		if ( !bSilent )
		{
			CPASAttenuationFilter filter( this, "item.PickupBattery" );
			EmitSound( filter, entindex(), "item.PickupBattery" );
		}

		CSingleUserRecipientFilter user( this );
		user.MakeReliable();

		UserMessageBegin( user, "ItemPickup" );
			WRITE_STRING( "item_battery" );
		MessageEnd();

		if ( !bSilent )
		{
			// Suit reports new power level
			// For some reason this wasn't working in release build -- round it.
#ifdef _MSC_VER
			int pct = (int)( ( ArmorValue() * 100.0 ) * ( 1.0 / GetMaxBattery() ) + 0.5 );
#else
			int pct = (int)( ( ArmorValue() * 100.0 ) / GetMaxBattery() + 0.5 );
#endif
			pct = ( pct / 5 );
			if ( pct > 0 )
				pct--;

#ifndef _MSC_VER
			char szcharge[64];
#endif
			Q_snprintf( szcharge, sizeof( szcharge ), "!HEV_%1dP", pct );
			SetSuitUpdate( szcharge, false, SUIT_NEXT_IN_30SEC );
		}

		return true;
	}

	return false;
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::EquipLongJump( bool bSilent )
{
	if ( !m_JumpData.m_bHasJumpModule )
	{
		m_JumpData.m_bHasJumpModule = true;

		if ( !bSilent )
		{
			SetSuitUpdate( "!HEV_LONG_JUMP", false, SUIT_NEXT_IN_1MIN );
		}

		if ( g_pGameRules && g_pGameRules->IsMultiplayer() )
		{
			SetBodygroup( FindBodygroupByName( "longjump" ), 1 );
		}

		return true;
	}

	return false;
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::RemoveLongJump(  )
{
	if ( m_JumpData.m_bHasJumpModule )
	{
		m_JumpData.m_bHasJumpModule = false;

		if ( g_pGameRules && g_pGameRules->IsMultiplayer() )
		{
			SetBodygroup( FindBodygroupByName( "longjump" ), 0 );
		}

		return true;
	}

	return false;
}

//-----------------------------------------------------------------------------
// The sound of braking in a long jump, once a second at most
void CBlackMesaPlayer::DoLongJumpBreak(  )
{
	if ( m_JumpData.m_flLastLongJumpBreakTime + 1.0f < gpGlobals->curtime )
	{
		m_JumpData.m_flLastLongJumpBreakTime = gpGlobals->curtime;

		if ( m_sndLJBreak )
		{
			CSoundEnvelopeController::GetController().SoundDestroy( m_sndLJBreak );
		}

		CPASAttenuationFilter filter( this );
		m_sndLJBreak = CSoundEnvelopeController::GetController().SoundCreate( filter, entindex(), "Player.Break" );
		CSoundEnvelopeController::GetController().Play( m_sndLJBreak, 1.0f, 100 );
	}
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::OnFinishDuck(  )
{
	if ( GetAbsVelocity().Length() > 190.0f && GetGroundEntity() )
	{
		CPASAttenuationFilter filter( this, "Player.Slide" );
		EmitSound( filter, entindex(), "Player.Slide" );
	}
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::SetupBones( matrix3x4_t *pBoneToWorld, int boneMask )
{
	VPROF_BUDGET( "CBlackMesaPlayer::SetupBones", VPROF_BUDGETGROUP_SERVER_ANIM );

	// Set the mdl cache semaphore.
	MDLCACHE_CRITICAL_SECTION();

	// Get the studio header.
	CStudioHdr *pStudioHdr = GetModelPtr();

	Vector pos[MAXSTUDIOBONES];
	QuaternionAligned q[MAXSTUDIOBONES];

	// Adjust hit boxes based on IK driven offset.
	Vector adjOrigin = GetAbsOrigin() + Vector( 0, 0, m_flEstIkOffset );

	// FIXME: pass this into Studio_BuildMatrices to skip transforms
	CBoneBitList boneComputed;
	if ( m_pIk )
	{
		m_iIKCounter++;
		m_pIk->Init( pStudioHdr, GetAbsAngles(), adjOrigin, gpGlobals->curtime, m_iIKCounter, boneMask );
		GetSkeleton( pStudioHdr, pos, q, boneMask );

		m_pIk->UpdateTargets( pos, q, pBoneToWorld, boneComputed );
		CalculateIKLocks( gpGlobals->curtime );
		m_pIk->SolveDependencies( pos, q, pBoneToWorld, boneComputed );
	}
	else
	{
		GetSkeleton( pStudioHdr, pos, q, boneMask );
	}

	CBaseAnimating *pParent = dynamic_cast< CBaseAnimating* >( GetMoveParent() );
	if ( pParent )
	{
		// We're doing bone merging, so do special stuff here.
		CBoneCache *pParentCache = pParent->GetBoneCache();
		if ( pParentCache )
		{
			BuildMatricesWithBoneMerge( 
				pStudioHdr, 
				m_PlayerAnimState->GetRenderAngles(),
				adjOrigin, 
				pos, 
				q, 
				pBoneToWorld, 
				pParent, 
				pParentCache );

			return;
		}
	}

	Studio_BuildMatrices( 
		pStudioHdr, 
		m_PlayerAnimState->GetRenderAngles(),
		adjOrigin, 
		pos, 
		q, 
		-1,
		GetModelScale(), // Scaling
		pBoneToWorld,
		boneMask );
}

//-----------------------------------------------------------------------------
extern bool PlayerPickupControllerIsHoldingEntity( CBaseEntity *pPickupController, CBaseEntity *pHeldEntity );
extern float PlayerPickupGetHeldObjectMass( CBaseEntity *pPickupControllerEntity, IPhysicsObject *pHeldObject );
extern CBaseEntity *GetPlayerHeldEntity( CBasePlayer *pPlayer );

bool CBlackMesaPlayer::IsHoldingEntity( CBaseEntity *pEnt )
{
	return PlayerPickupControllerIsHoldingEntity( m_hUseEntity, pEnt );
}

//-----------------------------------------------------------------------------
float CBlackMesaPlayer::GetHeldObjectMass( IPhysicsObject *pHeldObject )
{
	return PlayerPickupGetHeldObjectMass( m_hUseEntity, pHeldObject );
}

//-----------------------------------------------------------------------------
CBaseEntity		* CBlackMesaPlayer::GetHeldObject(  )
{
	return GetPlayerHeldEntity( this );
}

//-----------------------------------------------------------------------------
// Can the use key lift this? A limit of 0 means no limit.
bool CBlackMesaPlayer::CanPickupObject( CBaseEntity *pObject, float massLimit, float sizeLimit )
{
	//Must be valid
	if ( pObject == NULL )
		return false;

	//Must move with physics
	if ( pObject->GetMoveType() != MOVETYPE_VPHYSICS )
		return false;

	// No pickups in multiplayer
	if ( g_pGameRules && g_pGameRules->IsMultiplayer() )
		return false;

	IPhysicsObject *pList[VPHYSICS_MAX_OBJECT_LIST_COUNT];
	int count = pObject->VPhysicsGetObjectList( pList, ARRAYSIZE(pList) );

	//Must have a physics object
	if (!count)
		return false;

	float objectMass = 0;
	bool checkEnable = false;
	for ( int i = 0; i < count; i++ )
	{
		objectMass += pList[i]->GetMass();
		if ( !pList[i]->IsMoveable() )
		{
			checkEnable = true;
		}
		if ( pList[i]->GetGameFlags() & FVPHYSICS_NO_PLAYER_PICKUP )
			return false;
		if ( pList[i]->IsHinged() )
			return false;
	}

	//Must be under our threshold weight
	if ( massLimit > 0 && objectMass > massLimit )
		return false;

	if ( checkEnable )
	{
		// Allow pickup of phys props that are motion enabled on player pickup
		CPhysicsProp *pProp = dynamic_cast<CPhysicsProp*>(pObject);
		CPhysBox *pBox = dynamic_cast<CPhysBox*>(pObject);
		if ( !pProp && !pBox )
			return false;

		if ( pProp && !(pProp->HasSpawnFlags( SF_PHYSPROP_ENABLE_ON_PHYSCANNON )) )
			return false;

		if ( pBox && !(pBox->HasSpawnFlags( SF_PHYSBOX_ENABLE_ON_PHYSCANNON )) )
			return false;
	}

	if ( sizeLimit > 0 )
	{
		const Vector &size = pObject->CollisionProp()->OBBSize();
		if ( size.x > sizeLimit || size.y > sizeLimit || size.z > sizeLimit )
			return false;
	}

	return true;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::PickupObject( CBaseEntity *pObject, bool bLimitMassAndSize )
{
	// can't pick up what you're standing on
	if ( GetGroundEntity() == pObject )
		return;

	if ( bLimitMassAndSize == true )
	{
		// Carry limits: 35 kg, and 128 units on each side. bm_max_lift_mass and bm_sv_max_lift_size don't change them.
		if ( CanPickupObject( pObject, 35, 128 ) == false )
			return;
	}

	// Can't be picked up if NPCs are on me
	if ( pObject->HasNPCsOnIt() )
		return;

	PlayerPickupObject( this, pObject );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::ForceDropOfCarriedPhysObjects( CBaseEntity *pOnlyIfHoldindThis )
{
	if ( PhysIsInCallback() )
	{
		variant_t value;
		g_EventQueue.AddEvent( this, "ForceDropPhysObjects", value, 0.01f, pOnlyIfHoldindThis, this );
		return;
	}

	ClearUseEntity();
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::InputForceDropPhysObjects( inputdata_t &data )
{
	ForceDropOfCarriedPhysObjects( data.pActivator );
}

//-----------------------------------------------------------------------------
// Nothing calls this, so sprinting is always enabled
void CBlackMesaPlayer::SetSprintingEnabled( bool bEnabled )
{
	if ( !bEnabled )
	{
		SetSprinting( false );
	}

	m_bSprintEnabled = bEnabled;
}

//-----------------------------------------------------------------------------
extern ConVar sv_speed_run;
extern ConVar sv_speed_sprint;

void CBlackMesaPlayer::OnAutoRunChanged( bool bAutoRun )
{
	if ( g_pGameRules->IsMultiplayer() || m_bIsWalking )
		return;

	if ( ( m_nButtons & IN_DUCK ) || ( m_nButtons & IN_SPEED ) )
		return;

	if ( !bAutoRun )
	{
		SetMaxSpeed( sv_speed_run.GetFloat() );
	}
	else
	{
		if ( !IsSuitEquipped() )
			return;

		SetMaxSpeed( sv_speed_sprint.GetFloat() );
	}
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::ToggleZoom(  )
{
	if ( IsZooming() )
	{
		StopZooming();
	}
	else
	{
		StartZooming();
	}
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::StartZooming(  )
{
	CBlackMesaBaseWeapon *pWeapon = static_cast< CBlackMesaBaseWeapon * >( GetActiveWeapon() );
	if ( pWeapon && pWeapon->InIronsights() )
		return;

	// Suit zoom: a 25 degree view in 0.4 seconds
	int iFOV = 25;
	if ( SetFOV( this, iFOV, 0.4f ) )
	{
		m_bZooming = true;
	}
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::StopZooming(  )
{
	int iFOV = GetZoomOwnerDesiredFOV( m_hZoomOwner );

	if ( SetFOV( this, iFOV, 0.2f ) )
	{
		m_bZooming = false;

		// Don't let the weapon fire until the zoom has finished
		CBaseCombatWeapon *pWeapon = GetActiveWeapon();
		if ( pWeapon )
		{
			float flZoomEndTime = m_Local.m_flFOVRate + m_flFOVTime;
			if ( flZoomEndTime > gpGlobals->curtime )
			{
				if ( flZoomEndTime > pWeapon->m_flNextPrimaryAttack || flZoomEndTime > pWeapon->m_flNextSecondaryAttack )
				{
					pWeapon->m_flNextSecondaryAttack = pWeapon->m_flNextPrimaryAttack = flZoomEndTime;
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::IsZooming(  )
{
	return m_bZooming;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::CheckSuitZoom(  )
{
	if ( IsSuitEquipped() )
	{
		if ( m_afButtonReleased & IN_ZOOM )
		{
			StopZooming();
		}
		else if ( m_afButtonPressed & IN_ZOOM )
		{
			StartZooming();
		}
	}
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::SetFlashlightEnabled( bool bState )
{
	m_bFlashlightEnabled = bState;
}

//-----------------------------------------------------------------------------
// Tells NPCs that they are lit by the flashlight, every 0.4 seconds
void CBlackMesaPlayer::CheckNPCFlashlightIlluminance(  )
{
	if ( !FlashlightIsOn() || m_flNextFlashlightCheckTime > gpGlobals->curtime )
		return;

	m_flNextFlashlightCheckTime = gpGlobals->curtime + 0.4;

	for ( int i = 0; i < g_AI_Manager.NumAIs(); i++ )
	{
		CAI_BaseNPC *pNPC = g_AI_Manager.AccessAIs()[i];
		float flDot;
		if ( IsIlluminatedByFlashlight( pNPC, &flDot ) )
		{
			pNPC->PlayerHasIlluminatedNPC( this, flDot );
		}
	}
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::IsIlluminatedByFlashlight( CBaseEntity *pEntity, float *flReturnDot )
{
	if ( !FlashlightIsOn() )
		return false;

	if ( pEntity->Classify() == CLASS_BARNACLE && pEntity->GetEnemy() == this )
	{
		// As long as my flashlight is on, the barnacle that's pulling me in is considered illuminated.
		return true;
	}

	// Within 600 units?
	float flDistSqr = GetAbsOrigin().DistToSqr( pEntity->GetAbsOrigin() );
	if ( flDistSqr > Square( 600 ) )
		return false;

	// Within 22.5 degrees of where the player looks? (the 0.92387 below)
	Vector vecSpot = pEntity->WorldSpaceCenter();
	Vector los;

	// If the eyeposition is too close, move it back. Solves problems
	// caused by the player being too close the target.
	if ( flDistSqr < ( 128 * 128 ) )
	{
		Vector vecForward;
		EyeVectors( &vecForward );
		Vector vecMovedEyePos = EyePosition() - ( vecForward * 128 );
		los = ( vecSpot - vecMovedEyePos );
	}
	else
	{
		los = ( vecSpot - EyePosition() );
	}

	VectorNormalize( los );
	Vector facingDir = EyeDirection3D();
	float flDot = DotProduct( los, facingDir );

	if ( flReturnDot )
	{
		*flReturnDot = flDot;
	}

	if ( flDot < 0.92387f )
		return false;

	if ( !FVisible( pEntity ) )
		return false;

	return true;
}

#ifdef _MSC_VER
void CBlackMesaRagdoll::InitRagdoll( CBlackMesaPlayer *pPlayer, int nDeathFlags )
{
	m_hPlayer = pPlayer;
	m_vecRagdollOrigin = pPlayer->GetAbsOrigin();
	m_vecRagdollVelocity = pPlayer->GetAbsVelocity();
	SetAbsOrigin( m_vecRagdollOrigin );
	SetAbsVelocity( m_vecRagdollVelocity );
	m_nModelIndex = pPlayer->m_nModelIndex;
	m_nForceBone = pPlayer->m_nForceBone;
	m_vecForce = pPlayer->m_vecForce;
	m_bInterpOrigin = true;
	m_takedamage = DAMAGE_NO;
	m_nDeathFlags = nDeathFlags;
	CollisionProp()->SetSolid( SOLID_BBOX );
	SetMoveType( MOVETYPE_STEP );
	SetFriction( 1.0f );
	SetCollisionBounds( VEC_DUCK_HULL_MIN, VEC_DUCK_HULL_MAX );
	SetCollisionGroup( COLLISION_GROUP_DEBRIS );
	CollisionProp()->AddSolidFlags( FSOLID_NOT_SOLID );
	ChangeTeam( pPlayer->GetTeamNumber() );

	color32 white = { 255, 255, 255, 255 };
	for ( int i = 0; i < m_ModulationColors.Count(); i++ )
	{
		m_ModulationColors.GetForModify( i ) = white;
	}

	UseClientSideAnimation();
	SetThink( &CBlackMesaRagdoll::PruneThink );
	SetNextThink( 10.0f );
}
#endif

void CBlackMesaPlayer::CreateRagdollEntity( int nDeathFlags )
{
	if ( !g_pGameRules->IsMultiplayer() )
		return;

#ifdef _MSC_VER
	DestroyRagdoll();
#else
	if ( m_hRagdoll )
	{
		UTIL_Remove( m_hRagdoll );
	}
#endif

	CBlackMesaRagdoll *pRagdoll = dynamic_cast< CBlackMesaRagdoll * >( CreateEntityByName( "player_ragdoll" ) );
	if ( pRagdoll )
	{
#ifdef _MSC_VER
		pRagdoll->InitRagdoll( this, nDeathFlags );
#else
		pRagdoll->m_hPlayer = this;
		pRagdoll->m_vecRagdollOrigin = GetAbsOrigin();
		pRagdoll->m_vecRagdollVelocity = GetAbsVelocity();
		pRagdoll->SetAbsOrigin( pRagdoll->m_vecRagdollOrigin );
		pRagdoll->SetAbsVelocity( pRagdoll->m_vecRagdollVelocity );
		pRagdoll->m_nModelIndex = m_nModelIndex;
		pRagdoll->m_nForceBone = m_nForceBone;
		pRagdoll->m_vecForce = m_vecForce;
		pRagdoll->m_bInterpOrigin = true;
		pRagdoll->m_takedamage = DAMAGE_NO;
		pRagdoll->m_nDeathFlags = nDeathFlags;
		pRagdoll->CollisionProp()->SetSolid( SOLID_BBOX );
		pRagdoll->SetMoveType( MOVETYPE_STEP );
		pRagdoll->SetFriction( 1.0f );
		pRagdoll->SetCollisionBounds( VEC_DUCK_HULL_MIN, VEC_DUCK_HULL_MAX );
		pRagdoll->SetCollisionGroup( COLLISION_GROUP_DEBRIS );
		pRagdoll->CollisionProp()->AddSolidFlags( FSOLID_NOT_SOLID );
		pRagdoll->ChangeTeam( GetTeamNumber() );

		for ( int i = 0; i < pRagdoll->m_ModulationColors.Count(); i++ )
		{
			color32 &clr = pRagdoll->m_ModulationColors.GetForModify( i );
			clr.r = 255;
			clr.g = 255;
			clr.b = 255;
			clr.a = 255;
		}

		pRagdoll->UseClientSideAnimation();
		pRagdoll->SetThink( &CBlackMesaRagdoll::PruneThink );
		pRagdoll->SetNextThink( 10.0f );
#endif
		s_pBlackMesaRagdollManager->AddRagdoll( pRagdoll, BLACKMESA_RAGDOLL_PLAYER );
	}

	m_nRenderFX = kRenderFxRagdoll;
	AddSolidFlags( FSOLID_NOT_SOLID );
	AddEffects( EF_NODRAW | EF_NOSHADOW );
	SetMoveType( MOVETYPE_NONE );

	m_hRagdoll = pRagdoll;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::DestroyRagdoll(  )
{
	CBaseEntity *pRagdoll = m_hRagdoll.Get();
	if ( pRagdoll )
	{
		UTIL_Remove( pRagdoll );
	}
}

//-----------------------------------------------------------------------------
// A small physics object that falls with the player. The view of a dead player comes from it.
void CBlackMesaPlayer::DeathCamEntity(  )
{
	CBaseEntity *pOldCamera = m_hDeathCamera.Get();
	if ( pOldCamera )
	{
		UTIL_Remove( pOldCamera );
	}

	CBaseEntity *pCamera = CBaseEntity::Create( "camera_death", EyePosition(), EyeAngles(), this );
	if ( pCamera )
	{
		IPhysicsObject *pPhysicsObject = pCamera->VPhysicsGetObject();
		if ( pPhysicsObject )
		{
			pPhysicsObject->SetVelocity( &GetAbsVelocity(), NULL );
			pPhysicsObject->ApplyForceCenter( m_vecForce * 0.4f );
		}
	}

	m_hDeathCamera = pCamera;
}

//-----------------------------------------------------------------------------
#include "EntityFlame.h"

bool CBlackMesaPlayer::BecomeRagdollOnClient( const Vector &force )
{
	if ( CanBecomeRagdoll() )
	{
		// Become server-side ragdoll if we're flagged to do it
		VPhysicsDestroyObject();
		AddSolidFlags( FSOLID_NOT_SOLID );
		m_nRenderFX = kRenderFxRagdoll;

		// Have to do this dance because m_vecForce is a network vector
		// and can't be sent to ClampRagdollForce as a Vector *
		Vector vecClampedForce;
		ClampRagdollForce( force, &vecClampedForce );
		m_vecForce = vecClampedForce;

		SetParent( NULL );

		AddFlag( FL_TRANSRAGDOLL );

		SetMoveType( MOVETYPE_NONE );

		SetThink( NULL );

		CEntityFlame *pFlame = dynamic_cast< CEntityFlame * >( GetEffectEntity() );
		if ( pFlame )
		{
			pFlame->SetThink( &CBaseEntity::SUB_Remove );
			pFlame->SetNextThink( gpGlobals->curtime + 0.1f );
		}

		return true;
	}

	return false;
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::IsReadyToSpawn(  ) const
{
	return m_nPlayerState != STATE_DYING;
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::IsPlayerAbleToSpawn(  ) const
{
	if ( !g_pGameRules->FPlayerCanRespawn( const_cast< CBlackMesaPlayer * >( this ) ) )
		return false;

	return m_bClientSettingsReceived;
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::TryToPutPlayerInGame(  )
{
	if ( IsPlayerAbleToSpawn() )
	{
		ForceRespawn();
		return true;
	}

	return false;
}

//-----------------------------------------------------------------------------
#include "gamevars_shared.h"

void CBlackMesaPlayer::HandleFadeToBlack(  )
{
	if ( mp_fadetoblack.GetBool() )
	{
		SetObserverMode( OBS_MODE_CHASE );

		color32_s clr = { 0, 0, 0, 255 };
		UTIL_ScreenFade( this, clr, 0.75, 0, FFADE_OUT | FFADE_STAYOUT );
	}
}

//-----------------------------------------------------------------------------
CBaseEntity		* CBlackMesaPlayer::FindNextObserverTarget( bool bReverse )
{
	int startIndex = GetNextObserverSearchStartPoint( bReverse );

	int	currentIndex = startIndex;
	int iDir = bReverse ? -1 : 1;

	int iMax = m_hObservableEntities.Count() - 1;

	// Make sure the current index is within the max. Can happen if we were previously
	// spectating an object which has been destroyed.
	if ( startIndex > iMax )
	{
		currentIndex = startIndex = 1;
	}

	do
	{
		CBaseEntity *nextTarget = m_hObservableEntities[currentIndex];

		if ( IsValidObserverTarget( nextTarget ) )
			return nextTarget;

		currentIndex += iDir;

		// Loop through the entities
		if ( currentIndex > iMax )
		{
			currentIndex = 0;
		}
		else if ( currentIndex < 0 )
		{
			currentIndex = iMax;
		}
	} while ( currentIndex != startIndex );

	return NULL;
}

//-----------------------------------------------------------------------------
CBaseEntity				* CBlackMesaPlayer::FindNearestObservableTarget( Vector vecOrigin, float flMaxDist )
{
	CBaseEntity *pReturnTarget = NULL;
	float flCurDistSqr = ( flMaxDist * flMaxDist );

	for ( int i = 0; i < gpGlobals->maxClients; i++ )
	{
		CBasePlayer *pPlayer = ToBasePlayer( UTIL_PlayerByIndex( i ) );
		if ( !pPlayer )
			continue;

		if ( !IsValidObserverTarget( pPlayer ) )
			continue;

		float flDistSqr = ( pPlayer->GetAbsOrigin() - vecOrigin ).LengthSqr();
		if ( flDistSqr < flCurDistSqr )
		{
			pReturnTarget = pPlayer;
			flCurDistSqr = flDistSqr;
		}
	}

	return pReturnTarget;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::FindInitialObserverTarget(  )
{
	if ( m_bHoldingUse && g_pGameRules->IsMultiplayer() )
	{
		const char *pszIndex = engine->GetClientConVarValue( entindex(), "bm_loading_screen_index" );
		if ( pszIndex )
		{
			int iIndex = V_atoi( pszIndex );

			CInfoObserverMenu *pObserverMenu = static_cast< CInfoObserverMenu * >( gEntList.FindEntityByClassname( NULL, "info_observer_menu" ) );
			while ( pObserverMenu )
			{
				if ( pObserverMenu->m_iObserverId == iIndex )
				{
					m_hObserverTarget.Set( pObserverMenu );
					SetFOV( this, 100 );
					return;
				}

				pObserverMenu = static_cast< CInfoObserverMenu * >( gEntList.FindEntityByClassname( pObserverMenu, "info_observer_menu" ) );
			}
		}
	}

	// Find the nearest guy near myself
	CBaseEntity *pTarget = FindNearestObservableTarget( GetAbsOrigin(), FLT_MAX );
	if ( pTarget )
	{
		m_hObserverTarget.Set( pTarget );
	}
}

//-----------------------------------------------------------------------------
void PhysObjectSleep( IPhysicsObject *pObject );

void CBlackMesaPlayer::StateEnter_OBSERVER(  )
{
	RemoveAllItems( true );
	PhysObjectSleep( VPhysicsGetObject() );

	// Always start a spectator session in chase mode
	m_iObserverLastMode = OBS_MODE_CHASE;

	if ( m_hObserverTarget == NULL )
	{
		// find a new observer target
		CheckObserverSettings();
	}

	if ( !m_bAbortFreezeCam )
	{
		FindInitialObserverTarget();
	}

	// If we haven't yet set a valid observer mode, such as when
	// the player aborts the freezecam and sets a mode "by hand"
	// force the initial mode to last mode
	if ( m_iObserverMode <= OBS_MODE_FREEZECAM )
	{
		m_iObserverMode = m_iObserverLastMode;
	}

	// If we're in fixed mode, but we found an observer target, move to non fixed.
	if ( m_hObserverTarget.Get() != NULL && m_iObserverMode == OBS_MODE_FIXED )
	{
		m_iObserverMode.Set( OBS_MODE_IN_EYE );
	}

	StartObserverMode( m_iObserverMode );

	if ( GetTeamNumber() != TEAM_SPECTATOR )
	{
		HandleFadeToBlack();
	}
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::SetObserverMode( int mode )
{
	if ( mode < OBS_MODE_NONE || mode >= NUM_OBSERVER_MODES )
		return false;

	// Skip over OBS_MODE_ROAMING for dead players
	if ( GetTeamNumber() > TEAM_SPECTATOR )
	{
		if ( IsDead() && ( mode > OBS_MODE_FIXED ) && mp_fadetoblack.GetBool() )
		{
			mode = OBS_MODE_CHASE;
		}
		else if ( mode == OBS_MODE_ROAMING )
		{
			mode = OBS_MODE_IN_EYE;
		}
	}

	if ( m_iObserverMode > OBS_MODE_DEATHCAM )
	{
		// remember mode if we were really spectating before
		m_iObserverLastMode = m_iObserverMode;
	}

	m_iObserverMode = mode;

	switch ( m_iObserverMode )
	{
	case OBS_MODE_NONE:
	case OBS_MODE_FIXED:
	case OBS_MODE_DEATHCAM:
		SetFOV( this, m_bHoldingUse ? 100 : 0 );	// Reset FOV
		SetViewOffset( vec3_origin );
		SetMoveType( MOVETYPE_NONE );
		break;

	case OBS_MODE_CHASE:
	case OBS_MODE_IN_EYE:
		// udpate FOV and viewmodels
		SetObserverTarget( m_hObserverTarget );
		SetMoveType( MOVETYPE_OBSERVER );
		break;

	case OBS_MODE_ROAMING:
		SetFOV( this, m_bHoldingUse ? 100 : 0 );	// Reset FOV
		SetObserverTarget( m_hObserverTarget );
		SetViewOffset( vec3_origin );
		SetMoveType( MOVETYPE_OBSERVER );
		break;

	case OBS_MODE_FREEZECAM:
		SetFOV( this, m_bHoldingUse ? 100 : 0 );	// Reset FOV
		SetObserverTarget( m_hObserverTarget );
		SetViewOffset( vec3_origin );
		SetMoveType( MOVETYPE_OBSERVER );
		break;
	}

	CheckObserverSettings();

	return true;
}

//-----------------------------------------------------------------------------
void PhysObjectSleep( IPhysicsObject *pObject )
{
	if ( pObject )
		pObject->Sleep();
}

void PhysObjectWake( IPhysicsObject *pObject )
{
	if ( pObject )
		pObject->Wake();
}

//-----------------------------------------------------------------------------
CBlackMesaPlayerStateInfo * CBlackMesaPlayer::StateLookupInfo( int nState )
{
	// This table MUST match the BlackMesaPlayerState enum
	static CBlackMesaPlayerStateInfo playerStateInfos[] =
	{
		{ STATE_ACTIVE,		"PLAYER_STATE_ACTIVE",		&CBlackMesaPlayer::StateEnter_ACTIVE,	NULL,	&CBlackMesaPlayer::StateThink_ACTIVE },
		{ STATE_INTRO,		"PLAYER_STATE_INTRO",		&CBlackMesaPlayer::StateEnter_INTRO,	NULL,	&CBlackMesaPlayer::StateThink_INTRO },
		{ STATE_OBSERVER,	"PLAYER_STATE_OBSERVER",	&CBlackMesaPlayer::StateEnter_OBSERVER,	NULL,	&CBlackMesaPlayer::StateThink_OBSERVER },
		{ STATE_DYING,		"PLAYER_STATE_DYING",		&CBlackMesaPlayer::StateEnter_DYING,	NULL,	&CBlackMesaPlayer::StateThink_DYING },
		{ STATE_CONNECTING,	"PLAYER_STATE_CONNECTING",	NULL,									NULL,	NULL },
	};

	for ( int iState = 0; iState < ARRAYSIZE( playerStateInfos ); ++iState )
	{
		if ( playerStateInfos[iState].m_nPlayerState == nState )
			return &playerStateInfos[iState];
	}

	return NULL;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::StateEnter( int nState )
{
	if ( !g_pGameRules->IsMultiplayer() )
	{
		m_nPlayerState = STATE_ACTIVE;
		m_pCurStateInfo = NULL;
		return;
	}

	m_nPlayerState = nState;
	m_pCurStateInfo = StateLookupInfo( nState );

	if ( player_state_transitions.GetInt() == -1 || player_state_transitions.GetInt() == entindex() )
	{
		if ( m_pCurStateInfo )
			Msg( "ShowStateTransitions: entering '%s'\n", m_pCurStateInfo->m_pStateName );
		else
			Msg( "ShowStateTransitions: entering #%d\n", nState );
	}

	// Initialize the new state.
	if ( m_pCurStateInfo && m_pCurStateInfo->pfnEnterState )
	{
		(this->*m_pCurStateInfo->pfnEnterState)();
	}
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::ForceRespawn(  )
{
	RemoveAllItems( true );
	SetGroundEntity( NULL );

	m_nButtons = 0;

	StateTransition( STATE_ACTIVE );
	Spawn();
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::StateLeave(  )
{
	if ( m_pCurStateInfo && m_pCurStateInfo->pfnLeaveState )
	{
		(this->*m_pCurStateInfo->pfnLeaveState)();
	}
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::StateTransition( int nState )
{
	if ( !g_pGameRules || !g_pGameRules->IsMultiplayer() )
	{
		m_nPlayerState = STATE_ACTIVE;
		m_pCurStateInfo = NULL;
		return;
	}

	StateLeave();
	StateEnter( nState );
}

//-----------------------------------------------------------------------------
// Purpose: Move the player to observer mode once the dying process is over
//-----------------------------------------------------------------------------
extern ConVar spec_freeze_time;
extern ConVar spec_freeze_traveltime;

#define BMS_DEATH_ANIMATION_TIME 2.0f

void CBlackMesaPlayer::StateThink_DYING(  )
{
	// If we have a ragdoll, it's time to go to deathcam
	if ( !m_bAbortFreezeCam && m_hRagdoll &&
		( m_lifeState == LIFE_DYING || m_lifeState == LIFE_DEAD ) &&
		GetObserverMode() != OBS_MODE_FREEZECAM && GetObserverMode() != OBS_MODE_DEATHCAM )
	{
		StartObserverMode( OBS_MODE_DEATHCAM );	// go to observer mode
	}

	float flFreezeTravelTime = spec_freeze_traveltime.GetFloat();
	float flFreezeTime = spec_freeze_time.GetFloat();
	float flFreezeEnd = ( flFreezeTravelTime + flFreezeTime ) + ( m_flDeathTime + BMS_DEATH_ANIMATION_TIME );

	if ( !m_bPlayedFreezeCamSound && GetObserverTarget() && GetObserverTarget() != this )
	{
		// Start the sound so that it ends at the freezecam lock on time
		float flFreezeSoundTime = m_flDeathTime + BMS_DEATH_ANIMATION_TIME + spec_freeze_traveltime.GetFloat() - 0.3f;
		if ( gpGlobals->curtime >= flFreezeSoundTime )
		{
			m_bPlayedFreezeCamSound = true;
		}
	}

	if ( gpGlobals->curtime >= ( m_flDeathTime + BMS_DEATH_ANIMATION_TIME ) )	// allow x seconds death animation / death cam
	{
		if ( GetObserverTarget() && GetObserverTarget() != this )
		{
			if ( !m_bAbortFreezeCam && gpGlobals->curtime < flFreezeEnd )
			{
				if ( GetObserverMode() != OBS_MODE_FREEZECAM )
				{
					StartObserverMode( OBS_MODE_FREEZECAM );
					PhysObjectSleep( VPhysicsGetObject() );
				}
				return;
			}
		}

		if ( GetObserverMode() == OBS_MODE_FREEZECAM )
		{
			// If we're in freezecam, and we want out, abort.  (only if server is not using mp_fadetoblack)
			if ( m_bAbortFreezeCam && !mp_fadetoblack.GetBool() )
			{
				if ( m_hObserverTarget == NULL )
				{
					// find a new observer target
					CheckObserverSettings();
				}

				FindInitialObserverTarget();
				SetObserverMode( OBS_MODE_CHASE );
			}
		}

		// Don't allow anyone to respawn until freeze time is over, even if they're not
		// in freezecam. This prevents players skipping freezecam to spawn faster.
		if ( gpGlobals->curtime >= flFreezeEnd )
		{
			if ( GetTeamNumber() != TEAM_SPECTATOR )
			{
				TryToPutPlayerInGame();
			}
			else
			{
				m_lifeState = LIFE_RESPAWNABLE;

				StopAnimation();

				if ( GetMoveType() != MOVETYPE_NONE && ( GetFlags() & FL_ONGROUND ) )
					SetMoveType( MOVETYPE_NONE );

				StateTransition( STATE_OBSERVER );
			}
		}
	}
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::AttemptToExitFreezeCam(  )
{
	float flFreezeTravelTime = m_flDeathTime + BMS_DEATH_ANIMATION_TIME + spec_freeze_traveltime.GetFloat() + 0.5f;
	if ( gpGlobals->curtime < flFreezeTravelTime )
		return;

	m_bAbortFreezeCam = true;
}

//-----------------------------------------------------------------------------
Activity CBlackMesaPlayer::GetFlinchActivity(  )
{
	switch ( LastHitGroup() )
	{
	case HITGROUP_HEAD:
		return ACT_GESTURE_FLINCH_HEAD;
	case HITGROUP_CHEST:
		return ACT_GESTURE_FLINCH_CHEST;
	case HITGROUP_STOMACH:
		return ACT_GESTURE_FLINCH_STOMACH;
	case HITGROUP_LEFTARM:
		return ACT_GESTURE_FLINCH_LEFTARM;
	case HITGROUP_RIGHTARM:
		return ACT_GESTURE_FLINCH_RIGHTARM;
	case HITGROUP_LEFTLEG:
		return ACT_GESTURE_FLINCH_LEFTLEG;
	case HITGROUP_RIGHTLEG:
		return ACT_GESTURE_FLINCH_RIGHTLEG;
	default:
		return ACT_GESTURE_FLINCH_CHEST;
	}
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::CanBeAutoBalanced(  ) const
{
	return true;
}

//-----------------------------------------------------------------------------
// Nothing calls this or OnAutoBalance, so teams are never balanced automatically
void CBlackMesaPlayer::UpdateAutoBalanceScore(  )
{
	// Players who have been connected the longest get the lowest score
	m_iAutoBalanceScore = -(int)( gpGlobals->curtime - m_flConnectTime );

	// Don't autobalance the same player twice in a short period of time
	if ( m_flLastAutoBalanceTime > 0.0f && gpGlobals->curtime - m_flLastAutoBalanceTime < 300.0f )
	{
		m_iAutoBalanceScore -= 10000;
	}
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::OnAutoBalance(  )
{
	m_flLastAutoBalanceTime = gpGlobals->curtime;
}

//-----------------------------------------------------------------------------
// Allies such as guards and scientists can never hurt the player
bool CBlackMesaPlayer::PassesDamageFilter( const CTakeDamageInfo &info )
{
	CBaseEntity *pAttacker = info.GetAttacker();
	if ( pAttacker && pAttacker->MyNPCPointer() && pAttacker->MyNPCPointer()->IsPlayerAlly() )
	{
		return false;
	}

	return BaseClass::PassesDamageFilter( info );
}

//-----------------------------------------------------------------------------
// Allies within 600 units, and 144 units up or down, learn who hurt the player
void CBlackMesaPlayer::NotifyFriendsOfDamage( CBaseEntity *pAttackerEntity )
{
	CAI_BaseNPC *pAttacker = pAttackerEntity->MyNPCPointer();
	if ( pAttacker )
	{
		const Vector &origin = GetAbsOrigin();
		for ( int i = 0; i < g_AI_Manager.NumAIs(); i++ )
		{
			const float NEAR_Z = 12*12;
			const float NEAR_XY_SQ = Square( 50*12 );
			CAI_BaseNPC *pNpc = g_AI_Manager.AccessAIs()[i];
			if ( pNpc->IsPlayerAlly() )
			{
				const Vector &originNpc = pNpc->GetAbsOrigin();
				if ( fabsf( originNpc.z - origin.z ) < NEAR_Z )
				{
					if ( ( originNpc.AsVector2D() - origin.AsVector2D() ).LengthSqr() < NEAR_XY_SQ )
					{
						pNpc->OnFriendDamaged( this, pAttacker );
					}
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Lets one missed NPC shot hit a prop near the player instead, every 3 to 5 seconds
bool CBlackMesaPlayer::ShouldShootMissTarget( CBaseCombatCharacter *pAttacker )
{
	if ( gpGlobals->curtime > m_flTargetFindTime )
	{
		// Put this off into the future again.
		m_flTargetFindTime = gpGlobals->curtime + random->RandomFloat( 3, 5 );
		return true;
	}

	return false;
}

//-----------------------------------------------------------------------------
// Domination: 5 kills on the same player without being killed by them
bool CBlackMesaPlayer::IsDominating( CBlackMesaPlayer *pPlayer )
{
	if ( g_pGameRules && !g_pGameRules->IsMultiplayer() )
		return false;

	if ( pPlayer->entindex() == entindex() )
		return false;

	return m_iKillsAgainstPlayer[pPlayer->entindex()] >= bm_domination_streak.GetInt();
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::ClearAllDominations(  )
{
	for ( int i = 0; i < MAX_PLAYERS+1; i++ )
	{
		m_bPlayerDominated.GetForModify( i ) = false;
		m_bPlayerDominatingMe.GetForModify( i ) = false;
		m_iKillsAgainstPlayer[i] = 0;
		m_iDeathsByPlayer[i] = 0;
	}
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::RemoveDominationIndex( CBlackMesaPlayer *pPlayer )
{
	if ( g_pGameRules && !g_pGameRules->IsMultiplayer() )
		return;

	if ( pPlayer->entindex() == entindex() )
		return;

	int iPlayerIndex = pPlayer->entindex();
	m_iDeathsByPlayer[iPlayerIndex] = 0;
	m_iKillsAgainstPlayer[iPlayerIndex] = 0;
	m_bPlayerDominated.GetForModify( iPlayerIndex ) = false;
	m_bPlayerDominatingMe.GetForModify( iPlayerIndex ) = false;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::UpdateDomination( CBaseEntity *pVictim )
{
	if ( g_pGameRules && !g_pGameRules->IsMultiplayer() )
		return;

	if ( pVictim && pVictim->IsPlayer() && pVictim->entindex() != entindex() )
	{
		if ( gpGlobals->teamplay && pVictim->GetTeamNumber() == GetTeamNumber() )
			return;

		m_iDeathsByPlayer[pVictim->entindex()] = 0;
		m_iKillsAgainstPlayer[pVictim->entindex()]++;

		if ( m_iKillsAgainstPlayer[pVictim->entindex()] >= bm_domination_streak.GetInt() )
		{
			m_bPlayerDominated.GetForModify( pVictim->entindex() ) = true;

			IGameEvent *event = gameeventmanager->CreateEvent( "player_dominated" );
			if ( event )
			{
#ifdef _MSC_VER
				event->SetInt( "attacker", static_cast< IPlayerInfo * >( &m_PlayerInfo )->GetUserID() );
				event->SetInt( "dominated", static_cast< IPlayerInfo * >( &static_cast< CBlackMesaPlayer* >( pVictim )->m_PlayerInfo )->GetUserID() );
#else
				event->SetInt( "attacker", GetPlayerInfo()->GetUserID() );
				event->SetInt( "dominated", static_cast< CBlackMesaPlayer* >( pVictim )->GetPlayerInfo()->GetUserID() );
#endif
				gameeventmanager->FireEvent( event );
			}
		}

		m_bPlayerDominatingMe.GetForModify( pVictim->entindex() ) = false;
	}
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::ResetDomination( CBaseEntity *pKiller )
{
	if ( g_pGameRules && !g_pGameRules->IsMultiplayer() )
		return;

	if ( pKiller && pKiller->IsPlayer() && pKiller->entindex() != entindex() )
	{
		if ( gpGlobals->teamplay && pKiller->GetTeamNumber() == GetTeamNumber() )
			return;

		CBlackMesaPlayer *pKillerPlayer = static_cast< CBlackMesaPlayer* >( pKiller );
		if ( IsDominating( pKillerPlayer ) )
		{
			m_bPlayerDominated.GetForModify( pKiller->entindex() ) = false;

			IGameEvent *event = gameeventmanager->CreateEvent( "player_revenge" );
			if ( event )
			{
#ifdef _MSC_VER
				event->SetInt( "attacker", static_cast< IPlayerInfo * >( &pKillerPlayer->m_PlayerInfo )->GetUserID() );
				event->SetInt( "victim", static_cast< IPlayerInfo * >( &m_PlayerInfo )->GetUserID() );
#else
				event->SetInt( "attacker", pKillerPlayer->GetPlayerInfo()->GetUserID() );
				event->SetInt( "victim", GetPlayerInfo()->GetUserID() );
#endif
				gameeventmanager->FireEvent( event );
			}
		}

		m_iDeathsByPlayer[pKiller->entindex()]++;
		m_iKillsAgainstPlayer[pKiller->entindex()] = 0;

		if ( m_iDeathsByPlayer[pKiller->entindex()] >= bm_domination_streak.GetInt() )
		{
			m_bPlayerDominatingMe.GetForModify( pKiller->entindex() ) = true;
		}
	}
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::RemoveTripmine( CBaseEntity *pTripmine )
{
	m_hTripmines.FindAndRemove( pTripmine );
}

//-----------------------------------------------------------------------------
// Removes the mines this player placed. Happens when they change team.
void CBlackMesaPlayer::RemoveAllTripmines(  )
{
	for ( int i = 0; i < m_hTripmines.Count(); i++ )
	{
		UTIL_Remove( m_hTripmines[i] );
	}

	m_hTripmines.RemoveAll();
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::NotifyScriptsOfDeath(  )
{
	for ( CBaseEntity *pScript = gEntList.FindEntityByClassname( NULL, "scripted_sequence" ); pScript; pScript = gEntList.FindEntityByClassname( pScript, "scripted_sequence" ) )
	{
		variant_t emptyVariant;
		pScript->AcceptInput( "ScriptPlayerDeath", NULL, NULL, emptyVariant, 0 );
	}

	for ( CBaseEntity *pScene = gEntList.FindEntityByClassname( NULL, "logic_choreographed_scene" ); pScene; pScene = gEntList.FindEntityByClassname( pScene, "logic_choreographed_scene" ) )
	{
		variant_t emptyVariant;
		pScene->AcceptInput( "ScriptPlayerDeath", NULL, NULL, emptyVariant, 0 );
	}
}

//-----------------------------------------------------------------------------
extern ConVar autoaim_max_dist;

// Nothing in Black Mesa calls this
bool CBlackMesaPlayer::ShouldKeepLockedAutoaimTarget( EHANDLE hLockedTarget )
{
	Vector vecLooking;
	Vector vecToTarget;

	vecToTarget = hLockedTarget->WorldSpaceCenter() - EyePosition();
	float flDist = vecToTarget.Length2D();
	VectorNormalize( vecToTarget );

	if ( flDist > autoaim_max_dist.GetFloat() )
		return false;

	float flDot;

	vecLooking = EyeDirection3D();
	flDot = DotProduct( vecLooking, vecToTarget );

	if ( flDot < autoaim_unlock_target.GetFloat() )
		return false;

	return true;
}

//-----------------------------------------------------------------------------
// In item_ammo_box.cpp: 30 seconds
extern ConVar item_ammo_box_lifetime;

// Drops an item_ammo_box. Its contents are passed as keyvalues: ammo ID = amount, and weapon class = 1.
void CBlackMesaPlayer::DropAmmoBox( const CUtlVector< SDroppedAmmo > &ammo )
{
	if ( ammo.Count() == 0 || !g_pGameRules->IsMultiplayer() || item_ammo_box_lifetime.GetFloat() <= 0.0f )
		return;

	Vector vecOrigin = GetAbsOrigin() + Vector( 0, 0, 48 );
	CBaseEntity *pAmmoBox = CBaseEntity::CreateNoSpawn( ItemIDToClassname( 27 ), vecOrigin, GetAbsAngles() );
	if ( pAmmoBox )
	{
		pAmmoBox->AddSpawnFlags( SF_NORESPAWN );

		for ( int i = 0; i < ammo.Count(); i++ )
		{
			char szAmmoType[32];
			char szAmount[6];
			V_snprintf( szAmmoType, sizeof( szAmmoType ), "%i", ammo[i].m_iAmmoType );
			V_snprintf( szAmount, sizeof( szAmount ), "%i", ammo[i].m_iAmount );
			pAmmoBox->KeyValue( szAmmoType, szAmount );
		}

		if ( GetActiveBlackMesaWeapon() )
		{
			pAmmoBox->KeyValue( GetActiveBlackMesaWeapon()->GetClassname(), "1" );
		}

		pAmmoBox->Spawn();

		Vector vecVelocity;
		GetVelocity( &vecVelocity, NULL );
		pAmmoBox->SetAbsVelocity( vecVelocity );
		pAmmoBox->SetMoveType( MOVETYPE_FLYGRAVITY, MOVECOLLIDE_FLY_BOUNCE );

		g_EventQueue.AddEvent( pAmmoBox, "Kill", item_ammo_box_lifetime.GetFloat(), this, this );
	}
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::RemoveAllWeapons(  )
{
	BaseClass::RemoveAllWeapons();

	CBaseViewModel *pViewModel = GetViewModel( 0 );
	if ( pViewModel )
	{
		pViewModel->AddEffects( EF_NODRAW );
	}
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::Weapon_CanSwitchTo( CBaseCombatWeapon *pWeapon )
{
	IServerVehicle *pVehicle = GetVehicle();
	if ( pVehicle && !UsingStandardWeaponsInVehicle() )
		return false;

	if ( !pWeapon->HasAnyAmmo() && !GetAmmoCount( pWeapon->m_iPrimaryAmmoType ) )
		return false;

	if ( !pWeapon->CanDeploy() )
		return false;

	// No weapon switching while carrying something
	if ( GetHeldObject() )
		return false;

	if ( GetActiveWeapon() )
	{
		if ( !GetActiveWeapon()->CanHolster() )
			return false;
	}

	return true;
}

//-----------------------------------------------------------------------------
extern bool UTIL_ItemCanBeTouchedByPlayer( CBaseEntity *pItem, CBasePlayer *pPlayer );

// The player touched a weapon. Returns true if it, or only its ammo, was taken.
bool CBlackMesaPlayer::BumpWeapon( CBaseCombatWeapon *pWeapon )
{
	CBaseCombatCharacter *pOwner = pWeapon->GetOwner();

	// Can I have this weapon type?
	if ( !IsAllowedToPickupWeapons() )
		return false;

	if ( pOwner || !Weapon_CanUse( pWeapon ) || !g_pGameRules->CanHavePlayerItem( this, pWeapon ) )
	{
		if ( gEvilImpulse101 )
		{
			UTIL_Remove( pWeapon );
		}
		return false;
	}

	// Don't let the player touch the item unless unobstructed
	if ( !UTIL_ItemCanBeTouchedByPlayer( pWeapon, this ) )
		return false;

	// ----------------------------------------
	// If I already have it just take the ammo
	// ----------------------------------------
	if ( Weapon_OwnsThisType( pWeapon->GetClassname(), pWeapon->GetSubType() ) )
	{
		if ( Weapon_EquipAmmoOnly( pWeapon ) )
		{
			pWeapon->CheckRespawn();
			UTIL_Remove( pWeapon );
			return true;
		}

		return false;
	}

	// -------------------------
	// Otherwise take the weapon
	// -------------------------
	pWeapon->CheckRespawn();

	// Spawnflag 8: skip the first-time pickup animation
	if ( pWeapon->HasSpawnFlags( 1 << 3 ) )
	{
#ifdef _MSC_VER
		PlayerPersistentData_t &persistentData = m_persistentData;
		persistentData.NetworkStateChanged();
		unsigned int iWeaponID = static_cast< CBlackMesaBaseWeapon * >( pWeapon )->GetWeaponID();
		if ( iWeaponID <= WEAPON_MAX - 1 )
#else
		unsigned int iWeaponID = static_cast< CBlackMesaBaseWeapon * >( pWeapon )->GetWeaponID();
		PlayerPersistentData_t &persistentData = m_persistentData;
		persistentData.NetworkStateChanged();
		if ( iWeaponID < WEAPON_MAX )
#endif
		{
			persistentData.m_bPlayedWeaponPickup[iWeaponID] = true;
		}
	}

	Weapon_Equip( pWeapon );
	return true;
}

//-----------------------------------------------------------------------------
WeaponProficiency_t CBlackMesaPlayer::CalcWeaponProficiency( CBaseCombatWeapon *pWeapon )
{
	return WEAPON_PROFICIENCY_PERFECT;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::PlayUseDenySound(  )
{
	m_bPlayUseDenySound = true;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::ClearPlayUseDenySound(  )
{
	m_bPlayUseDenySound = false;
}

//-----------------------------------------------------------------------------
#include "effect_dispatch_data.h"
#include "te_effect_dispatch.h"

void CBlackMesaPlayer::Splash(  )
{
	CEffectData data;
	data.m_fFlags = 0;
	data.m_vOrigin = GetAbsOrigin();
	data.m_vNormal = Vector( 0, 0, 1 );
	data.m_vAngles = QAngle( 0, 0, 0 );

	if ( GetWaterType() & CONTENTS_SLIME )
	{
		data.m_fFlags |= FX_WATER_IN_SLIME;
	}

	float flSpeed = GetAbsVelocity().Length();
	if ( flSpeed < 300 )
	{
		data.m_flScale = random->RandomFloat( 10, 12 );
		DispatchEffect( "waterripple", data );
	}
	else
	{
		data.m_flScale = random->RandomFloat( 6, 8 );
		DispatchEffect( "watersplash", data );
	}
}

//-----------------------------------------------------------------------------
// The player only ever uses the first logic_playerproxy in the map
CLogicPlayerProxy		* CBlackMesaPlayer::GetPlayerProxy(  )
{
	CLogicPlayerProxy *pProxy = dynamic_cast< CLogicPlayerProxy * >( m_hPlayerProxy.Get() );

	if ( pProxy == NULL )
	{
		pProxy = (CLogicPlayerProxy *)gEntList.FindEntityByClassname( NULL, "logic_playerproxy" );

		if ( pProxy == NULL )
			return NULL;

		pProxy->m_hPlayer = this;
		m_hPlayerProxy = pProxy;
	}

	return pProxy;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::FirePlayerProxyOutput( const char *pszOutputName, variant_t variant, CBaseEntity *pActivator, CBaseEntity *pCaller )
{
	if ( GetPlayerProxy() == NULL )
		return;

	GetPlayerProxy()->FireNamedOutput( pszOutputName, variant, pActivator, pCaller );
}

//-----------------------------------------------------------------------------
#define PFLAG_IMMOBILIZED	( 1<<7 )

bool CBlackMesaPlayer::IsFollowingPhysics(  )
{
	return (unsigned int)( m_afPhysicsFlags & ( PFLAG_ONBARNACLE | PFLAG_IMMOBILIZED ) ) > 0;
}

//-----------------------------------------------------------------------------
#define PLAYER_HULL_REDUCTION	0.70

extern bool IntersectRayWithAACylinder( const Ray_t &ray, const Vector &center, float radius, float height, CBaseTrace *pTrace );

// Singleplayer: bullets test a cylinder 0.7 times as wide as the player's hull. Multiplayer: the real hitboxes.
bool CBlackMesaPlayer::TestHitboxes( const Ray_t &ray, unsigned int fContentsMask, trace_t& tr )
{
	if ( g_pGameRules->IsMultiplayer() )
	{
		return BaseClass::TestHitboxes( ray, fContentsMask, tr );
	}
	else
	{
		Vector mins, maxs;

		mins = WorldAlignMins();
		maxs = WorldAlignMaxs();

		if ( IntersectRayWithAACylinder( ray, WorldSpaceCenter(), maxs.x * PLAYER_HULL_REDUCTION, maxs.z - mins.z, &tr ) )
		{
			tr.hitbox = 0;
			CStudioHdr *pStudioHdr = GetModelPtr();
			if ( !pStudioHdr )
				return false;

			mstudiohitboxset_t *set = pStudioHdr->pHitboxSet( m_nHitboxSet );
			if ( !set || !set->numhitboxes )
				return false;

			mstudiobbox_t *pbox = set->pHitbox( tr.hitbox );
			mstudiobone_t *pBone = pStudioHdr->pBone( pbox->bone );
			tr.surface.name = "**studio**";
			tr.surface.flags = SURF_HITBOX;
			tr.surface.surfaceProps = physprops->GetSurfaceIndex( pBone->pszSurfaceProp() );
		}

		return true;
	}
}

//-----------------------------------------------------------------------------
#include "fogvolume.h"
#include "fogcontroller.h"

void CBlackMesaPlayer::UpdateFXVolume(  )
{
	CFogController *pFogController = NULL;

	Vector eyePos;
	CBaseEntity *pViewEntity = GetViewEntity();
	if ( pViewEntity )
	{
		eyePos = pViewEntity->GetAbsOrigin();
	}
	else
	{
		eyePos = EyePosition();
	}

	CFogVolume *pFogVolume = CFogVolume::FindFogVolumeForPosition_AndUpdateCC( eyePos );
	if ( pFogVolume )
	{
		pFogController = pFogVolume->GetFogController();
		if ( !pFogController )
		{
			pFogController = FogSystem()->GetMasterFogController();
		}
	}
	else if ( TheFogVolumes.Count() > 0 )
	{
		// If we're not in a fog volume, clear our fog volume, if the map has any.
		// This will get us back to using the master fog controller.
		pFogController = FogSystem()->GetMasterFogController();
	}

	if ( pFogController && m_Local.m_PlayerFog.m_hCtrl.Get() != pFogController )
	{
		m_Local.m_PlayerFog.m_hCtrl.Set( pFogController );
	}
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::UpdateWeaponPosture(  )
{
	CBlackMesaBaseWeapon *pWeapon = GetActiveBlackMesaWeapon();
	if ( !pWeapon )
		return;

	if ( !g_pGameRules->IsMultiplayer() )
	{
		Vector vecAim = GetAutoaimVector( AUTOAIM_SCALE_DIRECT_ONLY );

		trace_t	tr;
		UTIL_TraceLine( EyePosition(), EyePosition() + sk_player_friendly_check_range.GetFloat() * vecAim, MASK_SHOT, this, COLLISION_GROUP_NONE, &tr );

		CBaseEntity *aimTarget = tr.m_pEnt;

		//If we're over something
		if ( aimTarget && !tr.DidHitWorld() )
		{
			// Friends that are fighting don't lower the weapon
			if ( !aimTarget->IsNPC() || aimTarget->MyNPCPointer()->GetState() != NPC_STATE_COMBAT )
			{
				//See if we hates it
				if ( IRelationType( aimTarget ) == D_LI )
				{
					//We're over a friendly, drop our weapon
					pWeapon->Lower();
					return;
				}
			}
		}
	}

	pWeapon->Ready();
}

//-----------------------------------------------------------------------------
extern bool IsPlayerHoldingItem( CBaseEntity *pEntity );

//-----------------------------------------------------------------------------
// Purpose: Returns the entity (or its parent) that the player can drive like a train
//-----------------------------------------------------------------------------
static FORCEINLINE CBaseEntity *GetTrainControlEntity( CBaseEntity *pEntity )
{
	if ( !pEntity )
		return NULL;

	if ( pEntity->ObjectCaps() & FCAP_DIRECTIONAL_USE )
		return pEntity;

	CBaseEntity *pParent = pEntity->GetParent();
	if ( pParent && ( pParent->ObjectCaps() & FCAP_DIRECTIONAL_USE ) )
		return pParent;

	return NULL;
}

void CBlackMesaPlayer::PreThink(  )
{
	if ( g_fGameOver || IsPlayerLockedInPlace() )
		return;         // intermission or finale

	QAngle vOldAngles = GetLocalAngles();
	QAngle vTempAngles = GetLocalAngles();

	vTempAngles = EyeAngles();

	if ( vTempAngles[PITCH] > 180.0f )
	{
		vTempAngles[PITCH] -= 360.0f;
	}

	SetLocalAngles( vTempAngles );

	if ( Hints() )
	{
		Hints()->Update();
	}

	ItemPreFrame();

	if ( GetFlags() & FL_INWATER )
	{
		WaterMove();
	}

	if ( g_pGameRules && g_pGameRules->FAllowFlashlight() )
		m_Local.m_iHideHUD &= ~HIDEHUD_FLASHLIGHT;
	else
		m_Local.m_iHideHUD |= HIDEHUD_FLASHLIGHT;

	// checks if new client data (for HUD and view control) needs to be sent to the client
	UpdateClientData();

	CheckTimeBasedDamage();

	CheckSuitUpdate();

	CheckSuitZoom();

	if ( GetObserverMode() > OBS_MODE_FREEZECAM )
	{
		CheckObserverSettings();	// do this each frame
	}

	if ( m_lifeState >= LIFE_DYING )
	{
		PlayerDeathThink();

		// track where we are in the nav mesh even when dead
		UpdateLastKnownArea();

		SetLocalAngles( vOldAngles );
		return;
	}

	CheckNPCFlashlightIlluminance();
	SimulateSprint();
	SimulateRecoil();

	if ( m_nButtons & IN_JUMP )
	{
		// If on a ladder, jump off the ladder
		// else Jump
		Jump();
	}

	// If trying to duck, already ducked, or in the process of ducking
	if ( ( m_nButtons & IN_DUCK ) || ( GetFlags() & FL_DUCKING ) || ( m_afPhysicsFlags & PFLAG_DUCKING ) )
		Duck();

	// So the correct flags get sent to client asap.
	//
	if ( m_afPhysicsFlags & PFLAG_DIROVERRIDE )
		AddFlag( FL_ONTRAIN );
	else
		RemoveFlag( FL_ONTRAIN );

	// Train speed control
	if ( m_afPhysicsFlags & PFLAG_DIROVERRIDE )
	{
		CBaseEntity *pTrain = GetGroundEntity();
		float vel;

		if ( pTrain )
		{
			if ( !( pTrain->ObjectCaps() & FCAP_DIRECTIONAL_USE ) )
			{
				pTrain = pTrain->GetParent();
				if ( pTrain && !( pTrain->ObjectCaps() & FCAP_DIRECTIONAL_USE ) )
					pTrain = NULL;
			}
		}

		if ( !pTrain )
		{
			if ( GetActiveWeapon() && ( GetActiveWeapon()->ObjectCaps() & FCAP_DIRECTIONAL_USE ) )
			{
				m_iTrain = TRAIN_ACTIVE | TRAIN_NEW;

				if ( m_nButtons & IN_FORWARD )
				{
					m_iTrain |= TRAIN_FAST;
				}
				else if ( m_nButtons & IN_BACK )
				{
					m_iTrain |= TRAIN_BACK;
				}
				else
				{
					m_iTrain |= TRAIN_NEUTRAL;
				}
				return;
			}
			else
			{
				trace_t trainTrace;
				// Maybe this is on the other side of a level transition
				UTIL_TraceLine( GetAbsOrigin(), GetAbsOrigin() + Vector( 0, 0, -38 ),
					MASK_PLAYERSOLID_BRUSHONLY, this, COLLISION_GROUP_NONE, &trainTrace );

				if ( trainTrace.fraction != 1.0 && trainTrace.m_pEnt )
					pTrain = trainTrace.m_pEnt;

				if ( pTrain )
				{
					if ( !( pTrain->ObjectCaps() & FCAP_DIRECTIONAL_USE ) )
					{
						pTrain = pTrain->GetParent();
						if ( pTrain && !( pTrain->ObjectCaps() & FCAP_DIRECTIONAL_USE ) )
							pTrain = NULL;
					}
				}

				if ( !pTrain || !( pTrain->ObjectCaps() & FCAP_DIRECTIONAL_USE ) || !pTrain->OnControls( this ) )
				{
					m_afPhysicsFlags &= ~PFLAG_DIROVERRIDE;
					m_iTrain = TRAIN_NEW | TRAIN_OFF;
					return;
				}
			}
		}
		else if ( !( GetFlags() & FL_ONGROUND ) || pTrain->HasSpawnFlags( SF_TRACKTRAIN_NOCONTROL ) || ( m_nButtons & ( IN_MOVELEFT | IN_MOVERIGHT ) ) )
		{
			// Turn off the train if you jump, strafe, or the train controls go dead
			m_afPhysicsFlags &= ~PFLAG_DIROVERRIDE;
			m_iTrain = TRAIN_NEW | TRAIN_OFF;
			return;
		}

		SetAbsVelocity( vec3_origin );
		vel = 0;
		if ( m_afButtonPressed & IN_FORWARD )
		{
			vel = 1;
			pTrain->Use( this, this, USE_SET, (float)vel );
		}
		else if ( m_afButtonPressed & IN_BACK )
		{
			vel = -1;
			pTrain->Use( this, this, USE_SET, (float)vel );
		}

		if ( vel )
		{
			m_iTrain = TrainSpeed( pTrain->m_flSpeed, ( (CFuncTrackTrain *)pTrain )->GetMaxSpeed() );
			m_iTrain |= TRAIN_ACTIVE | TRAIN_NEW;
		}
	}
	else if ( m_iTrain & TRAIN_ACTIVE )
	{
		m_iTrain = TRAIN_NEW; // turn off train
	}

	//
	// If we're not on the ground, we're falling. Update our falling velocity.
	//
	if ( !( GetFlags() & FL_ONGROUND ) )
	{
		m_Local.m_flFallVelocity = -GetAbsVelocity().z;
	}

	GetGroundEntity();

	if ( m_afPhysicsFlags & PFLAG_ONBARNACLE )
	{
		SetAbsVelocity( vec3_origin );
	}

	if ( m_afPhysicsFlags & PFLAG_IMMOBILIZED )
	{
		Warning( "Player no longer immobilized?\n" );
		m_afPhysicsFlags &= ~PFLAG_IMMOBILIZED;
	}

	// track where we are in the nav mesh
	UpdateLastKnownArea();

	SetLocalAngles( vOldAngles );

	// Update weapon's ready status
	UpdateWeaponPosture();

#ifdef _MSC_VER
	if ( AutoAimSystem()->IsAutoAimAllowed() && AutoAimSystem()->IsAutoAimEnabled() && AutoAimSystem()->GetAutoAimMode() )
	{
		// Drop the target if the player picked it up
		CBaseEntity *pTarget = m_hAutoAimTarget.Get();
		if ( pTarget && ( IsPlayerHoldingItem( pTarget ) || GetHeldObject() == pTarget ) )
		{
			m_hAutoAimTarget = NULL;
			m_bAutoAimTarget = false;
			m_vecAutoAimPoint.Init();
		}

		if ( reinterpret_cast< CSimpleSimTimer & >( m_flAutoAimLockTime ).Expired() )
		{
			// Call the autoaim code to update the local player data, which allows the client to update.
			autoaim_params_t params;
			params.m_vecAutoAimPoint.Init();
			params.m_vecAutoAimDir.Init();
			params.m_fScale = AutoAimSystem()->GetAutoAimScale();
			params.m_fMaxDist = autoaim_max_dist.GetFloat();
			GetAutoaimVector( params );
			m_hAutoAimTarget.Set( params.m_hAutoAimEntity );
			m_vecAutoAimPoint.GetForModify() = params.m_vecAutoAimPoint;
			m_bAutoAimTarget = ( params.m_bAutoAimAssisting || params.m_bOnTargetNatural );
			reinterpret_cast< CSimpleSimTimer & >( m_flAutoAimLockTime ).Set( 0.1f );
		}
		return;
	}
#else
	if ( AutoAimSystem()->IsAutoAimAllowed() && AutoAimSystem()->IsAutoAimEnabled() )
	{
		if ( !AutoAimSystem()->GetAutoAimMode() )
		{
			m_hAutoAimTarget.Set( NULL );
			return;
		}

		// Drop the target if the player picked it up
		CBaseEntity *pTarget = m_hAutoAimTarget.Get();
		if ( pTarget && ( IsPlayerHoldingItem( pTarget ) || GetHeldObject() == pTarget ) )
		{
			m_hAutoAimTarget.Set( NULL );
			m_bAutoAimTarget = false;
			m_vecAutoAimPoint.GetForModify().Init();
		}

		if ( gpGlobals->curtime - m_flAutoAimLockTime > -0.001 )
		{
			// Call the autoaim code to update the local player data, which allows the client to update.
			autoaim_params_t params;
			params.m_vecAutoAimPoint.Init();
			params.m_vecAutoAimDir.Init();
			params.m_fScale = AutoAimSystem()->GetAutoAimScale();
			params.m_fMaxDist = autoaim_max_dist.GetFloat();
			GetAutoaimVector( params );
			m_hAutoAimTarget.Set( params.m_hAutoAimEntity );
			m_vecAutoAimPoint.GetForModify() = params.m_vecAutoAimPoint;
			m_bAutoAimTarget = ( params.m_bAutoAimAssisting || params.m_bOnTargetNatural );
			m_flAutoAimLockTime = gpGlobals->curtime + 0.1f;
		}
		return;
	}
#endif

	// Make sure there's no residual autoaim target if autoaim is turned off on the fly.
	m_hAutoAimTarget.Set( NULL );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::ApplyCharacterBodyGroupOverrides( int nSkin, const SPlayerModelData *pData )
{
	nSkin = clamp( nSkin, 0, GetModelPtr()->numskinfamilies() - 1 );

	int nBodyGroups = GetNumBodyGroups();
	for ( int i = 0; i < nBodyGroups; i++ )
	{
		SetBodygroup( i, 0 );
	}

	if ( !pData )
		return;

	const CCopyableUtlVector< SBodygroupOverride > &overrides = pData->m_BodygroupOverrides[nSkin];
	for ( int i = 0; i < overrides.Count(); i++ )
	{
		int iBodygroup = FindBodygroupByName( STRING( overrides[i].m_iszBodygroup ) );
		if ( iBodygroup >= 0 )
		{
			SetBodygroup( iBodygroup, overrides[i].m_nValue );
		}
	}

	if ( BlackMesaMPGameRules() )
	{
		const CCopyableUtlVector< SBodygroupOverride > &teamOverrides = BlackMesaMPGameRules()->GetOverrideBodyGroups( STRING( pData->m_iszName ), GetTeamNumber() );
		for ( int i = 0; i < teamOverrides.Count(); i++ )
		{
			int iBodygroup = FindBodygroupByName( STRING( teamOverrides[i].m_iszBodygroup ) );
			if ( iBodygroup >= 0 )
			{
				SetBodygroup( iBodygroup, teamOverrides[i].m_nValue );
			}
		}
	}

	for ( int i = 0; i < pData->m_VMBodygroupOverrides.Count(); i++ )
	{
		CBlackMesaViewModel *pViewModel = GetBlackMesaViewModel( pData->m_VMBodygroupOverrides[i].m_nSkin );
		if ( pViewModel )
		{
			pViewModel->AddBodygroupOverride( pData->m_VMBodygroupOverrides[i].m_iszBodygroup, pData->m_VMBodygroupOverrides[i].m_nValue );
		}
	}
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::SetPlayerModel(  )
{
	const char *pszModel = "models/player.mdl";
	const SPlayerModelData *pData = NULL;
	GetCharacterModelData( m_szCharacterName, &pszModel, &pData );

	SetModel( pszModel );

	m_nSkin = ValidatePlayerSkin( m_nSkin );

	ApplyCharacterBodyGroupOverrides( m_nSkin, pData );

	if ( !g_pGameRules->IsMultiplayer() )
		return;

	color32 colors[3] = { m_CharacterColors[0], m_CharacterColors[1], m_CharacterColors[2] };
	BlackMesaMPGameRules()->GetOverrideColors( GetTeamNumber(), colors );

	if ( Q_strstr( STRING( GetModelName() ), "mp_guard.mdl" ) )
	{
		SetBodygroup( FindBodygroupByName( "chest" ), 1 );
	}
}

//-----------------------------------------------------------------------------
#define NUM_CHARACTER_FLEXES	36

static inline const char *GetCharacterFlexName( int iFlex )
{
	switch ( iFlex )
	{
	default:
#ifdef BMS_WIN32_SERVER
		return "INVALID";
#endif
	case 0:		return "brow_h";
	case 1:		return "cheek_depth";
	case 2:		return "cheek_fat_max";
	case 3:		return "cheek_fat_min";
	case 4:		return "chin_butt";
	case 5:		return "chin_width";
	case 6:		return "chin_height";
	case 7:		return "face_d_min";
	case 8:		return "face_d_max";
	case 9:		return "head_height";
	case 10:	return "head_w_min";
	case 11:	return "head_w_max";
	case 12:	return "neck_size";
	case 13:	return "ears_angle";
	case 14:	return "ears_height";
	case 15:	return "eyes_ang_min";
	case 16:	return "eyes_ang_max";
	case 17:	return "eyes_height";
	case 18:	return "jaw_depth";
	case 19:	return "lowlip_size";
	case 20:	return "uplip_size";
	case 21:	return "mouth_w_min";
	case 22:	return "mouth_w_max";
	case 23:	return "mouth_h_min";
	case 24:	return "mouth_h_max";
	case 25:	return "mouth_depth";
	case 26:	return "nose_w_min";
	case 27:	return "nose_w_max";
	case 28:	return "nose_h_min";
	case 29:	return "nose_h_max";
	case 30:	return "nose_angle";
	case 31:	return "nose_d_max";
	case 32:	return "nost_height";
	case 33:	return "nost_width";
	case 34:	return "nose_tip";
	case 35:	return "hairline_puff";
	}
}

// Reads the player's own settings (cl_ironsight_sticky, fov_desired, cl_charactertype and so on) from their client
void CBlackMesaPlayer::OnClientSettingsChanged(  )
{
	m_bIronSightsSticky = V_atoi( engine->GetClientConVarValue( entindex(), "cl_ironsight_sticky" ) ) != 0;
	m_bIronSightsClassicZoom = V_atoi( engine->GetClientConVarValue( entindex(), "cl_ironsight_classic" ) ) != 0;
	m_flViewRoll = V_atof( engine->GetClientConVarValue( entindex(), "cl_view_roll" ) );
	m_bAutoCrouchJump = V_atoi( engine->GetClientConVarValue( entindex(), "cl_auto_crouch_jump" ) ) != 0;

	if ( g_pGameRules->IsMultiplayer() )
	{
		// Multiplayer always uses the simple zoom instead of iron sights
		m_bIronSightsClassicZoom = true;
	}

	const char *pszName = engine->GetClientConVarValue( entindex(), "name" );
	const char *pszOldName = GetPlayerName();

	// msg everyone if someone changes their name,  and it isn't the first time (changing no name to current name)
	// Note, not using FStrEq so that this is case sensitive
	if ( pszOldName[0] != 0 && Q_strcmp( pszOldName, pszName ) )
	{
		char text[256];
		Q_snprintf( text,sizeof(text), "%s changed name to %s\n", pszOldName, pszName );

		UTIL_ClientPrintAll( HUD_PRINTTALK, text );

		IGameEvent * event = gameeventmanager->CreateEvent( "player_changename" );
		if ( event )
		{
			event->SetInt( "userid", GetUserID() );
			event->SetString( "oldname", pszOldName );
			event->SetString( "newname", pszName );
			gameeventmanager->FireEvent( event );
		}
		
		SetPlayerName( pszName );
	}

	const char *pszFov = engine->GetClientConVarValue( entindex(), "fov_desired" );
	if ( pszFov )
	{
		float flFov = atoi( pszFov );
		SetDefaultFOV( clamp( flFov, 20.0f, 120.0f ) );
	}

	// NVNT see if this user is still or has began using a haptic device
	const char *pszHH = engine->GetClientConVarValue( entindex(), "hap_HasDevice" );
	if ( pszHH )
	{
		int iHH = atoi( pszHH );
		SetHaptics( iHH != 0 );
	}

	if ( g_pGameRules->IsMultiplayer() )
	{
		for ( int i = 0; i < NUM_CHARACTER_FLEXES; i++ )
		{
			m_flCharacterFlexData.Set( i, V_atof( engine->GetClientConVarValue( entindex(), UTIL_VarArgs( "cl_flex_%s", GetCharacterFlexName( i ) ) ) ) );
		}

		SetCharacterSkin( V_atoi( engine->GetClientConVarValue( entindex(), "cl_characterskin" ) ) );

		const char *pszModel = "models/player.mdl";
		const SPlayerModelData *pData = NULL;
		GetCharacterModelData( m_szCharacterName, &pszModel, &pData );
		ApplyCharacterBodyGroupOverrides( m_nSkin, pData );

		SetCharacterType( engine->GetClientConVarValue( entindex(), "cl_charactertype" ) );

		color32 colors[3];

		const char *pszColor = engine->GetClientConVarValue( entindex(), "cl_charactercolor0" );
		if ( !pszColor || !pszColor[0] || sscanf( pszColor, "%hhu %hhu %hhu %hhu", &colors[0].r, &colors[0].g, &colors[0].b, &colors[0].a ) != 4 )
		{
			colors[0].r = m_CharacterColors[0].r;
			colors[0].g = m_CharacterColors[0].g;
			colors[0].b = m_CharacterColors[0].b;
			colors[0].a = m_CharacterColors[0].a;
		}

		pszColor = engine->GetClientConVarValue( entindex(), "cl_charactercolor1" );
		if ( !pszColor || !pszColor[0] || sscanf( pszColor, "%hhu %hhu %hhu %hhu", &colors[1].r, &colors[1].g, &colors[1].b, &colors[1].a ) != 4 )
		{
			colors[1].r = m_CharacterColors[1].r;
			colors[1].g = m_CharacterColors[1].g;
			colors[1].b = m_CharacterColors[1].b;
			colors[1].a = m_CharacterColors[1].a;
		}

		pszColor = engine->GetClientConVarValue( entindex(), "cl_charactercolor2" );
		if ( !pszColor || !pszColor[0] || sscanf( pszColor, "%hhu %hhu %hhu %hhu", &colors[2].r, &colors[2].g, &colors[2].b, &colors[2].a ) != 4 )
		{
			colors[2].r = m_CharacterColors[2].r;
			colors[2].g = m_CharacterColors[2].g;
			colors[2].b = m_CharacterColors[2].b;
			colors[2].a = m_CharacterColors[2].a;
		}

		SetCharacterColors( colors );
	}

	m_bClientSettingsReceived |= true;
}

//-----------------------------------------------------------------------------
int CBlackMesaPlayer::BuildObservableEntityList(  )
{
	m_hObservableEntities.Purge();
	int iCurrentIndex = -1;

	// Add all the players
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBaseEntity *pPlayer = UTIL_PlayerByIndex( i );
		if ( pPlayer )
		{
			m_hObservableEntities.AddToTail( pPlayer );

			if ( m_hObserverTarget.Get() == pPlayer )
			{
				iCurrentIndex = (m_hObservableEntities.Count()-1);
			}
		}
	}

	return iCurrentIndex;
}

//-----------------------------------------------------------------------------
int CBlackMesaPlayer::GetNextObserverSearchStartPoint( bool bReverse )
{
	int iDir = bReverse ? -1 : 1; 
	int startIndex = BuildObservableEntityList();
	int iMax = m_hObservableEntities.Count()-1;

	startIndex += iDir;
	if (startIndex > iMax)
		startIndex = 0;
	else if (startIndex < 0)
		startIndex = iMax;

	return startIndex;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::AddTripmine( CBaseEntity *pTripmine )
{
	m_hTripmines.AddToTail( pTripmine );
}

//-----------------------------------------------------------------------------
// Packs all ammo, including what is in the clips, into one box, and removes the weapons
void CBlackMesaPlayer::CreateAmmoBox(  )
{
	CUtlVector< SDroppedAmmo > ammo;
	ammo.AddMultipleToTail( AMMO_MAX );

	for ( int i = 1; i <= AMMO_MAX - 1; i++ )
	{
		ammo[i].m_iAmount = GetAmmoCount( i );
		ammo[i].m_iAmmoType = i;
	}

	// Add whatever is left in the weapons' clips
	for ( int i = 0; i < MAX_WEAPONS; i++ )
	{
		if ( !m_hMyWeapons[i] )
			continue;

		if ( m_hMyWeapons[i]->UsesPrimaryAmmo() )
		{
			int iAmmoType = m_hMyWeapons[i]->GetPrimaryAmmoType();
			if ( iAmmoType > 0 && iAmmoType < AMMO_MAX && m_hMyWeapons[i]->m_iClip1 > 0 )
			{
				int iMaxCarry = GetAmmoDef()->MaxCarry( iAmmoType );
#ifdef _MSC_VER
				ammo[iAmmoType].m_iAmount = min( ammo[iAmmoType].m_iAmount + m_hMyWeapons[i]->m_iClip1, iMaxCarry );
#else
				ammo[iAmmoType].m_iAmount = Min( ammo[iAmmoType].m_iAmount + m_hMyWeapons[i]->m_iClip1, iMaxCarry );
#endif
			}
		}

		if ( m_hMyWeapons[i]->UsesSecondaryAmmo() )
		{
			int iAmmoType = m_hMyWeapons[i]->GetSecondaryAmmoType();
			if ( iAmmoType > 0 && iAmmoType < AMMO_MAX && m_hMyWeapons[i]->m_iClip2 > 0 )
			{
				int iMaxCarry = GetAmmoDef()->MaxCarry( iAmmoType );
#ifdef _MSC_VER
				ammo[iAmmoType].m_iAmount = min( ammo[iAmmoType].m_iAmount + m_hMyWeapons[i]->m_iClip2, iMaxCarry );
#else
				ammo[iAmmoType].m_iAmount = Min( ammo[iAmmoType].m_iAmount + m_hMyWeapons[i]->m_iClip2, iMaxCarry );
#endif
			}
		}
	}

	DropAmmoBox( ammo );
	RemoveAllWeapons();
}

//-----------------------------------------------------------------------------
#define BMS_COMMAND_MAX_RATE 0.3

// Refuses the same console command again within 0.3 seconds
bool CBlackMesaPlayer::ShouldRunRateLimitedCommand( const CCommand &args )
{
	const char *pcmd = args[0];

	int i = m_RateLimitLastCommandTimes.Find( pcmd );
	if ( i == m_RateLimitLastCommandTimes.InvalidIndex() )
	{
		m_RateLimitLastCommandTimes.Insert( pcmd, gpGlobals->curtime );
		return true;
	}
	else if ( (gpGlobals->curtime - m_RateLimitLastCommandTimes[i]) < BMS_COMMAND_MAX_RATE )
	{
		// Too fast.
		return false;
	}
	else
	{
		m_RateLimitLastCommandTimes[i] = gpGlobals->curtime;
		return true;
	}
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::m_bBlackMesaPlayerNeedsPrecache = true;

void CBlackMesaPlayer::Precache(  )
{
	VPROF_BUDGET( "CBlackMesaPlayer::Precache", VPROF_BUDGETGROUP_PLAYER );

	BaseClass::Precache();

	if ( m_bBlackMesaPlayerNeedsPrecache )
	{
		m_bBlackMesaPlayerNeedsPrecache = false;
	}

	BaseClass::Precache();

	s_BlackMesaPlayerResponseSystem = PrecacheCustomResponseSystem( "scripts/talker_player/response_rules.txt" );

	PrecacheScriptSound( "Player.Slide" );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::InitialSpawn(  )
{
	BaseClass::InitialSpawn();

	if ( g_pGameRules->IsMultiplayer() )
	{
		StateEnter( STATE_INTRO );
	}
	else
	{
		StateEnter( STATE_ACTIVE );
	}

	ResetFragCount();
	ResetDeathCount();
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::Spawn(  )
{
	VPROF_BUDGET( "CBlackMesaPlayer::Spawn", VPROF_BUDGETGROUP_PLAYER );

	MDLCACHE_CRITICAL_SECTION();

	if ( m_hDeathCamera )
	{
		UTIL_Remove( m_hDeathCamera );
	}

	CreateViewModel( 1 );
	GetViewModel( 1 )->SetWeaponModel( "", NULL );

	SetPlayerModel();
	UpdateCollisionBounds();
	SetMoveType( MOVETYPE_WALK );

	BaseClass::Spawn();

	switch ( m_nPlayerState )
	{
	case STATE_INTRO:
		StateEnter_INTRO();
		break;

	case STATE_DYING:
		StateTransition( STATE_ACTIVE );
		break;

	case STATE_ACTIVE:
		if ( g_pGameRules->IsMultiplayer() )
		{
			if ( sv_mp_spawneffect_player.GetBool() )
			{
				EmitSound( "item_spawnplayer.pick" );

				CEffectData data;
				data.m_nEntIndex = entindex();
				data.m_vOrigin = GetAbsOrigin();
				data.m_flScale = 40.0f;
				data.m_fFlags = -99;
				DispatchEffect( "XenPortalFx", data );
			}
		}

		m_RateLimitLastCommandTimes.RemoveAll();

		// No shooting for the first second
		m_flNextAttack = gpGlobals->curtime + 1.0f;

		GiveDefaultItems();
		break;
	}

	// Only flips between 0 and 1. The client sees it change and knows that the player respawned.
	m_iSpawnCounter = !m_iSpawnCounter;
	m_bAllowInstantSpawn = false;

	ClearZoomOwner();

	if ( GetTeamNumber() == TEAM_SPECTATOR && m_bHoldingUse )
	{
		SetFOV( this, 100 );
	}
	else
	{
		SetFOV( this, 0 );
	}

	RemoveAllScenesInvolvingActor( this );
	ClearExpression();

	if ( !IsObserver() )
	{
		float flScale = GetModelScale();
		// Applies the model scale twice, so a scaled player's eyes are at the wrong height
		SetViewOffset( g_pGameRules->GetViewVectors()->m_vView * flScale * flScale );
	}

	if ( g_pGameRules->IsMultiplayer() )
	{
		CollisionProp()->SetSurroundingBoundsType( USE_ROTATION_EXPANDED_SEQUENCE_BOUNDS );
	}
	else
	{
		Vector vecMins = VEC_HULL_MIN;
		Vector vecMaxs = VEC_HULL_MAX;
		CollisionProp()->SetSurroundingBoundsType( USE_SPECIFIED_BOUNDS, &vecMins, &vecMaxs );
	}

	SetSprinting( false );

	m_RespawnTimer.Invalidate();

	if ( GetTeamNumber() != TEAM_SPECTATOR )
	{
		RemoveEffects( EF_NODRAW );
#ifdef _MSC_VER
		CBaseEntity *pRagdoll = m_hRagdoll.Get();
		if ( pRagdoll )
		{
			UTIL_Remove( pRagdoll );
		}
#else
		DestroyRagdoll();
#endif
	}

	if ( g_pGameRules->IsMultiplayer() )
	{
		// Spawn protection
		float flProtectionTime = player_respawn_protection_time.GetFloat();
		m_PainSoundTimer.Start( flProtectionTime );
		SetRenderColorA( clamp( player_respawn_alpha.GetInt(), 0, 255 ) );
		SetRenderMode( kRenderTransColor );
	}
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::Activate(  )
{
	BaseClass::Activate();

	SetSprinting( false );

	// Delay attacks by 1 second after loading a game.
	if ( GetActiveWeapon() )
	{
		float flRemaining = GetActiveWeapon()->m_flNextPrimaryAttack - gpGlobals->curtime;

		if ( flRemaining < 1 )
		{
			GetActiveWeapon()->m_flNextPrimaryAttack = gpGlobals->curtime + 1;
		}

		flRemaining = GetActiveWeapon()->m_flNextSecondaryAttack - gpGlobals->curtime;

		if ( flRemaining < 1 )
		{
			GetActiveWeapon()->m_flNextSecondaryAttack = gpGlobals->curtime + 1;
		}
	}

	GetPlayerProxy();
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::PlayerRunCommand( CUserCmd *ucmd, IMoveHelper *moveHelper )
{
	// Handle FL_FROZEN.
	if ( m_afPhysicsFlags & ( PFLAG_ONBARNACLE | PFLAG_IMMOBILIZED ) )
	{
		ucmd->buttons &= ~IN_USE;
		ucmd->forwardmove = 0;
		ucmd->sidemove = 0;
		ucmd->upmove = 0;
	}

	// Can't use stuff while dead
	if ( IsDead() )
	{
		ucmd->buttons &= ~IN_USE;
	}

	BaseClass::PlayerRunCommand( ucmd, moveHelper );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::RemoveAllItems( bool removeSuit )
{
	BaseClass::RemoveAllItems( removeSuit );

	RemoveLongJump();
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::CheatImpulseCommands( int iImpulse )
{
	if ( !sv_cheats->GetBool() )
		return;

	if ( iImpulse != 101 )
	{
		BaseClass::CheatImpulseCommands( iImpulse );
	}
	else
	{
		GiveAllItems();
	}
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::PostThink(  )
{
	UpdateFXVolume();

	BaseClass::PostThink();

	QAngle angles = GetLocalAngles();
	angles[PITCH] = 0;
	SetLocalAngles( angles );

	// Store the eye angles pitch so the client can compute its animation state correctly.
	const QAngle &eyeAngles = EyeAngles();
	m_angEyeAngles.SetX( eyeAngles.x );
	m_angEyeAngles.SetY( eyeAngles.y );
	m_angEyeAngles.SetZ( eyeAngles.z );

	m_PlayerAnimState->Update( m_angEyeAngles[YAW], m_angEyeAngles[PITCH] );

	if ( !g_fGameOver && !IsPlayerLockedInPlace() && IsAlive() )
	{
		HandleAdmireGlovesAnimation();
	}

	if ( player_debug_hulls.GetBool() )
	{
	}
}

//-----------------------------------------------------------------------------
int CBlackMesaPlayer::OnTakeDamage_Alive( const CTakeDamageInfo &info )
{
	if ( info.GetDamageType() & DMG_DROWN )
	{
		if ( m_idrowndmg == m_idrownrestored )
		{
			EmitSound( GetDrownStartSound() );
		}
		else
		{
			EmitSound( GetDrownContinueSound() );
		}
	}

	if ( info.GetDamageType() & DMG_BURN )
	{
		EmitSound( GetBurnPainSound() );
	}

	if ( info.GetDamageType() & DMG_SLASH )
		if ( m_afPhysicsFlags & PFLAG_USING )
			SuspendUse( 0.5f );
#line 4215

	// Let the client know about damage
	CSingleUserRecipientFilter user( this );
	user.MakeReliable();
	UserMessageBegin( user, "TakeDamage" );
		WRITE_LONG( info.GetDamageType() );
		WRITE_SHORT( info.GetInflictor() ? info.GetInflictor()->entindex() : entindex() );
		WRITE_VEC3COORD( info.GetInflictor() ? info.GetInflictor()->GetAbsOrigin() : GetLocalOrigin() );
	MessageEnd();

	PainSound( info );

	// Drop the current expression when the player gets hurt badly
	int nLowHealth = GetMaxHealth() * 0.25;
	if ( m_iHealth <= nLowHealth && m_iHealthBeforeDamage > nLowHealth )
	{
		ClearExpression();
	}

	return BaseClass::OnTakeDamage_Alive( info );
}

//-----------------------------------------------------------------------------
#include "bms_basedetenator.h"
#include "weapon_frag.h"

// A frag grenade with its pin pulled is dropped live. In multiplayer the ammo is dropped as an item_ammo_box,
// unless a game_mp_gamerules entity turned that off.
void CBlackMesaPlayer::Event_Killed( const CTakeDamageInfo &info )
{
	CBaseCombatWeapon *pWeapon = GetActiveWeapon();
	if ( pWeapon )
	{
		Activity nActivity = pWeapon->GetSequenceActivity( pWeapon->GetSequence() );
		if ( pWeapon->GetWeaponID() == WEAPON_FRAG && ( nActivity == ACT_VM_PULLBACK_HIGH || nActivity == ACT_VM_PULLBACK_LOW ) )
		{
			CWeapon_Frag *pFrag = dynamic_cast< CWeapon_Frag * >( pWeapon );
			if ( pFrag )
			{
				pFrag->DropLiveGrenade( this );
			}
		}
	}

	m_bHoldingUse = false;

	Speak( "TLK_PLAYER_DEATH" );

	BaseClass::Event_Killed( info );

	if ( g_pGameRules->IsMultiplayer() )
	{
		if ( BlackMesaMPGameRules()->ShouldCanistersDropOnDeath() )
		{
			CreateAmmoBox();
		}
	}
	else
	{
		RemoveAllItems( true );
	}

	StateTransition( STATE_DYING );

	CBaseEntity *pKiller = NULL;
	if ( info.GetAttacker() && info.GetAttacker()->IsPlayer() )
	{
		pKiller = ToBlackMesaPlayer( info.GetAttacker() );
	}

	ResetDomination( info.GetAttacker() );

	ClearZoomOwner();

	int nDeathFlags = 0;
	if ( ShouldPlayerGib( info ) )
	{
		nDeathFlags = 1;
	}

	if ( pKiller )
	{
		m_hObserverTarget = pKiller;
		SetFOV( this, 0 );
	}
	else
	{
		m_hObserverTarget = NULL;
	}

	DeathCamEntity();

	RemoveLongJump();

	if ( g_pGameRules->ShouldCreateRagdoll( this ) )
	{
		CreateRagdollEntity( nDeathFlags );
	}

	SetHealth( 0 );

	variant_t variant;
#ifdef _MSC_VER
	if ( GetPlayerProxy() )
	{
		GetPlayerProxy()->FireNamedOutput( "PlayerDied", variant, this, this );
	}
#else
	CBaseEntity *pProxy = GetPlayerProxy();
	if ( pProxy )
	{
		pProxy->FireNamedOutput( "PlayerDied", variant, this, this );
	}
#endif

	NotifyScriptsOfDeath();
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::DeathSound( const CTakeDamageInfo &info )
{
	BaseClass::DeathSound( info );
}

//-----------------------------------------------------------------------------
extern ConVar sv_always_run;

void CBlackMesaPlayer::EquipSuit( bool bPlayEffects )
{
	MDLCACHE_CRITICAL_SECTION();

	BaseClass::EquipSuit();

	if ( bPlayEffects == true )
	{
		if ( g_pGameRules && !g_pGameRules->IsMultiplayer() )
			StartAdmireGlovesAnimation();
	}

	OnAutoRunChanged( sv_always_run.GetBool() );
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::ClientCommand( const CCommand &args )
{
	if ( FStrEq( args[0], "jointeam" ) ) 
	{
		if ( args.ArgC() < 2 )
		{
			Warning( "Player sent bad jointeam syntax\n" );
			return true;
		}

		int iTeam = atoi( args[1] );
		CmdJoinTeam( iTeam );
		return true;
	}
	else if ( FStrEq( args[0], "playbootupsound" ) || FStrEq( args[0], "playLongJumpbootupsound" ) )
	{
		UTIL_EmitSoundSuit( edict(), "!HEV_LOGON" );
		return true;
	}

	return BaseClass::ClientCommand( args );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::PlayerDeathThink(  )
{
	if ( !g_pGameRules || !g_pGameRules->IsMultiplayer() )
	{
		BaseClass::PlayerDeathThink();
	}
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::IsValidObserverTarget( CBaseEntity * target )
{
	if ( target == this )
		return false;

	if ( target && !target->IsPlayer() )
	{
		if ( GetTeamNumber() == TEAM_SPECTATOR )
			return true;

		switch ( mp_forcecamera.GetInt() )	
		{
		case OBS_ALLOW_ALL	:	break;
		case OBS_ALLOW_TEAM :	if ( target->GetTeamNumber() != TEAM_UNASSIGNED && GetTeamNumber() != target->GetTeamNumber() )
									return false;
								break;
		case OBS_ALLOW_NONE :	return false;
		}

		return true;
	}

	return BaseClass::IsValidObserverTarget( target );
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::SetObserverTarget( CBaseEntity * target )
{
	ClearZoomOwner();
	SetFOV( this, m_bHoldingUse ? 100 : 0 );

	return BaseClass::SetObserverTarget( target );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::ValidateCurrentObserverTarget(  )
{
	// If our current target is a dead player who's gone to spectator mode,
	// just hang here until the death animation is done, then look for someone else
	if ( m_hObserverTarget && m_hObserverTarget->IsPlayer() )
	{
		CBlackMesaPlayer *player = ToBlackMesaPlayer( m_hObserverTarget );
		if ( player->m_lifeState == LIFE_DEAD || player->m_lifeState == LIFE_DYING )
		{
			if ( ( player->GetDeathTime() + BMS_DEATH_ANIMATION_TIME ) < gpGlobals->curtime )
			{
				FindInitialObserverTarget();
			}

			return;
		}
	}

	if ( m_hObserverTarget && !m_hObserverTarget->IsPlayer() && m_iObserverMode == OBS_MODE_IN_EYE )
	{
		ForceObserverMode( OBS_MODE_CHASE );
	}

	BaseClass::ValidateCurrentObserverTarget();
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::CheckObserverSettings(  )
{
	BaseClass::CheckObserverSettings();
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::SetupVisibility( CBaseEntity *pViewEntity, unsigned char *pvs, int pvssize )
{
	BaseClass::SetupVisibility( pViewEntity, pvs, pvssize );

	int area = pViewEntity ? pViewEntity->NetworkProp()->AreaNum() : NetworkProp()->AreaNum();
	PointCameraSetupVisibility( this, area, pvs, pvssize );

	// If the intro script is playing, we want to get it's visibility points
	if ( g_hIntroScript )
	{
		Vector vecOrigin;
		CBaseEntity *pCamera;
		if ( g_hIntroScript->GetIncludedPVSOrigin( &vecOrigin, &pCamera ) )
		{
			// If it's a point camera, turn it on
			CPointCamera *pPointCamera = dynamic_cast< CPointCamera* >(pCamera); 
			if ( pPointCamera )
			{
				pPointCamera->SetActive( true );
			}
			engine->AddOriginToPVS( vecOrigin );
		}
	}
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::Event_KilledOther( CBaseEntity *pVictim, const CTakeDamageInfo &info )
{
	BaseClass::Event_KilledOther( pVictim, info );

	// Tell all my allies that I killed something
	CAI_BaseNPC **ppAIs = g_AI_Manager.AccessAIs();
	for ( int i = 0; i < g_AI_Manager.NumAIs(); i++ )
	{
		if ( ppAIs[i] && ppAIs[i]->IRelationType( this ) == D_LI )
		{
			ppAIs[i]->OnPlayerKilledOther( pVictim, info );
		}
	}

	if ( !pVictim || !pVictim->IsPlayer() )
		return;

	CBlackMesaPlayer *pVictimPlayer = ToBlackMesaPlayer( pVictim );
	if ( !pVictimPlayer )
		return;

	bool bWasDominating = IsDominating( pVictimPlayer );
	bool bWasDominated = pVictimPlayer->IsDominating( this );
	UpdateDomination( pVictim );
	bool bIsDominating = IsDominating( pVictimPlayer );
	bool bIsDominated = pVictimPlayer->IsDominating( this );

	const char *pszDomination = "domination:none";
	if ( bWasDominated && !bIsDominated )
	{
		pszDomination = "domination:revenge";
	}
	else if ( !bWasDominating && bIsDominating )
	{
		pszDomination = "domination:dominated";
	}

	string_t iszVictimClass = NULL_STRING;
	const CUtlVector< SPlayerModelData > &models = GetBlackMesaGameInstanceData().GetAcceptablePlayerModels()->GetModelDataVector();
	for ( int i = 0; i < models.Count(); i++ )
	{
		if ( models[i].m_iszModel == GetModelName() )
		{
			iszVictimClass = models[i].m_iszCriteria;
			break;
		}
	}

	CFmtStrN<128> szModifiers( "%s,victimclass:%s", pszDomination, ( iszVictimClass != NULL_STRING ) ? STRING( iszVictimClass ) : "default" );
	SpeakIfAllowed( "TLK_PLAYER_KILLED_PLAYER", SPEECH_PRIORITY_NORMAL, szModifiers );
}

//-----------------------------------------------------------------------------
// No weapon dropping in multiplayer
void CBlackMesaPlayer::Weapon_Drop( CBaseCombatWeapon *pWeapon, const Vector *pvecTarget, const Vector *pVelocity )
{
	if ( g_pGameRules->IsMultiplayer() )
		return;

	BaseClass::Weapon_Drop( pWeapon, pvecTarget, pVelocity );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::ChangeTeam( int iTeamNum, bool bAutoTeam, bool bSilent )
{
	if ( GetTeamNumber() == iTeamNum )
		return;

	RemoveAllTripmines();

	int iOldTeam = GetTeamNumber();

#ifdef _MSC_VER
	bool bTeamplay = BlackMesaMPGameRules() && BlackMesaMPGameRules()->IsTeamplay();
	if ( bTeamplay )
	{
		switch ( iTeamNum )
		{
		case FIRST_GAME_TEAM:
		case FIRST_GAME_TEAM + 1:
			break;
		default:
			iTeamNum = TEAM_SPECTATOR;
			break;
		}
	}
	else if ( iTeamNum != TEAM_SPECTATOR )
	{
		iTeamNum = TEAM_UNASSIGNED;
	}

	if ( iTeamNum == TEAM_UNASSIGNED )
	{
		if ( !bTeamplay )
		{
			StateTransition( STATE_INTRO );
		}
	}
	else if ( iTeamNum == TEAM_SPECTATOR )
	{
		StateTransition( STATE_OBSERVER );
	}
	else
	{
		if ( !IsDead() )
		{
			if ( iOldTeam >= FIRST_GAME_TEAM && iOldTeam <= FIRST_GAME_TEAM + 1 )
			{
				// Changing teams kills the player, then gives back the point that this costs
				CommitSuicide( false, true );
				IncrementFragCount( 1 );
			}
			else if ( m_nPlayerState != STATE_ACTIVE )
			{
				StateTransition( STATE_INTRO );
			}
		}
		else if ( iOldTeam == TEAM_SPECTATOR && m_nPlayerState != STATE_ACTIVE )
		{
			StateTransition( STATE_INTRO );
		}
	}
#else
	if ( BlackMesaMPGameRules() && BlackMesaMPGameRules()->IsTeamplay() )
	{
		if ( iTeamNum < FIRST_GAME_TEAM || iTeamNum > FIRST_GAME_TEAM + 1 )
		{
			iTeamNum = TEAM_SPECTATOR;
		}

		if ( iTeamNum == TEAM_SPECTATOR )
		{
			StateTransition( STATE_OBSERVER );
			iTeamNum = TEAM_SPECTATOR;
		}
		else if ( !IsDead() )
		{
			if ( iOldTeam >= FIRST_GAME_TEAM && iOldTeam <= FIRST_GAME_TEAM + 1 )
			{
				// Changing teams kills the player, then gives back the point that this costs
				CommitSuicide( false, true );
				IncrementFragCount( 1 );
			}
			else if ( m_nPlayerState != STATE_ACTIVE )
			{
				StateTransition( STATE_INTRO );
			}
		}
		else if ( iOldTeam == TEAM_SPECTATOR && m_nPlayerState != STATE_ACTIVE )
		{
			StateTransition( STATE_INTRO );
		}
	}
	else if ( iTeamNum == TEAM_SPECTATOR )
	{
		StateTransition( STATE_OBSERVER );
		iTeamNum = TEAM_SPECTATOR;
	}
	else
	{
		StateTransition( STATE_INTRO );
		iTeamNum = TEAM_UNASSIGNED;
	}
#endif

	BaseClass::ChangeTeam( iTeamNum, bAutoTeam, bSilent );

	CTeam *pTeam = GetTeam();
	for ( int i = 0; i < pTeam->GetNumPlayers(); i++ )
	{
		CBlackMesaPlayer *pPlayer = ToBlackMesaPlayer( pTeam->GetPlayer( i ) );
		if ( pPlayer )
		{
			RemoveDominationIndex( pPlayer );
			pPlayer->RemoveDominationIndex( this );
		}
	}
}

//-----------------------------------------------------------------------------
Vector CBlackMesaPlayer::Weapon_ShootPosition(  )
{
	return BaseClass::Weapon_ShootPosition();
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::Weapon_Switch( CBaseCombatWeapon *pWeapon, int viewmodelindex )
{
	MDLCACHE_CRITICAL_SECTION();

	// Recalculate proficiency!
	SetCurrentWeaponProficiency( CalcWeaponProficiency( pWeapon ) );

	// Come out of suit zoom mode
	if ( IsZooming() )
	{
		StopZooming();
	}

	return BaseClass::Weapon_Switch( pWeapon, viewmodelindex );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::InitVCollision( const Vector &vecAbsOrigin, const Vector &vecAbsVelocity )
{
	BaseClass::InitVCollision( vecAbsOrigin, vecAbsVelocity );

	// Setup the HL2 specific callback.
	IPhysicsPlayerController *pPlayerController = GetPhysicsController();
	if ( pPlayerController )
	{
		pPlayerController->SetEventHandler( &playerCallback );
	}
}

//-----------------------------------------------------------------------------
const impactdamagetable_t & CBlackMesaPlayer::GetPhysicsImpactDamageTable(  )
{
	if ( m_bUseCappedPhysicsDamageTable )
		return gCappedPlayerImpactDamageTable;
	
	return BaseClass::GetPhysicsImpactDamageTable();
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::WaterMove(  )
{
	if ( GetWaterLevel() != WL_Eyes || CanBreatheUnderwater() )
	{
		if ( m_AirFinished < gpGlobals->curtime )
			SpeakSeizeDrowning();
	}
	BaseClass::WaterMove();
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::OnRestore(  )
{
	BaseClass::OnRestore();

	m_takedamage = DAMAGE_YES;

	SetPlayerModel();

	if ( GetActiveWeapon() )
	{
		for ( int i = 0; i < MAX_VIEWMODELS; i++ )
		{
			if ( !GetViewModel( i ) )
			{
				CreateViewModel( i );
			}
		}
	}
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::GiveNamedItemPreSpawn( CBaseEntity *pItem, bool bForce )
{
	BaseClass::GiveNamedItemPreSpawn( pItem, false );

	if ( !bForce )
		return;

	pItem->AddSpawnFlags( 1 << 3 );
}

//-----------------------------------------------------------------------------
inline CBlackMesaRagdoll::~CBlackMesaRagdoll()
{
}

//-----------------------------------------------------------------------------
extern ConVar sv_ragdoll_discard_range;
extern ConVar sv_ragdoll_discard_interval;

// Removes the body if every player is over 2000 units away (sv_ragdoll_discard_range).
// Both think times are map times, not delays, so once the map has run for 10 seconds this runs every tick.
inline void CBlackMesaRagdoll::PruneThink( void )
{
	float flDistToClosest;
	if ( UTIL_GetClosestPlayer( GetAbsOrigin(), &flDistToClosest ) && flDistToClosest > sv_ragdoll_discard_range.GetFloat() )
	{
		UTIL_Remove( this );
		return;
	}

	SetNextThink( sv_ragdoll_discard_interval.GetFloat() );
}
