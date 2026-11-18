//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa player.
//
//=============================================================================//

#include "cbase.h"
#include "bms_player.h"
#include "bms_weapon_base.h"
#include "bms_shareddefs.h"
#include "multiplayer/multiplayer_animstate.h"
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

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sv_mp_spawneffect_player( "sv_mp_spawneffect_player", "1", 0 );
ConVar sv_speed_usedampen_allow( "sv_speed_usedampen_allow", "1", FCVAR_NOTIFY, "Allow the use key to slow down airborne players." );
ConVar sv_speed_usedampen( "sv_speed_usedampen", "0.975", 0, "Factor to slow airborne players down by when they hold the use key.", false, 1.0f, true, 1.0f );
ConVar player_respawn_protection_time( "player_respawn_protection_time", "3", FCVAR_NOTIFY, "Spawn protection time." );
ConVar player_respawn_alpha( "player_respawn_alpha", "24", FCVAR_HIDDEN, "[0, 255]" );
ConVar player_model_scale( "player_model_scale", "1", FCVAR_DEVELOPMENTONLY | FCVAR_CHEAT );
ConVar player_debug_hulls( "player_debug_hulls", "0", FCVAR_DEVELOPMENTONLY | FCVAR_CHEAT );
ConVar autoaim_unlock_target( "autoaim_unlock_target", "0.8666" );
ConVar player_state_transitions( "player_state_transitions", "-2", FCVAR_CHEAT, "player_state_transitions <ent index or -1 for all>. Show player state transitions." );
ConVar player_voice_chance( "player_voice_chance", "2", 0, "", true, 0.0f, true, 100.0f );
ConVar rr_debugplayer( "rr_debugplayer", "-1", 0, "Player entindex for which to print speech attempts (0 for all)" );
ConVar sk_player_friendly_check_range( "sk_player_friendly_check_range", "600", FCVAR_CHEAT, "Max distance between a player and friendly npc before the weapon lowers." );
ConVar bm_domination_streak( "bm_domination_streak", "5", FCVAR_CHEAT, "Number of times a player is killed in a row before they are dominated.", true, 0.0f, false, 0.0f );

IResponseSystem *s_BlackMesaPlayerResponseSystem = NULL;

//-----------------------------------------------------------------------------
// Purpose: Run a vcd on the player under the crosshair
//-----------------------------------------------------------------------------
void TestVCD( const CCommand &args )
{
	// TODO(decomp) 0x5eb040
}
static ConCommand player_testvcd( "player_testvcd", TestVCD, "Run a vcd on the player currently under your crosshair. Format is player_testvcd <vcd>. ", FCVAR_CHEAT );

//-----------------------------------------------------------------------------
// Purpose: Make the player under the crosshair speak a concept
//-----------------------------------------------------------------------------
void TestRR( const CCommand &args )
{
	// TODO(decomp) 0x5eb0e0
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

	virtual int ObjectCaps( void ) { return BaseClass::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
	virtual int UpdateTransmitState() { return SetTransmitState( FL_EDICT_ALWAYS ); }

	void PruneThink( void );

public:
	CNetworkArray( color32, m_ModulationColors, 3 );
	CNetworkHandle( CBaseEntity, m_hPlayer );
	CNetworkVector( m_vecRagdollVelocity );
	CNetworkVector( m_vecRagdollOrigin );
	CNetworkVar( int, m_iDeathPose );
	CNetworkVar( int, m_iDeathFrame );
	CNetworkVar( bool, m_bInterpOrigin );
};

LINK_ENTITY_TO_CLASS( player_ragdoll, CBlackMesaRagdoll );

IMPLEMENT_SERVERCLASS_ST_NOBASE( CBlackMesaRagdoll, DT_BlackMesaRagdoll )
	SendPropArray3( SENDINFO_ARRAY3( m_ModulationColors ), SendPropInt( SENDINFO_ARRAY( m_ModulationColors ), 32, SPROP_UNSIGNED ) ),
	SendPropVector( SENDINFO( m_vecOrigin ), -1, SPROP_CHANGES_OFTEN | SPROP_COORD_MP, 0.0f, HIGH_DEFAULT, SendProxy_Origin ),
	SendPropVector( SENDINFO( m_vecRagdollOrigin ), -1, SPROP_COORD_MP ),
	SendPropEHandle( SENDINFO( m_hPlayer ) ),
	SendPropModelIndex( SENDINFO( m_nModelIndex ) ),
	SendPropInt( SENDINFO( m_nForceBone ), 8, 0 ),
	SendPropVector( SENDINFO( m_vecForce ), -1, SPROP_NOSCALE ),
	SendPropVector( SENDINFO( m_vecRagdollVelocity ) ),
	SendPropInt( SENDINFO( m_iDeathPose ), ANIMATION_SEQUENCE_BITS, 0 ),
	SendPropInt( SENDINFO( m_iDeathFrame ), 5 ),
	SendPropInt( SENDINFO( m_iTeamNum ), TEAMNUM_NUM_BITS, 0 ),
	SendPropInt( SENDINFO( m_bClientSideAnimation ), 1, SPROP_UNSIGNED ),
	SendPropBool( SENDINFO( m_bInterpOrigin ) ),
	SendPropInt( SENDINFO( m_nDeathFlags ), 2, SPROP_UNSIGNED ),
END_SEND_TABLE()

BEGIN_DATADESC( CBlackMesaRagdoll )
	DEFINE_THINKFUNC( PruneThink ),
END_DATADESC()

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

//-----------------------------------------------------------------------------
// Player state table
//-----------------------------------------------------------------------------
static CBlackMesaPlayerStateInfo s_PlayerStateInfos[] =
{
	{ STATE_ACTIVE,		"STATE_ACTIVE",		&CBlackMesaPlayer::StateEnter_ACTIVE,	&CBlackMesaPlayer::StateThink_ACTIVE },
	{ STATE_INTRO,		"STATE_INTRO",		&CBlackMesaPlayer::StateEnter_INTRO,	&CBlackMesaPlayer::StateThink_INTRO },
	{ STATE_OBSERVER,	"STATE_OBSERVER",	&CBlackMesaPlayer::StateEnter_OBSERVER,	&CBlackMesaPlayer::StateThink_OBSERVER },
	{ STATE_DYING,		"STATE_DYING",		&CBlackMesaPlayer::StateEnter_DYING,	&CBlackMesaPlayer::StateThink_DYING },
};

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

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::StateThink_ACTIVE(  )
{
	// TODO(decomp) 0x5eafa0
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::StateThink_INTRO(  )
{
	// TODO(decomp) 0x5eafb0
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::StateThink_OBSERVER(  )
{
	// TODO(decomp) 0x5eafd0
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::StateEnter_DYING(  )
{
	// TODO(decomp) 0x5eb200
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::StateEnter_INTRO(  )
{
	// TODO(decomp) 0x5eb290
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::StateEnter_ACTIVE(  )
{
	// TODO(decomp) 0x5eb370
}

//-----------------------------------------------------------------------------
Disposition_t CBlackMesaPlayer::IRelationType( CBaseEntity *pTarget )
{
	// TODO(decomp) 0x5eb5a0
	return BaseClass::IRelationType( pTarget );
}

//-----------------------------------------------------------------------------
CBlackMesaPlayer * CBlackMesaPlayer::CreatePlayer( const char *className, edict_t *ed )
{
	// TODO(decomp) 0x5eb620
	return NULL;
}

//-----------------------------------------------------------------------------
CAI_Expresser			* CBlackMesaPlayer::CreateExpresser(  )
{
	// TODO(decomp) 0x5eb660
	return NULL;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::SetRadiationChargeState( bool bState )
{
	// TODO(decomp) 0x5eb6d0
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::GetRadiationChargeState(  )
{
	// TODO(decomp) 0x5eb6f0
	return false;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::PerformForcedWeaponDeployByID( BMWeaponID iWeaponID )
{
	// TODO(decomp) 0x5eb700
}

//-----------------------------------------------------------------------------
BMWeaponID CBlackMesaPlayer::GetForcedWeaponDeployID(  )
{
	// TODO(decomp) 0x5eb800
	return (BMWeaponID)0;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::InputPerformForcedWeaponDeploy( inputdata_t &inputdata )
{
	// TODO(decomp) 0x5eb810
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::PostConstructor( const char *szClassname )
{
	// TODO(decomp) 0x5eb870
	BaseClass::PostConstructor( szClassname );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::ModifyOrAppendPlayerCriteria( AI_CriteriaSet& set )
{
	// TODO(decomp) 0x5eb900
	BaseClass::ModifyOrAppendPlayerCriteria( set );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::ModifyOrAppendCriteria( AI_CriteriaSet& set )
{
	// TODO(decomp) 0x5eb960
	BaseClass::ModifyOrAppendCriteria( set );
}

//-----------------------------------------------------------------------------
IResponseSystem * CBlackMesaPlayer::GetResponseSystem(  )
{
	// TODO(decomp) 0x5ebad0
	return BaseClass::GetResponseSystem();
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::OnSpokeConcept( AIConcept_t concept, AI_Response *response )
{
	// TODO(decomp) 0x5ebaf0
	BaseClass::OnSpokeConcept( concept, response );
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::SpeakIfAllowed( AIConcept_t concept, SpeechPriorityType priority, const char *modifiers, char *pszOutResponseChosen, size_t bufsize, IRecipientFilter *filter )
{
	// TODO(decomp) 0x5ebb90
	return false;
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::Speak( AIConcept_t concept, const char *modifiers, char *pszOutResponseChosen, size_t bufsize, IRecipientFilter *filter )
{
	// TODO(decomp) 0x5ebd70
	return BaseClass::Speak( concept, modifiers, pszOutResponseChosen, bufsize, filter );
}

//-----------------------------------------------------------------------------
float CBlackMesaPlayer::PlayScene( const char *pszScene, float flDelay, AI_Response *response, IRecipientFilter *filter )
{
	// TODO(decomp) 0x5ebe00
	return BaseClass::PlayScene( pszScene, flDelay, response, filter );
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::GetResponseSceneFromConcept( AIConcept_t concept, char *pszScene, int nBufSize )
{
	// TODO(decomp) 0x5ebe90
	return false;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::UpdateExpression(  )
{
	// TODO(decomp) 0x5ec010
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::PlayerThink(  )
{
	// TODO(decomp) 0x5ec260
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::ClearExpression(  )
{
	// TODO(decomp) 0x5ec570
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::IsReadyToPlay(  )
{
	// TODO(decomp) 0x5ec5f0
	return BaseClass::IsReadyToPlay();
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::CreateViewModel( int viewmodelindex )
{
	// TODO(decomp) 0x5ec680
	BaseClass::CreateViewModel( viewmodelindex );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::CheckTimeBasedDamage(  )
{
	// TODO(decomp) 0x5ec8c0
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::GetCharacterModelData( const char *pszCharacter, const char **ppszModel, const SPlayerModelData **ppData )
{
	// TODO(decomp) 0x5eca80
	return false;
}

//-----------------------------------------------------------------------------
int CBlackMesaPlayer::ValidatePlayerSkin( int nSkin )
{
	// TODO(decomp) 0x5ecba0
	return 0;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::SetCharacterSkin( int nSkin )
{
	// TODO(decomp) 0x5ecc30
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::SetCharacterType( const char *pszCharacter )
{
	// TODO(decomp) 0x5ece60
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::SetCharacterColors( color32 (&colors)[3] )
{
	// TODO(decomp) 0x5ecf50
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::OnFullyConnected(  )
{
	// TODO(decomp) 0x5ecfa0
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::HandleInteraction( int interactionType, void *data, CBaseCombatCharacter* sourceEnt )
{
	// TODO(decomp) 0x5ecfb0
	return BaseClass::HandleInteraction( interactionType, data, sourceEnt );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::GiveDefaultItems(  )
{
	// TODO(decomp) 0x5ed070
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::SwitchToDefaultWeapon(  )
{
	// TODO(decomp) 0x5ed2e0
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::GiveAllItems(  )
{
	// TODO(decomp) 0x5ed3b0
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::PlayerUse(  )
{
	// TODO(decomp) 0x5ed4b0
	BaseClass::PlayerUse();
}

//-----------------------------------------------------------------------------
float CBlackMesaPlayer::GetHitgroupDamageScale( int iHitGroup, const CTakeDamageInfo &info )
{
	// TODO(decomp) 0x5ed850
	return 0.0f;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::TraceBloodEffect( float flDamage, const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr )
{
	// TODO(decomp) 0x5ed910
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::TraceArmorEffect( int iArmor, const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr )
{
	// TODO(decomp) 0x5eda20
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::TraceAttack( const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr, CDmgAccumulator *pAccumulator )
{
	// TODO(decomp) 0x5edc80
	BaseClass::TraceAttack( info, vecDir, ptr, pAccumulator );
}

//-----------------------------------------------------------------------------
int CBlackMesaPlayer::OnTakeDamage( const CTakeDamageInfo &info )
{
	// TODO(decomp) 0x5ee260
	return BaseClass::OnTakeDamage( info );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::PainSound( const CTakeDamageInfo &info )
{
	// TODO(decomp) 0x5ef3b0
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::SpeakSeizeDrowning(  )
{
	// TODO(decomp) 0x5ef500
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::ShouldPlayerGib( const CTakeDamageInfo &info )
{
	// TODO(decomp) 0x5ef560
	return false;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::StartAdmireGlovesAnimation(  )
{
	// TODO(decomp) 0x5ef580
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::HandleAdmireGlovesAnimation(  )
{
	// TODO(decomp) 0x5ef6f0
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::NoteWeaponFired(  )
{
	// TODO(decomp) 0x5ef900
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::WantsLagCompensationOnEntity( const CBaseEntity *pEntity, const CUserCmd *pCmd, const CBitVec<MAX_EDICTS> *pEntityTransmitBits ) const
{
	// TODO(decomp) 0x5ef970
	return BaseClass::WantsLagCompensationOnEntity( pEntity, pCmd, pEntityTransmitBits );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::CmdJoinTeam( int iTeam )
{
	// TODO(decomp) 0x5efd00
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::ApplyBattery( float flPower, bool bSilent )
{
	// TODO(decomp) 0x5efef0
	return false;
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::EquipLongJump( bool bSilent )
{
	// TODO(decomp) 0x5f0250
	return false;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::RemoveLongJump(  )
{
	// TODO(decomp) 0x5f0330
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::DoLongJumpBreak(  )
{
	// TODO(decomp) 0x5f03e0
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::OnFinishDuck(  )
{
	// TODO(decomp) 0x5f0560
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::SetupBones( matrix3x4_t *pBoneToWorld, int boneMask )
{
	// TODO(decomp) 0x5f0720
	BaseClass::SetupBones( pBoneToWorld, boneMask );
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::IsHoldingEntity( CBaseEntity *pEnt )
{
	// TODO(decomp) 0x5f0d40
	return false;
}

//-----------------------------------------------------------------------------
float CBlackMesaPlayer::GetHeldObjectMass( IPhysicsObject *pHeldObject )
{
	// TODO(decomp) 0x5f0db0
	return BaseClass::GetHeldObjectMass( pHeldObject );
}

//-----------------------------------------------------------------------------
CBaseEntity		* CBlackMesaPlayer::GetHeldObject(  )
{
	// TODO(decomp) 0x5f0e20
	return NULL;
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::CanPickupObject( CBaseEntity *pObject, float massLimit, float sizeLimit )
{
	// TODO(decomp) 0x5f0e50
	return false;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::PickupObject( CBaseEntity *pObject, bool bLimitMassAndSize )
{
	// TODO(decomp) 0x5f1160
	BaseClass::PickupObject( pObject, bLimitMassAndSize );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::ForceDropOfCarriedPhysObjects( CBaseEntity *pOnlyIfHoldindThis )
{
	// TODO(decomp) 0x5f11e0
	BaseClass::ForceDropOfCarriedPhysObjects( pOnlyIfHoldindThis );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::InputForceDropPhysObjects( inputdata_t &data )
{
	// TODO(decomp) 0x5f1270
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::SetSprintingEnabled( bool bEnabled )
{
	// TODO(decomp) 0x5f1290
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::OnAutoRunChanged( bool bAutoRun )
{
	// TODO(decomp) 0x5f1430
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::ToggleZoom(  )
{
	// TODO(decomp) 0x5f1710
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::StartZooming(  )
{
	// TODO(decomp) 0x5f1750
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::StopZooming(  )
{
	// TODO(decomp) 0x5f1900
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::IsZooming(  )
{
	// TODO(decomp) 0x5f1df0
	return false;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::CheckSuitZoom(  )
{
	// TODO(decomp) 0x5f1e00
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::SetFlashlightEnabled( bool bState )
{
	// TODO(decomp) 0x5f1e50
	BaseClass::SetFlashlightEnabled( bState );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::CheckNPCFlashlightIlluminance(  )
{
	// TODO(decomp) 0x5f1fc0
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::IsIlluminatedByFlashlight( CBaseEntity *pEntity, float *flReturnDot )
{
	// TODO(decomp) 0x5f20a0
	return BaseClass::IsIlluminatedByFlashlight( pEntity, flReturnDot );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::CreateRagdollEntity( int nDeathFlags )
{
	// TODO(decomp) 0x5f23c0
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::DestroyRagdoll(  )
{
	// TODO(decomp) 0x5f33a0
}

//-----------------------------------------------------------------------------
CBaseEntity				* CBlackMesaPlayer::DeathCamEntity(  )
{
	// TODO(decomp) 0x5f3400
	return NULL;
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::BecomeRagdollOnClient( const Vector &force )
{
	// TODO(decomp) 0x5f36f0
	return BaseClass::BecomeRagdollOnClient( force );
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::IsReadyToSpawn(  ) const
{
	// TODO(decomp) 0x5f3bd0
	return false;
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::IsPlayerAbleToSpawn(  ) const
{
	// TODO(decomp) 0x5f3bf0
	return false;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::TryToPutPlayerInGame(  )
{
	// TODO(decomp) 0x5f3c30
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::HandleFadeToBlack(  )
{
	// TODO(decomp) 0x5f3c60
}

//-----------------------------------------------------------------------------
CBaseEntity		* CBlackMesaPlayer::FindNextObserverTarget( bool bReverse )
{
	// TODO(decomp) 0x5f3ce0
	return BaseClass::FindNextObserverTarget( bReverse );
}

//-----------------------------------------------------------------------------
CBaseEntity				* CBlackMesaPlayer::FindNearestObservableTarget( Vector vecOrigin, float flMaxDist )
{
	// TODO(decomp) 0x5f3dd0
	return NULL;
}

//-----------------------------------------------------------------------------
CBaseEntity				* CBlackMesaPlayer::FindInitialObserverTarget(  )
{
	// TODO(decomp) 0x5f3ee0
	return NULL;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::StateEnter_OBSERVER(  )
{
	// TODO(decomp) 0x5f43c0
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::SetObserverMode( int mode )
{
	// TODO(decomp) 0x5f4830
	return BaseClass::SetObserverMode( mode );
}

//-----------------------------------------------------------------------------
CBlackMesaPlayerStateInfo * CBlackMesaPlayer::StateLookupInfo( int nState )
{
	// TODO(decomp) 0x5f4c10
	return NULL;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::StateEnter( int nState )
{
	// TODO(decomp) 0x5f4c60
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::ForceRespawn(  )
{
	// TODO(decomp) 0x5f50a0
	BaseClass::ForceRespawn();
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::StateLeave(  )
{
	// TODO(decomp) 0x5f52b0
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::StateTransition( int nState )
{
	// TODO(decomp) 0x5f52f0
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::StateThink_DYING(  )
{
	// TODO(decomp) 0x5f54c0
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::AttemptToExitFreezeCam(  )
{
	// TODO(decomp) 0x5f58e0
	BaseClass::AttemptToExitFreezeCam();
}

//-----------------------------------------------------------------------------
Activity CBlackMesaPlayer::GetFlinchActivity(  )
{
	// TODO(decomp) 0x5f5960
	return ACT_INVALID;
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::CanBeAutoBalanced(  ) const
{
	// TODO(decomp) 0x5f5990
	return false;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::UpdateAutoBalanceScore(  )
{
	// TODO(decomp) 0x5f59a0
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::OnAutoBalance(  )
{
	// TODO(decomp) 0x5f5a10
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::PassesDamageFilter( const CTakeDamageInfo &info )
{
	// TODO(decomp) 0x5f5a40
	return BaseClass::PassesDamageFilter( info );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::NotifyFriendsOfDamage( CBaseEntity *pAttackerEntity )
{
	// TODO(decomp) 0x5f5ae0
	BaseClass::NotifyFriendsOfDamage( pAttackerEntity );
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::ShouldShootMissTarget( CBaseCombatCharacter *pAttacker )
{
	// TODO(decomp) 0x5f5c20
	return BaseClass::ShouldShootMissTarget( pAttacker );
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::IsDominating( CBlackMesaPlayer *pPlayer )
{
	// TODO(decomp) 0x5f5ca0
	return false;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::ClearAllDominations(  )
{
	// TODO(decomp) 0x5f5d50
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::RemoveDominationIndex( CBlackMesaPlayer *pPlayer )
{
	// TODO(decomp) 0x5f60a0
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::UpdateDomination( CBaseEntity *pVictim )
{
	// TODO(decomp) 0x5f6400
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::ResetDomination( CBaseEntity *pKiller )
{
	// TODO(decomp) 0x5f68f0
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::RemoveTripmine( CBaseEntity *pTripmine )
{
	// TODO(decomp) 0x5f6ec0
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::RemoveAllTripmines(  )
{
	// TODO(decomp) 0x5f7070
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::NotifyScriptsOfDeath(  )
{
	// TODO(decomp) 0x5f7100
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::ShouldKeepLockedAutoaimTarget( EHANDLE hLockedTarget )
{
	// TODO(decomp) 0x5f7260
	return false;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::RemoveAllWeapons(  )
{
	// TODO(decomp) 0x5f7900
	BaseClass::RemoveAllWeapons();
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::Weapon_CanSwitchTo( CBaseCombatWeapon *pWeapon )
{
	// TODO(decomp) 0x5f7960
	return BaseClass::Weapon_CanSwitchTo( pWeapon );
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::BumpWeapon( CBaseCombatWeapon *pWeapon )
{
	// TODO(decomp) 0x5f7a20
	return BaseClass::BumpWeapon( pWeapon );
}

//-----------------------------------------------------------------------------
WeaponProficiency_t CBlackMesaPlayer::CalcWeaponProficiency( CBaseCombatWeapon *pWeapon )
{
	// TODO(decomp) 0x5f7bb0
	return BaseClass::CalcWeaponProficiency( pWeapon );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::PlayUseDenySound(  )
{
	// TODO(decomp) 0x5f7bc0
	BaseClass::PlayUseDenySound();
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::ClearPlayUseDenySound(  )
{
	// TODO(decomp) 0x5f7bd0
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::Splash(  )
{
	// TODO(decomp) 0x5f7be0
	BaseClass::Splash();
}

//-----------------------------------------------------------------------------
CLogicPlayerProxy		* CBlackMesaPlayer::GetPlayerProxy(  )
{
	// TODO(decomp) 0x5f7e70
	return NULL;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::FirePlayerProxyOutput( const char *pszOutputName, variant_t variant, CBaseEntity *pActivator, CBaseEntity *pCaller )
{
	// TODO(decomp) 0x5f80b0
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::IsFollowingPhysics(  )
{
	// TODO(decomp) 0x5f84c0
	return BaseClass::IsFollowingPhysics();
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::TestHitboxes( const Ray_t &ray, unsigned int fContentsMask, trace_t& tr )
{
	// TODO(decomp) 0x5f84e0
	return BaseClass::TestHitboxes( ray, fContentsMask, tr );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::UpdateFXVolume(  )
{
	// TODO(decomp) 0x5f86e0
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::UpdateWeaponPosture(  )
{
	// TODO(decomp) 0x5f88b0
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::PreThink(  )
{
	// TODO(decomp) 0x5f8c30
	BaseClass::PreThink();
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::ApplyCharacterBodyGroupOverrides( int nSkin, const SPlayerModelData *pData )
{
	// TODO(decomp) 0x5f9760
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::SetPlayerModel(  )
{
	// TODO(decomp) 0x5f9a80
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::OnClientSettingsChanged(  )
{
	// TODO(decomp) 0x5f9e20
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::BuildObservableEntityList(  )
{
	// TODO(decomp) 0x5fae10
}

//-----------------------------------------------------------------------------
int CBlackMesaPlayer::GetNextObserverSearchStartPoint( bool bReverse )
{
	// TODO(decomp) 0x5fafc0
	return BaseClass::GetNextObserverSearchStartPoint( bReverse );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::AddTripmine( CBaseEntity *pTripmine )
{
	// TODO(decomp) 0x5fb010
}

//-----------------------------------------------------------------------------
CBaseEntity		* CBlackMesaPlayer::CreateAmmoBox(  )
{
	// TODO(decomp) 0x5fb0d0
	return NULL;
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::ShouldRunRateLimitedCommand( const CCommand &args )
{
	// TODO(decomp) 0x5fb4f0
	return false;
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::Precache(  )
{
	// TODO(decomp) 0x5fbd10
	BaseClass::Precache();
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::InitialSpawn(  )
{
	// TODO(decomp) 0x5fbe90
	BaseClass::InitialSpawn();
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::Spawn(  )
{
	// TODO(decomp) 0x5fbf10
	BaseClass::Spawn();
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::Activate(  )
{
	// TODO(decomp) 0x5fcf40
	BaseClass::Activate();
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::PlayerRunCommand( CUserCmd *ucmd, IMoveHelper *moveHelper )
{
	// TODO(decomp) 0x5fd560
	BaseClass::PlayerRunCommand( ucmd, moveHelper );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::RemoveAllItems( bool removeSuit )
{
	// TODO(decomp) 0x5fd5d0
	BaseClass::RemoveAllItems( removeSuit );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::CheatImpulseCommands( int iImpulse )
{
	// TODO(decomp) 0x5fd670
	BaseClass::CheatImpulseCommands( iImpulse );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::PostThink(  )
{
	// TODO(decomp) 0x5fd6d0
	BaseClass::PostThink();
}

//-----------------------------------------------------------------------------
int CBlackMesaPlayer::OnTakeDamage_Alive( const CTakeDamageInfo &info )
{
	// TODO(decomp) 0x5fdc40
	return BaseClass::OnTakeDamage_Alive( info );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::Event_Killed( const CTakeDamageInfo &info )
{
	// TODO(decomp) 0x5fdf50
	BaseClass::Event_Killed( info );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::DeathSound( const CTakeDamageInfo &info )
{
	// TODO(decomp) 0x5fe600
	BaseClass::DeathSound( info );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::EquipSuit( bool bPlayEffects )
{
	// TODO(decomp) 0x5fe630
	BaseClass::EquipSuit( bPlayEffects );
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::ClientCommand( const CCommand &args )
{
	// TODO(decomp) 0x5fe7d0
	return BaseClass::ClientCommand( args );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::PlayerDeathThink(  )
{
	// TODO(decomp) 0x5fe970
	BaseClass::PlayerDeathThink();
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::IsValidObserverTarget( CBaseEntity * target )
{
	// TODO(decomp) 0x5fe9b0
	return BaseClass::IsValidObserverTarget( target );
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::SetObserverTarget( CBaseEntity * target )
{
	// TODO(decomp) 0x5fea90
	return BaseClass::SetObserverTarget( target );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::ValidateCurrentObserverTarget(  )
{
	// TODO(decomp) 0x5feb00
	BaseClass::ValidateCurrentObserverTarget();
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::CheckObserverSettings(  )
{
	// TODO(decomp) 0x5fec80
	BaseClass::CheckObserverSettings();
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::SetupVisibility( CBaseEntity *pViewEntity, unsigned char *pvs, int pvssize )
{
	// TODO(decomp) 0x5fecb0
	BaseClass::SetupVisibility( pViewEntity, pvs, pvssize );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::Event_KilledOther( CBaseEntity *pVictim, const CTakeDamageInfo &info )
{
	// TODO(decomp) 0x5fede0
	BaseClass::Event_KilledOther( pVictim, info );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::Weapon_Drop( CBaseCombatWeapon *pWeapon, const Vector *pvecTarget, const Vector *pVelocity )
{
	// TODO(decomp) 0x5ff140
	BaseClass::Weapon_Drop( pWeapon, pvecTarget, pVelocity );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::ChangeTeam( int iTeamNum, bool bAutoTeam, bool bSilent )
{
	// TODO(decomp) 0x5ff190
	BaseClass::ChangeTeam( iTeamNum, bAutoTeam, bSilent );
}

//-----------------------------------------------------------------------------
Vector CBlackMesaPlayer::Weapon_ShootPosition(  )
{
	// TODO(decomp) 0x5ff420
	return BaseClass::Weapon_ShootPosition();
}

//-----------------------------------------------------------------------------
bool CBlackMesaPlayer::Weapon_Switch( CBaseCombatWeapon *pWeapon, int viewmodelindex )
{
	// TODO(decomp) 0x5ff460
	return BaseClass::Weapon_Switch( pWeapon, viewmodelindex );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::InitVCollision( const Vector &vecAbsOrigin, const Vector &vecAbsVelocity )
{
	// TODO(decomp) 0x5ff500
	BaseClass::InitVCollision( vecAbsOrigin, vecAbsVelocity );
}

//-----------------------------------------------------------------------------
const impactdamagetable_t & CBlackMesaPlayer::GetPhysicsImpactDamageTable(  )
{
	// TODO(decomp) 0x5ff550
	return BaseClass::GetPhysicsImpactDamageTable();
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::WaterMove(  )
{
	// TODO(decomp) 0x5ff590
	BaseClass::WaterMove();
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::OnRestore(  )
{
	// TODO(decomp) 0x5ff610
	BaseClass::OnRestore();
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::GiveNamedItemPreSpawn( CBaseEntity *pItem, bool bForce )
{
	// TODO(decomp) 0x5ff6b0
	BaseClass::GiveNamedItemPreSpawn( pItem, bForce );
}

//-----------------------------------------------------------------------------
void CBlackMesaPlayer::DropAmmoBox( const CUtlVector< SDroppedAmmo > &ammo )
{
	// TODO(decomp) 0x5f7450
}

//-----------------------------------------------------------------------------
CBlackMesaRagdoll::~CBlackMesaRagdoll()
{
}

//-----------------------------------------------------------------------------
void CBlackMesaRagdoll::PruneThink( void )
{
	// TODO(decomp) 0x5ff920
}
