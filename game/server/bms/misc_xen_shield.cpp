//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Nihilanth's shield: a controller entity that spawns the shield
//			panels and the healing pylons that keep it alive.
//
// misc_xen_shield (the controller) holds the real health, 3500 unless the map says otherwise. It can go down to 0 but
// the shield only breaks when no pylon is left. After that the panels stop healing and are shot off one by one, and the
// controller removes itself with the last one ("OnShieldRemoved").
// misc_xen_healing_pylon is not tied to the shield: input "RequestHealingForEntity" makes it heal any entity.
//
//=============================================================================//

#include "cbase.h"
#include "baseanimating.h"
#include "saverestore_utlvector.h"
#include "beam_shared.h"
#include "particle_parse.h"
#include "particle_system.h"
#include "props.h"
#include "world.h"
#include "hl2_shareddefs.h"
#include "bms_hitgroup_special.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CXenShieldController;

//-----------------------------------------------------------------------------
// Healing request queued on a pylon
//-----------------------------------------------------------------------------
struct XenPylonHealingRequestData
{
	DECLARE_SIMPLE_DATADESC();

	float	flTimeRequested;
	float	flTimeToStart;
	float	flTimeToStop;
	EHANDLE	hHealingRequester;
	int		iHealingRequesterAttachmentID;
	bool	bIsRequesterAShield;
};

//-----------------------------------------------------------------------------
// Trace filter that ignores entities with the given name
//-----------------------------------------------------------------------------
class CTraceFilterTargetName : public CTraceFilterSimple
{
public:
	CTraceFilterTargetName( const IHandleEntity *passentity, int collisionGroup, const char *pszTargetName )
		: CTraceFilterSimple( passentity, collisionGroup ), m_pszTargetName( pszTargetName )
	{
	}

	virtual bool ShouldHitEntity( IHandleEntity *pHandleEntity, int contentsMask )
	{
		CBaseEntity *pEntity = EntityFromEntityHandle( pHandleEntity );
		if ( !pEntity )
			return false;

		if ( pEntity->NameMatches( m_pszTargetName ) )
			return false;

		return CTraceFilterSimple::ShouldHitEntity( pHandleEntity, contentsMask );
	}

private:
	const char *m_pszTargetName;
};

//-----------------------------------------------------------------------------
// Healing pylon
//-----------------------------------------------------------------------------
class CXenHealingPylon : public CBaseAnimating
{
	DECLARE_CLASS( CXenHealingPylon, CBaseAnimating );
	DECLARE_DATADESC();

public:
	// Closed until someone asks for healing, open while it heals. A dead pylon removes itself after DIED.
	enum PylonState
	{
		PYLON_STATE_NONE = 0,
		PYLON_STATE_OPENING,
		PYLON_STATE_OPENED,
		PYLON_STATE_CLOSING,
		PYLON_STATE_CLOSED,
		PYLON_STATE_DYING,
		PYLON_STATE_DIED,

		PYLON_STATE_COUNT
	};

	CXenHealingPylon() :
		m_flDangerRecoveryTime( 0.0f ),
		m_iHealingBeamOriginAttachment( -1 ),
		m_flHealingRequestDuration( 2.5f ),				// seconds of healing per request
		m_flRecoveringFromDangerDuration( 2.5f ),
		m_iHealingRequestPointsPerTick( 16 ),			// with the tick of 0.125 s: 128 health per second
		m_flHealingRequestTickDelta( 0.125f ),
		m_flHealingBeamSpreadRadius( 64.0f ),
		m_flHealingBeamNoiseAmplitude( 4.0f ),
		m_flHealingBeamStartingWidth( 2.0f ),
		m_flHealingBeamEndingWidth( 8.0f ),
		m_HealingBeamColor( 255, 255, 255, 255 ),
		m_flLastPainTime( 0.0f ),
		m_bCanBeDamagedOnlyWhileHealing( false ),
		m_iStateCurrent( PYLON_STATE_NONE ),
		m_bIsImmune( false )
	{
	}

	virtual void Spawn( void );
	virtual void Precache( void );
	virtual void TraceAttack( const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr, CDmgAccumulator *pAccumulator );
	virtual int OnTakeDamage( const CTakeDamageInfo &info );
	virtual int TakeHealth( float flHealth, int bitsDamageType );
	virtual void Event_Killed( const CTakeDamageInfo &info );

	void RequestHealingForEntity( CBaseEntity *pEntity, int iAttachmentID );

	void InputRequestHealingForEntity( inputdata_t &inputdata );
	void InputNotifyAboutIncomingDanger( inputdata_t &inputdata );
	void InputEnableImmuneMode( inputdata_t &inputdata );
	void InputDisableImmuneMode( inputdata_t &inputdata );

	void HealingPylonThink( void );
	void InternalStateCodeThink( void );
	void InternalAnimateThink( void );

private:
	bool IsItTimeToBeOpened( void ) const;
	void GotoState( const PylonState &newState );
	void OnBeginState( const PylonState &prevState );
	void OnEndState( const PylonState &newState );

	CUtlVector< XenPylonHealingRequestData > m_HealingRequestsList;
	float		m_flDangerRecoveryTime;
	string_t	m_iszHealingBeamOriginAttachmentName;
	int			m_iHealingBeamOriginAttachment;
	float		m_flHealingRequestDuration;
	float		m_flRecoveringFromDangerDuration;
	int			m_iHealingRequestPointsPerTick;
	float		m_flHealingRequestTickDelta;
	float		m_flHealingBeamSpreadRadius;
	string_t	m_iszHealingBeamSpriteModel;
	float		m_flHealingBeamNoiseAmplitude;
	float		m_flHealingBeamStartingWidth;
	float		m_flHealingBeamEndingWidth;
	Color		m_HealingBeamColor;
	string_t	m_iszHealingBeamStartingParticle;
	string_t	m_iszHealingBeamEndingParticle;
	string_t	m_iszBleedingParticle;
	string_t	m_iszBleedingSound;
	float		m_flLastPainTime;
	string_t	m_ArrayStateSequencesNames[PYLON_STATE_COUNT];
	int			m_ArrayStateSequences[PYLON_STATE_COUNT];
	COutputEvent m_arrayStateChangeOutputs[PYLON_STATE_COUNT];
	bool		m_bCanBeDamagedOnlyWhileHealing;
	PylonState	m_iStateCurrent;
	bool		m_bIsImmune;
	string_t	m_iszHealingBeamTraceTargetNameFilter;
};

//-----------------------------------------------------------------------------
// Shield controller
//-----------------------------------------------------------------------------
#define XEN_SHIELD_MAX_PYLONS	16
#define XEN_SHIELD_MAX_VALUES	16

class CXenShieldPanel;

class CXenShieldController : public CBaseEntity
{
	DECLARE_CLASS( CXenShieldController, CBaseEntity );
	DECLARE_DATADESC();

public:
	CXenShieldController() :
		m_iMaxHealthForPanel( 75 ),
		m_iHealingPointsPerTickForPanel( 4 ),
		m_flHealingTickDeltaForPanel( 0.125f ),
		m_flNextPossibleHealingRequestTime( 0.0f ),
		m_flHealingRequestCooldown( 5.0f ),
		m_flHealthAmountToStartRequestingForHeal( 1.0f ),
		m_iAngularVelocityValuesUsed( 2 ),
		m_iHealthColorsUsed( 2 ),
		m_iPanelsAmount( 1 ),
		m_flIntroDurationMinimumForPanel( 2.5f ),
		m_flIntroDurationMaximumForPanel( 5.0f ),
		m_flIntroPauseDurationMinimumForPanel( 0.5f ),
		m_flIntroPauseDurationMaximumForPanel( 2.5f ),
		m_flDeathDurationForPanel( 1.5f ),
		m_bWasIntroductionEverStarted( false ),
		m_bShouldUsePerPanelColorScheme( false ),
		m_bAlreadyReactedToPylonsLoss( false ),
		m_bDisableImpactEffectsWhilePylonsAreAlive( true )
	{
	}

	virtual void Spawn( void );
	virtual void Precache( void );
	virtual int OnTakeDamage( const CTakeDamageInfo &info );
	virtual void Event_Killed( const CTakeDamageInfo &info );
	virtual void UpdateOnRemove( void );

	Vector ComputePanelColor( float flHealthFraction ) const;
	QAngle ComputeAngularVelocity( float flHealthFraction ) const;
	bool ShouldSupressImpactEffects( void ) const;

	void InputForceDegrade( inputdata_t &inputdata );
	void InputDestoyShieldCompletely( inputdata_t &inputdata );
	void InputStartIntroduction( inputdata_t &inputdata );

	void ShieldControllerThink( void );
	void ShieldIntroductionFinishedThink( void );

private:
	string_t	m_ArrayHealingPylonsNames[XEN_SHIELD_MAX_PYLONS];
	CUtlVector< CHandle< CXenHealingPylon > > m_HealingPylonsList;
	int			m_iMaxHealthForPanel;
	int			m_iHealingPointsPerTickForPanel;
	float		m_flHealingTickDeltaForPanel;
	CUtlVector< CHandle< CXenShieldPanel > > m_ShieldPanelsList;
	float		m_flNextPossibleHealingRequestTime;
	float		m_flHealingRequestCooldown;
	// A fraction (0 to 1), although the key is called "hp_amount_to_request_heal". 1 asks even at full health.
	float		m_flHealthAmountToStartRequestingForHeal;
	COutputEvent m_OnShieldDegraded;
	COutputEvent m_OnShieldRemoved;
	COutputEvent m_OnShieldPanelDestroyed;
	COutputEvent m_OnShieldIntroductionFinished;
	// Spin and colour by health: value 01 at 0 health, the last used one at full health, blended in between.
	QAngle		m_ArrayAngularVelocityValues[XEN_SHIELD_MAX_VALUES];
	int			m_iAngularVelocityValuesUsed;
	Vector		m_ArrayHealthColors[XEN_SHIELD_MAX_VALUES];
	int			m_iHealthColorsUsed;
	string_t	m_iszPanelModelNameTemplate;
	int			m_iPanelsAmount;
	float		m_flIntroDurationMinimumForPanel;
	float		m_flIntroDurationMaximumForPanel;
	float		m_flIntroPauseDurationMinimumForPanel;
	float		m_flIntroPauseDurationMaximumForPanel;
	float		m_flDeathDurationForPanel;
	bool		m_bWasIntroductionEverStarted;
	bool		m_bShouldUsePerPanelColorScheme;
	CHandle< CParticleSystem > m_hImmunityParticleSystem;
	bool		m_bAlreadyReactedToPylonsLoss;
	bool		m_bDisableImpactEffectsWhilePylonsAreAlive;
};

//-----------------------------------------------------------------------------
// Shield panel
//-----------------------------------------------------------------------------
class CXenShieldPanel : public CBaseAnimating
{
	DECLARE_CLASS( CXenShieldPanel, CBaseAnimating );
	DECLARE_DATADESC();

public:
	CXenShieldPanel()
	{
		m_flLastHealingContextThinkTime = 0.0f;
		m_flTimeOfIntroToHappen = 0.0f;
		m_flTimeOfDeathHappened = 0.0f;
		m_flIntroDuration = 4.0f;
		m_flDeathDuration = 1.5f;
		m_iHealingPointsPerTick = 4;
		m_flHealingTickDelta = 0.125f;
		m_uRedColor = 255;
		m_uGreenColor = 255;
		m_uBlueColor = 255;
		m_flLastPainTime = 0.0f;
	}

	virtual void Spawn( void );
	virtual void Precache( void );
	virtual int OnTakeDamage( const CTakeDamageInfo &info );
	virtual void Event_Killed( const CTakeDamageInfo &info );

	CXenShieldController *GetShieldController( void ) const;
	void SetShieldController( CXenShieldController *pController );
	float GetHealthAmountWithHealing( void ) const;
	float GetDamageMultiplier( void ) const;
#ifdef _MSC_VER
	FORCEINLINE void SetPanelColor( const Vector &vecColor )
	{
		Vector vecNormalizedColor = vecColor;

		float flMax = max( vecNormalizedColor.x, max( vecNormalizedColor.y, vecNormalizedColor.z ) );
		if ( flMax > 1.0f )
		{
			vecNormalizedColor /= flMax;
		}

		vecNormalizedColor.x = Max( 0.0f, vecNormalizedColor.x );
		vecNormalizedColor.y = Max( 0.0f, vecNormalizedColor.y );
		vecNormalizedColor.z = Max( 0.0f, vecNormalizedColor.z );
		vecNormalizedColor *= 255.0f;

		m_uRedColor = vecNormalizedColor.x;
		m_uGreenColor = vecNormalizedColor.y;
		m_uBlueColor = vecNormalizedColor.z;
	}
#else
	void SetPanelColor( const Vector &vecColor );
#endif
	void SetPanelHealingPointsPerTick( int iPoints );
	void SetPanelHealingTickDelta( float flDelta );
	void SetPanelIntroDuration( float flDuration );
	void SetPanelDeathDuration( float flDuration );
	void StartIntroduction( float flDelay );

	void ShieldPanelThink( void );
	void HealingContextThink( void );

private:
	CHandle< CXenShieldController > m_hShieldController;
	float	m_flLastHealingContextThinkTime;
	float	m_flTimeOfIntroToHappen;
	float	m_flTimeOfDeathHappened;
	float	m_flIntroDuration;
	float	m_flDeathDuration;
	int		m_iHealingPointsPerTick;
	float	m_flHealingTickDelta;
	byte	m_uRedColor;
	byte	m_uGreenColor;
	byte	m_uBlueColor;
	float	m_flLastPainTime;
};

BEGIN_SIMPLE_DATADESC( XenPylonHealingRequestData )
	DEFINE_FIELD( flTimeRequested, FIELD_TIME ),
	DEFINE_FIELD( flTimeToStart, FIELD_TIME ),
	DEFINE_FIELD( flTimeToStop, FIELD_TIME ),
	DEFINE_FIELD( hHealingRequester, FIELD_EHANDLE ),
	DEFINE_FIELD( iHealingRequesterAttachmentID, FIELD_INTEGER ),
	DEFINE_FIELD( bIsRequesterAShield, FIELD_BOOLEAN ),
END_DATADESC()

BEGIN_DATADESC( CXenHealingPylon )
	DEFINE_FUNCTION( HealingPylonThink ),
	DEFINE_FUNCTION( InternalStateCodeThink ),
	DEFINE_FUNCTION( InternalAnimateThink ),
	DEFINE_INPUTFUNC( FIELD_STRING, "RequestHealingForEntity", InputRequestHealingForEntity ),
	DEFINE_INPUTFUNC( FIELD_STRING, "NotifyAboutIncomingDanger", InputNotifyAboutIncomingDanger ),
	DEFINE_INPUTFUNC( FIELD_VOID, "EnableImmuneMode", InputEnableImmuneMode ),
	DEFINE_INPUTFUNC( FIELD_VOID, "DisableImmuneMode", InputDisableImmuneMode ),
	DEFINE_OUTPUT( m_arrayStateChangeOutputs[CXenHealingPylon::PYLON_STATE_OPENING], "OnPylonOpening" ),
	DEFINE_OUTPUT( m_arrayStateChangeOutputs[CXenHealingPylon::PYLON_STATE_OPENED], "OnPylonOpened" ),
	DEFINE_OUTPUT( m_arrayStateChangeOutputs[CXenHealingPylon::PYLON_STATE_CLOSING], "OnPylonClosing" ),
	DEFINE_OUTPUT( m_arrayStateChangeOutputs[CXenHealingPylon::PYLON_STATE_CLOSED], "OnPylonClosed" ),
	DEFINE_OUTPUT( m_arrayStateChangeOutputs[CXenHealingPylon::PYLON_STATE_DYING], "OnPylonDying" ),
	DEFINE_OUTPUT( m_arrayStateChangeOutputs[CXenHealingPylon::PYLON_STATE_DIED], "OnPylonDied" ),
	DEFINE_UTLVECTOR( m_HealingRequestsList, FIELD_EMBEDDED ),
	DEFINE_AUTO_ARRAY( m_ArrayStateSequences, FIELD_INTEGER ),
	DEFINE_FIELD( m_flLastPainTime, FIELD_TIME ),
	DEFINE_KEYFIELD( m_flRecoveringFromDangerDuration, FIELD_FLOAT, "danger_recovering_duration" ),
	DEFINE_KEYFIELD( m_iszHealingBeamOriginAttachmentName, FIELD_STRING, "healing_beam_attachment_name" ),
	DEFINE_KEYFIELD( m_flHealingRequestDuration, FIELD_FLOAT, "healing_request_duration" ),
	DEFINE_KEYFIELD( m_iHealingRequestPointsPerTick, FIELD_INTEGER, "healing_request_hp_per_tick" ),
	DEFINE_KEYFIELD( m_flHealingRequestTickDelta, FIELD_FLOAT, "healing_request_tick_delta" ),
	DEFINE_KEYFIELD( m_flHealingBeamSpreadRadius, FIELD_FLOAT, "healing_beam_spread_radius" ),
	DEFINE_KEYFIELD( m_iszHealingBeamSpriteModel, FIELD_STRING, "healing_beam_sprite_model" ),
	DEFINE_KEYFIELD( m_flHealingBeamNoiseAmplitude, FIELD_FLOAT, "healing_beam_noise_amplitude" ),
	DEFINE_KEYFIELD( m_flHealingBeamStartingWidth, FIELD_FLOAT, "healing_beam_starting_width" ),
	DEFINE_KEYFIELD( m_flHealingBeamEndingWidth, FIELD_FLOAT, "healing_beam_ending_width" ),
	DEFINE_KEYFIELD( m_HealingBeamColor, FIELD_COLOR32, "healing_beam_color" ),
	DEFINE_KEYFIELD( m_iszHealingBeamStartingParticle, FIELD_STRING, "healing_beam_starting_pfx" ),
	DEFINE_KEYFIELD( m_iszHealingBeamEndingParticle, FIELD_STRING, "healing_beam_ending_pfx" ),
	DEFINE_KEYFIELD( m_iszBleedingParticle, FIELD_STRING, "bleeding_pfx" ),
	DEFINE_KEYFIELD( m_iszBleedingSound, FIELD_STRING, "bleeding_sfx" ),
	DEFINE_KEYFIELD( m_ArrayStateSequencesNames[CXenHealingPylon::PYLON_STATE_OPENING], FIELD_STRING, "pylon_sequence_opening" ),
	DEFINE_KEYFIELD( m_ArrayStateSequencesNames[CXenHealingPylon::PYLON_STATE_OPENED], FIELD_STRING, "pylon_sequence_opened_idle" ),
	DEFINE_KEYFIELD( m_ArrayStateSequencesNames[CXenHealingPylon::PYLON_STATE_CLOSING], FIELD_STRING, "pylon_sequence_closing" ),
	DEFINE_KEYFIELD( m_ArrayStateSequencesNames[CXenHealingPylon::PYLON_STATE_CLOSED], FIELD_STRING, "pylon_sequence_closed_idle" ),
	DEFINE_KEYFIELD( m_ArrayStateSequencesNames[CXenHealingPylon::PYLON_STATE_DYING], FIELD_STRING, "pylon_sequence_dying" ),
	DEFINE_KEYFIELD( m_ArrayStateSequencesNames[CXenHealingPylon::PYLON_STATE_DIED], FIELD_STRING, "pylon_sequence_died_idle" ),
	DEFINE_KEYFIELD( m_bCanBeDamagedOnlyWhileHealing, FIELD_BOOLEAN, "can_be_damaged_only_healing" ),
	DEFINE_FIELD( m_iStateCurrent, FIELD_INTEGER ),
	DEFINE_FIELD( m_bIsImmune, FIELD_BOOLEAN ),
	DEFINE_KEYFIELD( m_iszHealingBeamTraceTargetNameFilter, FIELD_STRING, "trace_targetname_filter" ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( misc_xen_healing_pylon, CXenHealingPylon );

BEGIN_DATADESC( CXenShieldController )
	DEFINE_FUNCTION( ShieldControllerThink ),
	DEFINE_FUNCTION( ShieldIntroductionFinishedThink ),
	DEFINE_INPUTFUNC( FIELD_VOID, "ForceDegrade", InputForceDegrade ),
	DEFINE_INPUTFUNC( FIELD_VOID, "DestoyShieldCompletely", InputDestoyShieldCompletely ),
	DEFINE_INPUTFUNC( FIELD_VOID, "StartIntroduction", InputStartIntroduction ),
	DEFINE_OUTPUT( m_OnShieldDegraded, "OnShieldDegraded" ),
	DEFINE_OUTPUT( m_OnShieldRemoved, "OnShieldRemoved" ),
	DEFINE_OUTPUT( m_OnShieldPanelDestroyed, "OnShieldPanelDestroyed" ),
	DEFINE_OUTPUT( m_OnShieldIntroductionFinished, "OnShieldIntroductionFinished" ),
	DEFINE_KEYFIELD( m_ArrayHealingPylonsNames[0], FIELD_STRING, "pylon01" ),
	DEFINE_KEYFIELD( m_ArrayHealingPylonsNames[1], FIELD_STRING, "pylon02" ),
	DEFINE_KEYFIELD( m_ArrayHealingPylonsNames[2], FIELD_STRING, "pylon03" ),
	DEFINE_KEYFIELD( m_ArrayHealingPylonsNames[3], FIELD_STRING, "pylon04" ),
	DEFINE_KEYFIELD( m_ArrayHealingPylonsNames[4], FIELD_STRING, "pylon05" ),
	DEFINE_KEYFIELD( m_ArrayHealingPylonsNames[5], FIELD_STRING, "pylon06" ),
	DEFINE_KEYFIELD( m_ArrayHealingPylonsNames[6], FIELD_STRING, "pylon07" ),
	DEFINE_KEYFIELD( m_ArrayHealingPylonsNames[7], FIELD_STRING, "pylon08" ),
	DEFINE_KEYFIELD( m_ArrayHealingPylonsNames[8], FIELD_STRING, "pylon09" ),
	DEFINE_KEYFIELD( m_ArrayHealingPylonsNames[9], FIELD_STRING, "pylon10" ),
	DEFINE_KEYFIELD( m_ArrayHealingPylonsNames[10], FIELD_STRING, "pylon11" ),
	DEFINE_KEYFIELD( m_ArrayHealingPylonsNames[11], FIELD_STRING, "pylon12" ),
	DEFINE_KEYFIELD( m_ArrayHealingPylonsNames[12], FIELD_STRING, "pylon13" ),
	DEFINE_KEYFIELD( m_ArrayHealingPylonsNames[13], FIELD_STRING, "pylon14" ),
	DEFINE_KEYFIELD( m_ArrayHealingPylonsNames[14], FIELD_STRING, "pylon15" ),
	DEFINE_KEYFIELD( m_ArrayHealingPylonsNames[15], FIELD_STRING, "pylon16" ),
	DEFINE_KEYFIELD( m_iMaxHealthForPanel, FIELD_INTEGER, "max_health_for_panel" ),
	DEFINE_KEYFIELD( m_iHealingPointsPerTickForPanel, FIELD_INTEGER, "healing_per_tick_for_panel" ),
	DEFINE_KEYFIELD( m_flHealingTickDeltaForPanel, FIELD_FLOAT, "healing_tick_delta_for_panel" ),
	DEFINE_KEYFIELD( m_flHealingRequestCooldown, FIELD_FLOAT, "healing_request_cooldown" ),
	DEFINE_KEYFIELD( m_flHealthAmountToStartRequestingForHeal, FIELD_FLOAT, "hp_amount_to_request_heal" ),
	DEFINE_KEYFIELD( m_ArrayAngularVelocityValues[0], FIELD_VECTOR, "angular_velocity_value01" ),
	DEFINE_KEYFIELD( m_ArrayAngularVelocityValues[1], FIELD_VECTOR, "angular_velocity_value02" ),
	DEFINE_KEYFIELD( m_ArrayAngularVelocityValues[2], FIELD_VECTOR, "angular_velocity_value03" ),
	DEFINE_KEYFIELD( m_ArrayAngularVelocityValues[3], FIELD_VECTOR, "angular_velocity_value04" ),
	DEFINE_KEYFIELD( m_ArrayAngularVelocityValues[4], FIELD_VECTOR, "angular_velocity_value05" ),
	DEFINE_KEYFIELD( m_ArrayAngularVelocityValues[5], FIELD_VECTOR, "angular_velocity_value06" ),
	DEFINE_KEYFIELD( m_ArrayAngularVelocityValues[6], FIELD_VECTOR, "angular_velocity_value07" ),
	DEFINE_KEYFIELD( m_ArrayAngularVelocityValues[7], FIELD_VECTOR, "angular_velocity_value08" ),
	DEFINE_KEYFIELD( m_ArrayAngularVelocityValues[8], FIELD_VECTOR, "angular_velocity_value09" ),
	DEFINE_KEYFIELD( m_ArrayAngularVelocityValues[9], FIELD_VECTOR, "angular_velocity_value10" ),
	DEFINE_KEYFIELD( m_ArrayAngularVelocityValues[10], FIELD_VECTOR, "angular_velocity_value11" ),
	DEFINE_KEYFIELD( m_ArrayAngularVelocityValues[11], FIELD_VECTOR, "angular_velocity_value12" ),
	DEFINE_KEYFIELD( m_ArrayAngularVelocityValues[12], FIELD_VECTOR, "angular_velocity_value13" ),
	DEFINE_KEYFIELD( m_ArrayAngularVelocityValues[13], FIELD_VECTOR, "angular_velocity_value14" ),
	DEFINE_KEYFIELD( m_ArrayAngularVelocityValues[14], FIELD_VECTOR, "angular_velocity_value15" ),
	DEFINE_KEYFIELD( m_ArrayAngularVelocityValues[15], FIELD_VECTOR, "angular_velocity_value16" ),
	DEFINE_KEYFIELD( m_iAngularVelocityValuesUsed, FIELD_INTEGER, "angular_velocity_values_used" ),
	DEFINE_KEYFIELD( m_ArrayHealthColors[0], FIELD_VECTOR, "health_color01" ),
	DEFINE_KEYFIELD( m_ArrayHealthColors[1], FIELD_VECTOR, "health_color02" ),
	DEFINE_KEYFIELD( m_ArrayHealthColors[2], FIELD_VECTOR, "health_color03" ),
	DEFINE_KEYFIELD( m_ArrayHealthColors[3], FIELD_VECTOR, "health_color04" ),
	DEFINE_KEYFIELD( m_ArrayHealthColors[4], FIELD_VECTOR, "health_color05" ),
	DEFINE_KEYFIELD( m_ArrayHealthColors[5], FIELD_VECTOR, "health_color06" ),
	DEFINE_KEYFIELD( m_ArrayHealthColors[6], FIELD_VECTOR, "health_color07" ),
	DEFINE_KEYFIELD( m_ArrayHealthColors[7], FIELD_VECTOR, "health_color08" ),
	DEFINE_KEYFIELD( m_ArrayHealthColors[8], FIELD_VECTOR, "health_color09" ),
	DEFINE_KEYFIELD( m_ArrayHealthColors[9], FIELD_VECTOR, "health_color10" ),
	DEFINE_KEYFIELD( m_ArrayHealthColors[10], FIELD_VECTOR, "health_color11" ),
	DEFINE_KEYFIELD( m_ArrayHealthColors[11], FIELD_VECTOR, "health_color12" ),
	DEFINE_KEYFIELD( m_ArrayHealthColors[12], FIELD_VECTOR, "health_color13" ),
	DEFINE_KEYFIELD( m_ArrayHealthColors[13], FIELD_VECTOR, "health_color14" ),
	DEFINE_KEYFIELD( m_ArrayHealthColors[14], FIELD_VECTOR, "health_color15" ),
	DEFINE_KEYFIELD( m_ArrayHealthColors[15], FIELD_VECTOR, "health_color16" ),
	DEFINE_KEYFIELD( m_iHealthColorsUsed, FIELD_INTEGER, "health_colors_used" ),
	DEFINE_KEYFIELD( m_iszPanelModelNameTemplate, FIELD_STRING, "panel_modelname_template" ),
	DEFINE_KEYFIELD( m_iPanelsAmount, FIELD_INTEGER, "panels_amount" ),
	DEFINE_UTLVECTOR( m_HealingPylonsList, FIELD_EHANDLE ),
	DEFINE_UTLVECTOR( m_ShieldPanelsList, FIELD_EHANDLE ),
	DEFINE_FIELD( m_flNextPossibleHealingRequestTime, FIELD_TIME ),
	DEFINE_KEYFIELD( m_flIntroDurationMinimumForPanel, FIELD_FLOAT, "intro_for_panel_minimum" ),
	DEFINE_KEYFIELD( m_flIntroDurationMaximumForPanel, FIELD_FLOAT, "intro_for_panel_maximum" ),
	DEFINE_KEYFIELD( m_flIntroPauseDurationMinimumForPanel, FIELD_FLOAT, "pause_for_panel_minimum" ),
	DEFINE_KEYFIELD( m_flIntroPauseDurationMaximumForPanel, FIELD_FLOAT, "pause_for_panel_maximum" ),
	DEFINE_KEYFIELD( m_flDeathDurationForPanel, FIELD_FLOAT, "death_for_panel" ),
	DEFINE_FIELD( m_bWasIntroductionEverStarted, FIELD_BOOLEAN ),
	DEFINE_KEYFIELD( m_bShouldUsePerPanelColorScheme, FIELD_BOOLEAN, "per_panel_color_scheme" ),
	DEFINE_FIELD( m_hImmunityParticleSystem, FIELD_EHANDLE ),
	DEFINE_FIELD( m_bAlreadyReactedToPylonsLoss, FIELD_BOOLEAN ),
	DEFINE_KEYFIELD( m_bDisableImpactEffectsWhilePylonsAreAlive, FIELD_BOOLEAN, "no_impact_on_alive_pylons" ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( misc_xen_shield, CXenShieldController );

BEGIN_DATADESC( CXenShieldPanel )
	DEFINE_FUNCTION( ShieldPanelThink ),
	DEFINE_FUNCTION( HealingContextThink ),
	DEFINE_FIELD( m_hShieldController, FIELD_EHANDLE ),
	DEFINE_FIELD( m_flLastHealingContextThinkTime, FIELD_TIME ),
	DEFINE_FIELD( m_flTimeOfIntroToHappen, FIELD_TIME ),
	DEFINE_FIELD( m_flTimeOfDeathHappened, FIELD_TIME ),
	DEFINE_FIELD( m_flIntroDuration, FIELD_FLOAT ),
	DEFINE_FIELD( m_flDeathDuration, FIELD_FLOAT ),
	DEFINE_FIELD( m_iHealingPointsPerTick, FIELD_INTEGER ),
	DEFINE_FIELD( m_flHealingTickDelta, FIELD_FLOAT ),
	DEFINE_FIELD( m_uRedColor, FIELD_CHARACTER ),
	DEFINE_FIELD( m_uGreenColor, FIELD_CHARACTER ),
	DEFINE_FIELD( m_uBlueColor, FIELD_CHARACTER ),
	DEFINE_FIELD( m_flLastPainTime, FIELD_TIME ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( misc_xen_shield_panel, CXenShieldPanel );

//=============================================================================
// CXenHealingPylon
//=============================================================================

//-----------------------------------------------------------------------------
void CXenHealingPylon::Precache( void )
{
	if ( GetModelName() == NULL_STRING )
	{
		SetModelName( MAKE_STRING( "models/props_xen/xen_charger_crystal.mdl" ) );
	}

	if ( m_iszHealingBeamSpriteModel == NULL_STRING )
	{
		m_iszHealingBeamSpriteModel = MAKE_STRING( "sprites/rollermine_shock.vmt" );
	}

	if ( m_iszHealingBeamStartingParticle == NULL_STRING )
	{
		m_iszHealingBeamStartingParticle = MAKE_STRING( "gloun_zap" );
	}

	if ( m_iszHealingBeamEndingParticle == NULL_STRING )
	{
		m_iszHealingBeamEndingParticle = MAKE_STRING( "gloun_zap" );
	}

	if ( m_iszBleedingParticle == NULL_STRING )
	{
		m_iszBleedingParticle = MAKE_STRING( "pylon_shield_damage" );
	}

	if ( m_iszBleedingSound == NULL_STRING )
	{
		m_iszBleedingSound = MAKE_STRING( "sfx.xen.object.crystaldamage" );
	}

	PropBreakablePrecacheAll( GetModelName() );

	PrecacheModel( STRING( m_iszHealingBeamSpriteModel ) );
	PrecacheParticleSystem( STRING( m_iszHealingBeamStartingParticle ) );
	PrecacheParticleSystem( STRING( m_iszHealingBeamEndingParticle ) );
	PrecacheParticleSystem( STRING( m_iszBleedingParticle ) );
	PrecacheScriptSound( STRING( m_iszBleedingSound ) );
}

//-----------------------------------------------------------------------------
void CXenHealingPylon::Spawn( void )
{
	const float flCurTime = gpGlobals->curtime;
	const float flTickInterval = gpGlobals->interval_per_tick;

	Precache();
	SetModel( STRING( GetModelName() ) );

	SetAnimatedEveryTick( true );
	SetSimulatedEveryTick( true );

	SetSolid( SOLID_BBOX );
	SetSolidFlags( FSOLID_NOT_STANDABLE | FSOLID_NOT_MOVEABLE );
	SetMoveType( MOVETYPE_NONE );
	CollisionProp()->SetSurroundingBoundsType( USE_HITBOXES );

	if ( GetMaxHealth() == 0 )
	{
		SetMaxHealth( 200 );
	}

	SetHealth( GetMaxHealth() );
	SetEFlags( EFL_NO_DAMAGE_FORCES );

	m_iHealingBeamOriginAttachment = LookupAttachment( STRING( m_iszHealingBeamOriginAttachmentName ) );

	for ( int i = 0; i < PYLON_STATE_COUNT; i++ )
	{
		m_ArrayStateSequences[i] = LookupSequence( STRING( m_ArrayStateSequencesNames[i] ) );
	}

	SetThink( &CXenHealingPylon::HealingPylonThink );
	SetNextThink( TICK_NEVER_THINK );

	GotoState( PYLON_STATE_CLOSED );

	SetContextThink( &CXenHealingPylon::InternalStateCodeThink, flCurTime + flTickInterval, "InternalStateCode" );
	SetContextThink( &CXenHealingPylon::InternalAnimateThink, flCurTime + flTickInterval, "InternalAnimate" );

	BaseClass::Spawn();
}

//-----------------------------------------------------------------------------
void CXenHealingPylon::TraceAttack( const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr, CDmgAccumulator *pAccumulator )
{
	CTakeDamageInfo newInfo = info;

	// Parts of the model with this hitbox flag are armoured, shots at them do nothing.
	bool bSpecial = ( ptr->hitgroup & HITGROUP_SPECIAL_FLAG ) != 0;
	if ( bSpecial || m_bIsImmune )
	{
		newInfo = CTakeDamageInfo( this, this, 0.0f, DMG_GENERIC );
	}
	else
	{
		QAngle angDir;
		VectorAngles( vecDir, angDir );

		const float flCurTime = gpGlobals->curtime;
		if ( m_flLastPainTime + 0.09375f <= flCurTime )
		{
			DispatchParticleEffect( STRING( m_iszBleedingParticle ), newInfo.GetDamagePosition(), angDir );
			EmitSound( STRING( m_iszBleedingSound ) );
			m_flLastPainTime = flCurTime;
		}
	}

	BaseClass::TraceAttack( newInfo, vecDir, ptr, pAccumulator );
}

//-----------------------------------------------------------------------------
int CXenHealingPylon::OnTakeDamage( const CTakeDamageInfo &info )
{
	if ( m_bIsImmune )
		return 0;

	return BaseClass::OnTakeDamage( info );
}

//-----------------------------------------------------------------------------
int CXenHealingPylon::TakeHealth( float flHealth, int bitsDamageType )
{
	if ( m_bIsImmune )
		return 0;

	return BaseClass::TakeHealth( flHealth, bitsDamageType );
}

//-----------------------------------------------------------------------------
void CXenHealingPylon::Event_Killed( const CTakeDamageInfo &info )
{
	if ( info.GetAttacker() )
	{
		info.GetAttacker()->Event_KilledOther( this, info );
	}

	GotoState( PYLON_STATE_DYING );
}

//-----------------------------------------------------------------------------
bool CXenHealingPylon::IsItTimeToBeOpened( void ) const
{
	return m_HealingRequestsList.FindPredicate( []( const XenPylonHealingRequestData &request )
	{
		return request.flTimeToStart < gpGlobals->curtime;
	} ) != -1;
}

//-----------------------------------------------------------------------------
void CXenHealingPylon::GotoState( const PylonState &newState )
{
	PylonState prevState = m_iStateCurrent;
	OnEndState( newState );
	m_iStateCurrent = newState;
	OnBeginState( prevState );
}

//-----------------------------------------------------------------------------
void CXenHealingPylon::OnBeginState( const PylonState &prevState )
{
	const float flCurTime = gpGlobals->curtime;
	const float flTickInterval = gpGlobals->interval_per_tick;

	if ( prevState != PYLON_STATE_NONE )
	{
		m_arrayStateChangeOutputs[m_iStateCurrent].FireOutput( this, this );
	}

	SetCycle( 0.0f );
	ResetSequence( m_ArrayStateSequences[m_iStateCurrent] );

	switch ( m_iStateCurrent )
	{
	case PYLON_STATE_DYING:
		m_lifeState = LIFE_DYING;
		break;

	case PYLON_STATE_DIED:
		m_lifeState = LIFE_DEAD;
		break;

	default:
		m_lifeState = LIFE_ALIVE;
		break;
	}

	if ( m_bCanBeDamagedOnlyWhileHealing )
	{
		// Key can_be_damaged_only_healing: closed, and even while still opening, nothing hurts it.
		m_takedamage = ( m_iStateCurrent == PYLON_STATE_OPENED ) ? DAMAGE_YES : DAMAGE_NO;
	}
	else
	{
		m_takedamage = IsAlive() ? DAMAGE_YES : DAMAGE_NO;
	}

	SetNextThink( ( m_iStateCurrent == PYLON_STATE_OPENED ) ? flCurTime + flTickInterval : TICK_NEVER_THINK );

	if ( m_lifeState == LIFE_DEAD )
	{
		UTIL_Remove( this );
	}
}

//-----------------------------------------------------------------------------
void CXenHealingPylon::OnEndState( const PylonState &newState )
{
	if ( m_iStateCurrent == PYLON_STATE_OPENING )
	{
		FOR_EACH_VEC_BACK( m_HealingRequestsList, i )
		{
			XenPylonHealingRequestData &request = m_HealingRequestsList[i];
			float flDuration = SequenceDuration( m_ArrayStateSequences[PYLON_STATE_OPENING] );
			request.flTimeToStop += flDuration;
			request.flTimeToStop += Max( 0.0f, request.flTimeToStart - request.flTimeRequested );
		}
	}
}

//-----------------------------------------------------------------------------
void CXenHealingPylon::InternalStateCodeThink( void )
{
	SetContextThink( &CXenHealingPylon::InternalStateCodeThink, gpGlobals->curtime + gpGlobals->interval_per_tick, "InternalStateCode" );

	if ( m_iStateCurrent == PYLON_STATE_CLOSED )
	{
		if ( IsItTimeToBeOpened() )
		{
			GotoState( PYLON_STATE_OPENING );
			return;
		}
	}

	if ( m_iStateCurrent == PYLON_STATE_DYING )
	{
		float flFade = Clamp( 1.0f - GetCycle(), 0.0f, 1.0f );
		flFade *= flFade;
		SetRenderMode( kRenderTransColor );
		SetRenderColorA( flFade * 255.0f );
	}

	if ( !IsSequenceFinished() )
		return;

	switch ( m_iStateCurrent )
	{
	case PYLON_STATE_CLOSING:
		GotoState( PYLON_STATE_CLOSED );
		break;

	case PYLON_STATE_DYING:
		GotoState( PYLON_STATE_DIED );
		break;

	case PYLON_STATE_OPENING:
		GotoState( PYLON_STATE_OPENED );
		break;

	default:
		break;
	}
}

//-----------------------------------------------------------------------------
void CXenHealingPylon::InternalAnimateThink( void )
{
	SetContextThink( &CXenHealingPylon::InternalAnimateThink, gpGlobals->curtime + gpGlobals->interval_per_tick, "InternalAnimate" );
	StudioFrameAdvance();
	CollisionProp()->MarkSurroundingBoundsDirty();
}

//-----------------------------------------------------------------------------
void CXenHealingPylon::HealingPylonThink( void )
{
	const float flCurTime = gpGlobals->curtime;

	if ( !IsItTimeToBeOpened() )
	{
		GotoState( PYLON_STATE_CLOSING );
		return;
	}

	Vector vecBeamOrigin;
	QAngle angBeamOrigin;
	if ( !GetAttachment( m_iHealingBeamOriginAttachment, vecBeamOrigin, angBeamOrigin ) )
	{
		vecBeamOrigin = GetAbsOrigin();
	}

	FOR_EACH_VEC_BACK( m_HealingRequestsList, i )
	{
		XenPylonHealingRequestData &request = m_HealingRequestsList[i];
		CBaseEntity *pRequester = request.hHealingRequester;
		bool bValid = pRequester && !pRequester->IsMarkedForDeletion() && pRequester->IsAlive();
		if ( request.flTimeToStop < flCurTime || !bValid )
		{
			m_HealingRequestsList.Remove( i );
			continue;
		}

		Vector vecTarget = pRequester->GetAbsOrigin();
		bool bGotAttachment = false;
		if ( request.iHealingRequesterAttachmentID != -1 )
		{
			CBaseAnimating *pAnimating = dynamic_cast< CBaseAnimating * >( pRequester );
			if ( pAnimating )
			{
				bGotAttachment = pAnimating->GetAttachment( request.iHealingRequesterAttachmentID, vecTarget, angBeamOrigin );
			}
		}
		if ( !bGotAttachment )
		{
			Vector vecSpread;
			RandomVectorInUnitSphere( &vecSpread );
			vecSpread *= m_flHealingBeamSpreadRadius;
			vecTarget = pRequester->GetAbsOrigin() + vecSpread;
		}

		trace_t tr;
		CTraceFilterTargetName traceFilter( this, COLLISION_GROUP_NONE, STRING( m_iszHealingBeamTraceTargetNameFilter ) );
		if ( !request.bIsRequesterAShield )
		{
			CTraceFilterSkipClassname traceFilterPanels( this, "misc_xen_shield_panel", COLLISION_GROUP_NONE );
			CTraceFilterChain traceFilterChain( &traceFilter, &traceFilterPanels );
			UTIL_TraceLine( vecBeamOrigin, vecTarget, MASK_SHOT | MASK_WATER, &traceFilterChain, &tr );
		}
		else
		{
			UTIL_TraceLine( vecBeamOrigin, vecTarget, MASK_SHOT | MASK_WATER, &traceFilter, &tr );
		}

		CXenShieldPanel *pPanel = dynamic_cast< CXenShieldPanel * >( tr.m_pEnt );
		// Heals only when the beam really gets there. Anything solid in between blocks it, except entities with the
		// name in key "trace_targetname_filter".
		bool bHitPanel = pPanel && pPanel->GetShieldController() == pRequester;
		Vector vecBeamEnd = tr.endpos;
		bool bHitRequester = tr.m_pEnt == pRequester;
		if ( bHitPanel || bHitRequester )
		{
			CBeam *pBeam = CBeam::BeamCreate( STRING( m_iszHealingBeamSpriteModel ), m_flHealingBeamStartingWidth );
			if ( pBeam )
			{
				pBeam->PointsInit( vecBeamOrigin, vecBeamEnd );
				if ( m_iHealingBeamOriginAttachment != -1 )
				{
					pBeam->SetType( BEAM_ENTS );
					pBeam->SetStartEntity( this );
					pBeam->SetStartAttachment( m_iHealingBeamOriginAttachment );
				}

				pBeam->SetNoise( m_flHealingBeamNoiseAmplitude );
				pBeam->LiveForTime( m_flHealingRequestTickDelta );
				pBeam->SetWidth( m_flHealingBeamStartingWidth );
				pBeam->SetEndWidth( m_flHealingBeamEndingWidth );
				pBeam->SetBrightness( m_HealingBeamColor.a() );
				pBeam->SetColor( m_HealingBeamColor.r(), m_HealingBeamColor.g(), m_HealingBeamColor.b() );
				pBeam->RelinkBeam();

				DispatchParticleEffect( STRING( m_iszHealingBeamStartingParticle ), vecBeamOrigin, vec3_angle, this );
				DispatchParticleEffect( STRING( m_iszHealingBeamEndingParticle ), vecBeamEnd, vec3_angle, this );
			}

			pRequester->SetHealth( Min( pRequester->GetMaxHealth(), m_iHealingRequestPointsPerTick + pRequester->GetHealth() ) );
		}
	}

	SetNextThink( flCurTime + m_flHealingRequestTickDelta );
}

//-----------------------------------------------------------------------------
// Asking again while a request is running adds to its time.
void CXenHealingPylon::RequestHealingForEntity( CBaseEntity *pEntity, int iAttachmentID )
{
	if ( !IsAlive() || !pEntity || pEntity->IsMarkedForDeletion() || !pEntity->IsAlive() )
		return;

	const float flCurTime = gpGlobals->curtime;

	int iIndex = m_HealingRequestsList.FindPredicate( [pEntity]( const XenPylonHealingRequestData &request )
	{
		return request.hHealingRequester == pEntity;
	} );

	if ( iIndex != -1 )
	{
		m_HealingRequestsList[iIndex].flTimeToStop += m_flHealingRequestDuration;
		return;
	}

	const bool bIsShield = dynamic_cast< CXenShieldController * >( pEntity ) != NULL;
	XenPylonHealingRequestData request = {
		flCurTime,
		Max( flCurTime, m_flDangerRecoveryTime ),
		flCurTime + m_flHealingRequestDuration,
		pEntity,
		iAttachmentID,
		bIsShield
	};
	m_HealingRequestsList.AddToTail( request );
}

//-----------------------------------------------------------------------------
// Parameter: the name of the entity, or "name attachment : attachmentname" to aim the beam at an attachment.
void CXenHealingPylon::InputRequestHealingForEntity( inputdata_t &inputdata )
{
	string_t iszInput = inputdata.value.StringID();
	if ( iszInput == NULL_STRING )
		return;

	char szToken[1024];
	char szEntityName[1024] = "";
	char szAttachmentName[1024] = "";

	const char *pszInput = engine->ParseFile( STRING( iszInput ), szToken, sizeof( szToken ) );
	V_strncpy( szEntityName, szToken, sizeof( szEntityName ) );

	pszInput = engine->ParseFile( pszInput, szToken, sizeof( szToken ) );
	if ( !V_stricmp( "attachment", szToken ) )
	{
		pszInput = engine->ParseFile( pszInput, szToken, sizeof( szToken ) );
		V_stricmp( szToken, ":" );
		pszInput = engine->ParseFile( pszInput, szToken, sizeof( szToken ) );
		V_strncpy( szAttachmentName, szToken, sizeof( szAttachmentName ) );
	}

	CBaseEntity *pEntity = NULL;
	do
	{
		pEntity = gEntList.FindEntityByName( pEntity, szEntityName, this, inputdata.pActivator, inputdata.pCaller );
		CBaseAnimating *pAnimating = dynamic_cast< CBaseAnimating * >( pEntity );
		if ( pAnimating )
		{
			RequestHealingForEntity( pAnimating, pAnimating->LookupAttachment( szAttachmentName ) );
		}
		else
		{
			RequestHealingForEntity( pEntity, -1 );
		}
	}
	while ( pEntity );
}

//-----------------------------------------------------------------------------
// Drops all requests, closes, and starts nothing new for danger_recovering_duration (2.5 s). The parameter is not used.
void CXenHealingPylon::InputNotifyAboutIncomingDanger( inputdata_t &inputdata )
{
	const float flCurTime = gpGlobals->curtime;
	m_HealingRequestsList.RemoveAll();
	m_flDangerRecoveryTime = flCurTime + m_flRecoveringFromDangerDuration;
}

//-----------------------------------------------------------------------------
void CXenHealingPylon::InputEnableImmuneMode( inputdata_t &inputdata )
{
	m_bIsImmune = true;
}

//-----------------------------------------------------------------------------
void CXenHealingPylon::InputDisableImmuneMode( inputdata_t &inputdata )
{
	m_bIsImmune = false;
}

//=============================================================================
// CXenShieldController
//=============================================================================

//-----------------------------------------------------------------------------
void CXenShieldController::Precache( void )
{
	char szModelName[1024] = "";

	if ( m_iszPanelModelNameTemplate == NULL_STRING )
	{
		// Without a model template from the map, panels_amount is ignored. One model per panel, numbered from 000.
		m_iszPanelModelNameTemplate = MAKE_STRING( "models/xenians/shield/pentagonal.hexecontahedron/nihilanth/panel.%03d.mdl" );
		m_iPanelsAmount = 60;
	}

	for ( int i = 0; i < m_iPanelsAmount; i++ )
	{
		V_snprintf( szModelName, sizeof( szModelName ) - 1, STRING( m_iszPanelModelNameTemplate ), i );
		PrecacheModel( szModelName );
	}
}

//-----------------------------------------------------------------------------
void CXenShieldController::Spawn( void )
{
	const float flCurTime = gpGlobals->curtime;
	const float flTickInterval = gpGlobals->interval_per_tick;

	Precache();

	char szModelName[1024] = "";
	Vector vecOrigin = GetAbsOrigin();
	QAngle angAngles = GetAbsAngles();

	for ( int i = 0; i < m_iPanelsAmount; i++ )
	{
		V_snprintf( szModelName, sizeof( szModelName ) - 1, STRING( m_iszPanelModelNameTemplate ), i );

		CXenShieldPanel *pPanel = dynamic_cast< CXenShieldPanel * >( CreateEntityByName( "misc_xen_shield_panel" ) );
		pPanel->SetModelName( AllocPooledString( szModelName ) );
		pPanel->SetAbsOrigin( vecOrigin );
		pPanel->SetAbsAngles( angAngles );
		pPanel->SetMaxHealth( m_iMaxHealthForPanel );
		pPanel->SetPanelHealingPointsPerTick( m_iHealingPointsPerTickForPanel );
		pPanel->SetPanelHealingTickDelta( m_flHealingTickDeltaForPanel );
		DispatchSpawn( pPanel );
		pPanel->Activate();
		pPanel->SetShieldController( this );
		pPanel->SetPanelIntroDuration( RandomFloat( m_flIntroDurationMinimumForPanel, m_flIntroDurationMaximumForPanel ) );
		pPanel->SetPanelDeathDuration( m_flDeathDurationForPanel );
		m_ShieldPanelsList.AddToTail( pPanel );
	}

	SetSolid( SOLID_NONE );
	SetMoveType( MOVETYPE_FLY );
	SetCollisionGroup( BMSCOLLISION_GROUP_NIHILANTH );

	if ( GetMaxHealth() == 0 )
	{
		SetMaxHealth( 3500 );
	}

	SetHealth( GetMaxHealth() );
	m_takedamage = DAMAGE_YES;
	SetEFlags( EFL_NO_DAMAGE_FORCES );

	SetThink( &CXenShieldController::ShieldControllerThink );
	SetNextThink( flCurTime + flTickInterval );

	for ( int i = 0; i < XEN_SHIELD_MAX_PYLONS; i++ )
	{
		// Looked up once, here: a pylon that spawns later doesn't count.
		if ( m_ArrayHealingPylonsNames[i] == NULL_STRING )
			continue;

		CBaseEntity *pEntity = NULL;
		do
		{
			pEntity = gEntList.FindEntityByName( pEntity, m_ArrayHealingPylonsNames[i] );
			CXenHealingPylon *pPylon = dynamic_cast< CXenHealingPylon * >( pEntity );
			if ( pPylon )
			{
				m_HealingPylonsList.AddToTail( pPylon );
			}
		} while ( pEntity );
	}
}

//-----------------------------------------------------------------------------
int CXenShieldController::OnTakeDamage( const CTakeDamageInfo &info )
{
	if ( !IsAlive() )
		return 0;

	m_iHealth = Max( 0, m_iHealth - (int)info.GetDamage() );

	// A living pylon keeps it from breaking, whatever the damage.
	if ( m_iHealth <= 0 && m_HealingPylonsList.IsEmpty() )
	{
		Event_Killed( info );
		return 0;
	}

	return 1;
}

//-----------------------------------------------------------------------------
void CXenShieldController::Event_Killed( const CTakeDamageInfo &info )
{
	CBaseEntity *pAttacker = info.GetAttacker();
	if ( pAttacker )
	{
		pAttacker->Event_KilledOther( this, info );
	}

	m_takedamage = DAMAGE_NO;
	m_lifeState = LIFE_DYING;

	m_OnShieldDegraded.FireOutput( this, this );

	FOR_EACH_VEC_BACK( m_ShieldPanelsList, i )
	{
		CXenShieldPanel *pPanel = m_ShieldPanelsList[i];
		if ( !pPanel && pPanel->IsMarkedForDeletion() )
			continue;

		pPanel->SetPanelHealingPointsPerTick( 0 );
		pPanel->SetPanelHealingTickDelta( 1.25f );
	}
}

//-----------------------------------------------------------------------------
void CXenShieldController::UpdateOnRemove( void )
{
	m_OnShieldRemoved.FireOutput( this, this );
}

//-----------------------------------------------------------------------------
Vector CXenShieldController::ComputePanelColor( float flHealthFraction ) const
{
	const unsigned int nSegments = Clamp( m_iHealthColorsUsed, 2, XEN_SHIELD_MAX_VALUES ) - 1;
	const float flSegments = (float)nSegments;
	const float flSegmentSize = 1.0f / flSegments;

	const unsigned int iNext = Max( 1u, (unsigned int)ceil( flSegments * flHealthFraction ) );
	const float flLerp = Clamp( 1.0f - ( (float)iNext * flSegmentSize - flHealthFraction ) * flSegments, 0.0f, 1.0f );
	return Lerp( flLerp, m_ArrayHealthColors[iNext - 1], m_ArrayHealthColors[iNext] );
}

//-----------------------------------------------------------------------------
FORCEINLINE QAngle CXenShieldController::ComputeAngularVelocity( float flHealthFraction ) const
{
	const unsigned int nSegments = Clamp( m_iAngularVelocityValuesUsed, 2, XEN_SHIELD_MAX_VALUES ) - 1;
	const float flSegments = (float)nSegments;
	const float flSegmentSize = 1.0f / flSegments;

	const unsigned int iNext = Max( 1u, (unsigned int)ceil( flSegments * flHealthFraction ) );
	const float flLerp = Clamp( 1.0f - ( (float)iNext * flSegmentSize - flHealthFraction ) * flSegments, 0.0f, 1.0f );
	return Lerp( flLerp, m_ArrayAngularVelocityValues[iNext - 1], m_ArrayAngularVelocityValues[iNext] );
}

//-----------------------------------------------------------------------------
bool CXenShieldController::ShouldSupressImpactEffects( void ) const
{
	return m_bDisableImpactEffectsWhilePylonsAreAlive && !m_HealingPylonsList.IsEmpty();
}

//-----------------------------------------------------------------------------
// Health to 0. While pylons live that is all, and they heal it up again. DestoyShieldCompletely forgets the pylons
// first, so it always works.
void CXenShieldController::InputForceDegrade( inputdata_t &inputdata )
{
	CTakeDamageInfo info( GetWorldEntity(), GetWorldEntity(), 1449616.0f, DMG_BLAST );
	info.SetDamageForce( Vector( 0.0f, 0.0f, 16.0f ) );
	info.SetDamagePosition( GetAbsOrigin() );

	SetHealth( 0 );
	TakeDamage( info );
}

//-----------------------------------------------------------------------------
void CXenShieldController::InputDestoyShieldCompletely( inputdata_t &inputdata )
{
	m_HealingPylonsList.RemoveAll();

	CTakeDamageInfo info( GetWorldEntity(), GetWorldEntity(), 1449616.0f, DMG_BLAST );
	info.SetDamageForce( Vector( 0.0f, 0.0f, 16.0f ) );
	info.SetDamagePosition( GetAbsOrigin() );

	SetHealth( 0 );
	TakeDamage( info );

	FOR_EACH_VEC_BACK( m_ShieldPanelsList, i )
	{
		CXenShieldPanel *pPanel = m_ShieldPanelsList[i];
		if ( !pPanel || pPanel->IsMarkedForDeletion() )
		{
			m_OnShieldPanelDestroyed.FireOutput( this, this );
			m_ShieldPanelsList.Remove( i );
			continue;
		}

		pPanel->SetHealth( 0 );
		pPanel->TakeDamage( info );
	}
}

//-----------------------------------------------------------------------------
// Fades the panels in. Before this they are invisible and take no damage. Works once.
void CXenShieldController::InputStartIntroduction( inputdata_t &inputdata )
{
	if ( m_bWasIntroductionEverStarted )
		return;

	m_bWasIntroductionEverStarted = true;

	FOR_EACH_VEC_BACK( m_ShieldPanelsList, i )
	{
		CXenShieldPanel *pPanel = m_ShieldPanelsList[i];
		if ( !pPanel || pPanel->IsMarkedForDeletion() )
		{
			m_OnShieldPanelDestroyed.FireOutput( this, this );
			m_ShieldPanelsList.Remove( i );
			continue;
		}

		pPanel->StartIntroduction( RandomFloat( m_flIntroPauseDurationMinimumForPanel, m_flIntroPauseDurationMaximumForPanel ) );
	}

	const float flCurTime = gpGlobals->curtime;
	Vector vecOrigin = GetAbsOrigin();
	QAngle angAngles = GetAbsAngles();

	CParticleSystem *pParticles = dynamic_cast< CParticleSystem * >( CreateEntityByName( "info_particle_system" ) );
	if ( pParticles )
	{
		pParticles->KeyValue( "start_active", "1" );
		pParticles->KeyValue( "flag_as_weather", "0" );
		pParticles->KeyValue( "effect_name", "nihilanth_shield_invulnerable" );
		pParticles->SetAbsOrigin( vecOrigin );
		pParticles->SetAbsAngles( angAngles );
		pParticles->Precache();
		DispatchSpawn( pParticles );
		pParticles->Activate();
		m_hImmunityParticleSystem = pParticles;
	}

	FOR_EACH_VEC_BACK( m_HealingPylonsList, i )
	{
		CXenHealingPylon *pPylon = m_HealingPylonsList[i];
		if ( !pPylon || pPylon->IsMarkedForDeletion() || !pPylon->IsAlive() )
		{
			m_HealingPylonsList.Remove( i );
			continue;
		}

		pPylon->RequestHealingForEntity( this, -1 );
	}

	m_flNextPossibleHealingRequestTime = flCurTime + m_flHealingRequestCooldown;

	SetContextThink( &CXenShieldController::ShieldIntroductionFinishedThink, flCurTime + m_flIntroDurationMaximumForPanel + m_flIntroPauseDurationMaximumForPanel, "IntroductionFinished" );
}

//-----------------------------------------------------------------------------
void CXenShieldController::ShieldIntroductionFinishedThink( void )
{
	m_OnShieldIntroductionFinished.FireOutput( this, this );
	SetContextThink( NULL, TICK_NEVER_THINK, "IntroductionFinished" );
}

//-----------------------------------------------------------------------------
void CXenShieldController::ShieldControllerThink( void )
{
	// Halves all the spin speeds set in the map.
	static ConVar sk_nihi_newshield_rotation_nerf( "sk_nihi_newshield_rotation_nerf", "0.5", FCVAR_GAMEDLL );

	const float flCurTime = gpGlobals->curtime;
	const float flTickInterval = gpGlobals->interval_per_tick;
	const bool bSupressImpactEffects = ShouldSupressImpactEffects();
	const float flHealthFraction = (float)GetHealth() / GetMaxHealth();

	const QAngle angAngularVelocity = ComputeAngularVelocity( flHealthFraction );
	SetLocalAngularVelocity( angAngularVelocity * sk_nihi_newshield_rotation_nerf.GetFloat() );

	Vector vecOrigin = GetAbsOrigin();
	QAngle angAngles = GetAbsAngles();

	Vector vecColor = ComputePanelColor( bSupressImpactEffects ? 1.0f : flHealthFraction );

	FOR_EACH_VEC_BACK( m_ShieldPanelsList, i )
	{
		CXenShieldPanel *pPanel = m_ShieldPanelsList[i];
		if ( pPanel && !pPanel->IsMarkedForDeletion() )
		{
			pPanel->SetAbsOrigin( vecOrigin );
			pPanel->SetAbsAngles( angAngles );

			const float flPanelHealthFraction = (float)pPanel->GetHealth() / pPanel->GetMaxHealth();
			Vector vecPanelColor = ( m_bShouldUsePerPanelColorScheme && !bSupressImpactEffects )
				? ComputePanelColor( flPanelHealthFraction )
				: vecColor;

			pPanel->SetPanelColor( vecPanelColor );
		}
		else
		{
			m_OnShieldPanelDestroyed.FireOutput( this, this );
			m_ShieldPanelsList.Remove( i );
		}
	}

	CParticleSystem *pParticles = m_hImmunityParticleSystem;
	if ( pParticles && !pParticles->IsMarkedForDeletion() )
	{
		pParticles->SetAbsOrigin( vecOrigin );
		pParticles->SetAbsAngles( angAngles );
	}

	const bool bRequestHealing = flHealthFraction <= m_flHealthAmountToStartRequestingForHeal && m_flNextPossibleHealingRequestTime < flCurTime;

	FOR_EACH_VEC_BACK( m_HealingPylonsList, i )
	{
		CXenHealingPylon *pPylon = m_HealingPylonsList[i];
		if ( !pPylon || pPylon->IsMarkedForDeletion() || !pPylon->IsAlive() )
		{
			m_HealingPylonsList.Remove( i );
			continue;
		}

		if ( bRequestHealing )
		{
			pPylon->RequestHealingForEntity( this, -1 );
		}
	}

	if ( bRequestHealing )
	{
		m_flNextPossibleHealingRequestTime = flCurTime + m_flHealingRequestCooldown;
	}

	if ( !m_bAlreadyReactedToPylonsLoss && m_HealingPylonsList.IsEmpty() )
	{
		m_bAlreadyReactedToPylonsLoss = true;

		CParticleSystem *pImmunity = m_hImmunityParticleSystem;
		if ( pImmunity && !pImmunity->IsMarkedForDeletion() )
		{
			pImmunity->StopParticleSystem();
		}

		PrecacheParticleSystem( "nihilanth_shield_fizzle" );
		DispatchParticleEffect( "nihilanth_shield_fizzle", GetAbsOrigin(), GetAbsAngles() );
	}

	SetNextThink( flCurTime + flTickInterval );

	if ( m_ShieldPanelsList.IsEmpty() )
	{
		Remove();
	}
}

//=============================================================================
// CXenShieldPanel
//=============================================================================

//-----------------------------------------------------------------------------
void CXenShieldPanel::Precache( void )
{
	if ( GetModelName() == NULL_STRING )
	{
		SetModelName( MAKE_STRING( "models/xenians/shield/shield.000.mdl" ) );
	}

	PropBreakablePrecacheAll( GetModelName() );

	PrecacheParticleSystem( "nihilanth_shield_damage" );
	PrecacheParticleSystem( "nihilanth_shield_destroy" );
	PrecacheScriptSound( "npc.nihilanth.shield_hit" );
}

//-----------------------------------------------------------------------------
void CXenShieldPanel::Spawn( void )
{
	const float flCurTime = gpGlobals->curtime;
	const float flTickInterval = gpGlobals->interval_per_tick;

	Precache();
	SetModel( STRING( GetModelName() ) );

	SetAnimatedEveryTick( true );
	AddEffects( EF_NOSHADOW | EF_NORECEIVESHADOW );
	SetRenderMode( kRenderTransAlpha );

	IPhysicsObject *pPhysicsObject = VPhysicsInitNormal( SOLID_VPHYSICS, FSOLID_NOT_STANDABLE, true );
	pPhysicsObject->EnableCollisions( false );

	SetCollisionGroup( BMSCOLLISION_GROUP_NIHILANTH );

	if ( GetMaxHealth() == 0 )
	{
		SetMaxHealth( 75 );
	}

	SetHealth( GetMaxHealth() );
	m_takedamage = DAMAGE_YES;
	SetEFlags( EFL_NO_DAMAGE_FORCES );

	SetThink( &CXenShieldPanel::ShieldPanelThink );
	SetNextThink( flCurTime + flTickInterval );
	SetContextThink( &CXenShieldPanel::HealingContextThink, flCurTime, "Healing" );

	BaseClass::Spawn();

	m_flTimeOfIntroToHappen = FLT_MAX;
	m_flIntroDuration = 3.75f;
	m_flDeathDuration = 1.5f;
}

//-----------------------------------------------------------------------------
int CXenShieldPanel::OnTakeDamage( const CTakeDamageInfo &info )
{
	const float flCurTime = gpGlobals->curtime;

	if ( !IsAlive() )
		return 0;
	if ( flCurTime < m_flTimeOfIntroToHappen )
		return 0;

	CTakeDamageInfo newInfo = info;
	// The controller gets the damage multiplied, the panel itself the plain damage. See GetDamageMultiplier.
	newInfo.SetDamage( newInfo.GetDamage() * GetDamageMultiplier() );
	GetShieldController()->TakeDamage( newInfo );

	m_iHealth = Max( 0, m_iHealth - (int)info.GetDamage() );

	if ( m_iHealth <= 0 && !GetShieldController()->IsAlive() )
	{
		DispatchParticleEffect( "nihilanth_shield_destroy", info.GetDamagePosition(), vec3_angle );
		Event_Killed( info );
		return 0;
	}

	if ( m_flLastPainTime + 0.09375f <= flCurTime && !GetShieldController()->ShouldSupressImpactEffects() )
	{
		DispatchParticleEffect( "nihilanth_shield_damage", info.GetDamagePosition(), vec3_angle );
		m_flLastPainTime = flCurTime;
	}

	return 1;
}

//-----------------------------------------------------------------------------
void CXenShieldPanel::Event_Killed( const CTakeDamageInfo &info )
{
	const float flCurTime = gpGlobals->curtime;

	CBaseEntity *pAttacker = info.GetAttacker();
	if ( pAttacker )
	{
		pAttacker->Event_KilledOther( this, info );
	}

	m_takedamage = DAMAGE_NO;
	m_lifeState = LIFE_DYING;
	m_flTimeOfDeathHappened = flCurTime;

	EmitSound( "npc.nihilanth.shield_hit" );
}

//-----------------------------------------------------------------------------
CXenShieldController *CXenShieldPanel::GetShieldController( void ) const
{
	return m_hShieldController;
}

//-----------------------------------------------------------------------------
void CXenShieldPanel::SetShieldController( CXenShieldController *pController )
{
	if ( !pController || pController->IsMarkedForDeletion() )
		return;

	m_hShieldController = pController;
}

//-----------------------------------------------------------------------------
float CXenShieldPanel::GetHealthAmountWithHealing( void ) const
{
	if ( m_lifeState != LIFE_ALIVE )
		return 0.0f;

	float flHealingPoints = Min( 1.0f, ( gpGlobals->curtime - m_flLastHealingContextThinkTime ) / m_flHealingTickDelta ) * m_iHealingPointsPerTick;
	const float flHealth = Min( 1.0f, ( flHealingPoints + m_iHealth ) / GetMaxHealth() );
	return flHealth;
}

//-----------------------------------------------------------------------------
// 1 for a fresh panel up to 4 for one at 0 health: shooting the same panel all the time breaks the shield faster.
// By default a panel has 75 health and gets 32 back per second.
float CXenShieldPanel::GetDamageMultiplier( void ) const
{
	return ( 1.0f - GetHealthAmountWithHealing() ) * 3.0f + 1.0f;
}

#ifndef _MSC_VER
//-----------------------------------------------------------------------------
void CXenShieldPanel::SetPanelColor( const Vector &vecColor )
{
	Vector vecNormalizedColor = vecColor;

	float flMax = vecNormalizedColor.x;
	for ( int i = 1; i < 3; i++ )
		flMax = Max( flMax, vecNormalizedColor[i] );
	if ( flMax > 1.0f )
	{
		vecNormalizedColor /= flMax;
	}

	m_uRedColor = Max( vecNormalizedColor.x, 0.0f ) * 255.0f;
	m_uGreenColor = Max( vecNormalizedColor.y, 0.0f ) * 255.0f;
	m_uBlueColor = Max( vecNormalizedColor.z, 0.0f ) * 255.0f;
}
#endif

//-----------------------------------------------------------------------------
void CXenShieldPanel::SetPanelHealingPointsPerTick( int iPoints )
{
	m_iHealingPointsPerTick = iPoints;
}

//-----------------------------------------------------------------------------
void CXenShieldPanel::SetPanelHealingTickDelta( float flDelta )
{
	m_flHealingTickDelta = flDelta;
}

//-----------------------------------------------------------------------------
void CXenShieldPanel::SetPanelIntroDuration( float flDuration )
{
	m_flIntroDuration = flDuration;
}

//-----------------------------------------------------------------------------
void CXenShieldPanel::SetPanelDeathDuration( float flDuration )
{
	m_flDeathDuration = flDuration;
}

//-----------------------------------------------------------------------------
void CXenShieldPanel::StartIntroduction( float flDelay )
{
	m_flTimeOfIntroToHappen = gpGlobals->curtime + flDelay;
}

//-----------------------------------------------------------------------------
void CXenShieldPanel::HealingContextThink( void )
{
	const float flCurTime = gpGlobals->curtime;

	if ( !IsAlive() )
	{
		SetContextThink( NULL, TICK_NEVER_THINK, "Healing" );
		return;
	}

	SetHealth( Min( GetMaxHealth(), m_iHealingPointsPerTick + m_iHealth ) );
	m_flLastHealingContextThinkTime = flCurTime;
	SetContextThink( &CXenShieldPanel::HealingContextThink, m_flHealingTickDelta + flCurTime, "Healing" );
}

//-----------------------------------------------------------------------------
void CXenShieldPanel::ShieldPanelThink( void )
{
	const float flCurTime = gpGlobals->curtime;
	const float flTickInterval = gpGlobals->interval_per_tick;
	const float flTimeSinceIntro = flCurTime - m_flTimeOfIntroToHappen;
	const float flTimeSinceDeath = flCurTime - m_flTimeOfDeathHappened;

	const float flIntroFraction = Clamp( flTimeSinceIntro / m_flIntroDuration, 0.0009765625f, 1.0f );
	const float flDeathFraction = Clamp( 1.0f - flTimeSinceDeath / m_flDeathDuration, 0.0f, 1.0f );
	const float flAlpha = IsAlive() ? flIntroFraction : flDeathFraction;

	const float flHealth = ( flTimeSinceIntro < m_flIntroDuration ) ? flIntroFraction : GetHealthAmountWithHealing();
	const float flSpeed = ( flTimeSinceIntro < m_flIntroDuration ) ? 8.0f : GetDamageMultiplier();
#ifdef _MSC_VER
	// The weaker the panel, the more and the faster it flickers.
	const float flAmplitude = 1.0f - flHealth;

	const float flWave = sin( flCurTime * 4.0f * flSpeed ) * 0.45f;
	const float flBrightness = ( 0.5f - flWave * flAmplitude ) * flAlpha;
#else
	// The weaker the panel, the more and the faster it flickers.
	const float flAmplitude = flHealth - 1.0f;

	const float flWave = sin( flCurTime * 4.0f * flSpeed ) * 0.45f;
	const float flBrightness = ( flWave * flAmplitude + 0.5f ) * flAlpha;
#endif

	SetRenderColor( m_uRedColor * flBrightness, m_uGreenColor * flBrightness, m_uBlueColor * flBrightness );
	RemoveAllDecals();

	SetNextThink( flCurTime + flTickInterval );

	if ( flAlpha == 0.0f )
	{
		UTIL_Remove( this );
	}
}
