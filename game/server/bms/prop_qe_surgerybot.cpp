//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Questionable Ethics surgery robot: spins its arms, slices whoever
//			touches it and throws sparks, smoke, arcs and blood around
//
//=============================================================================//

#include "cbase.h"
#include "props.h"
#include "bone_setup.h"
#include "physics_bone_follower.h"
#include "soundenvelope.h"
#include "particle_parse.h"
#include "beam_shared.h"
#include "vphysics/constraints.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_prop_surgerybot_force( "sk_prop_surgerybot_force", "500", 0 );
ConVar sk_prop_plr_damage( "sk_prop_plr_damage", "10", 0 );

static const char *pFollowerBoneNames[] =
{
	"bot.body_top_no-rotate",
	"bot.Q1_up_arm",
	"bot.Q1_low_arm",
	"bot.Q2_up_arm",
	"bot.Q2_low_arm",
	"bot.Q3_up_arm",
	"bot.Q3_low_arm",
	"bot.Q4_up_arm",
	"bot.Q4_low_arm",
	"bot.Q4_bone81",
	"bot.Q4_bone85",
	"bot.Q4_bone83",
	"bot.Q3_bone37",
	"bot.Q3_bone36",
	"bot.Q3_bone33",
	"bot.Q2_bone74",
	"bot.Q2_bone76",
	"bot.Q2_bone78",
	"bot.Q1_bone31",
	"bot.Q1_bone30",
	"bot.Q1_bone27",
};

enum SurgeryBotAttachment_t
{
	SURGERYBOT_ATTACH_KNIFE = 0,
	SURGERYBOT_ATTACH_SAW = 4,
	SURGERYBOT_ATTACH_ARC_END = 8,
	SURGERYBOT_ATTACH_ARC_START = 11,
	SURGERYBOT_ATTACH_SPARK = 14,
	SURGERYBOT_ATTACH_COUNT = 23,
};

class CProp_Qe_SurgeryBot : public CBaseAnimating
{
public:
	DECLARE_CLASS( CProp_Qe_SurgeryBot, CBaseAnimating );
	DECLARE_DATADESC();

	virtual void Precache( void )
	{
		PrecacheModel( "sprites/lgtning.vmt" );
		PrecacheParticleSystem( "surgerybot_blood_arm" );
		PrecacheParticleSystem( "surgerybot_blood_saw" );
		PrecacheParticleSystem( "surgerybot_blood_knife" );
		PrecacheParticleSystem( "surgerybot_spark" );
		PrecacheParticleSystem( "surgerybot_ark" );
		PrecacheParticleSystem( "surgerybot_smoke" );
		PrecacheScriptSound( "MedicalRobot.Loop" );
		PrecacheScriptSound( "MedicalRobot.StopLoop" );
		PrecacheScriptSound( "MedicalRobot.Slice" );
		PrecacheScriptSound( "MedicalRobot.Spark" );
		PrecacheModel( "models/props_questionableethics/qe_surgery_bot_main.mdl" );

		BaseClass::Precache();
	}

	virtual void Spawn( void )
	{
		Precache();
		SetModel( "models/props_questionableethics/qe_surgery_bot_main.mdl" );

		AddSolidFlags( FSOLID_NOT_SOLID | FSOLID_TRIGGER );
		AddSolidFlags( FSOLID_CUSTOMRAYTEST | FSOLID_CUSTOMBOXTEST );
		SetMoveType( MOVETYPE_VPHYSICS );
		SetSolid( SOLID_VPHYSICS );
		AddEffects( EF_NOSHADOW );
		SetCollisionGroup( COLLISION_GROUP_INTERACTIVE );
		CreateVPhysics();

		m_nSequenceActive = LookupSequence( "active" );
		m_nSequenceIdle = LookupSequence( "idle" );
		m_nSequenceShutdown = LookupSequence( "shutdown" );
		ResetSequence( m_nSequenceIdle );

		m_hPropWires = dynamic_cast<CDynamicProp *>( CreateEntityByName( "prop_dynamic" ) );
		if ( m_hPropWires )
		{
			m_hPropWires->SetModelName( MAKE_STRING( "models/props_questionableethics/qe_surgery_bot_cables.mdl" ) );
			m_hPropWires->SetAbsAngles( GetAbsAngles() );
			m_hPropWires->SetAbsOrigin( GetAbsOrigin() );
			m_hPropWires->Precache();
			m_hPropWires->SetSolid( SOLID_NONE );
			DispatchSpawn( m_hPropWires );
			m_hPropWires->Activate();
			PhysDisableEntityCollisions( this, m_hPropWires );

			m_nWireSequenceActive = m_hPropWires->LookupSequence( "active" );
			m_nWireSequenceIdle = m_hPropWires->LookupSequence( "idle" );
			m_nWireSequenceShutdown = m_hPropWires->LookupSequence( "shutdown" );
			m_hPropWires->ResetSequence( m_nWireSequenceIdle );
		}

		CPASAttenuationFilter filter( this, "MedicalRobot.Loop" );
		m_sndLoop = CSoundEnvelopeController::GetController().SoundCreate( filter, entindex(), "MedicalRobot.Loop" );
		if ( m_sndLoop )
		{
			CSoundEnvelopeController::GetController().Play( m_sndLoop, 0.0f, 100 );
		}

		m_takedamage = DAMAGE_NO;

		if ( m_bStartActive )
		{
			inputdata_t inputdata;
			InputTurnOn( inputdata );
		}

		SetThink( &CProp_Qe_SurgeryBot::AnimateThink );
		SetNextThink( gpGlobals->curtime + gpGlobals->interval_per_tick );
	}

	virtual bool CreateVPhysics( void )
	{
		if ( m_BoneFollowerManager.GetNumBoneFollowers() <= 0 )
		{
			m_BoneFollowerManager.InitBoneFollowers( this, ARRAYSIZE( pFollowerBoneNames ), pFollowerBoneNames );
			return m_BoneFollowerManager.GetNumBoneFollowers() > 0;
		}

		return true;
	}

	virtual void UpdateOnRemove( void )
	{
		m_BoneFollowerManager.DestroyBoneFollowers();
		BaseClass::UpdateOnRemove();
	}

	virtual void PopulatePoseParameters( void )
	{
		m_nAttachKnife[0] = LookupAttachment( "Q1_knife_blade" );
		m_nAttachKnife[1] = LookupAttachment( "Q2_knife_blade" );
		m_nAttachKnife[2] = LookupAttachment( "Q3_knife_blade" );
		m_nAttachKnife[3] = LookupAttachment( "Q4_knife_blade" );
		m_nAttachSaw[0] = LookupAttachment( "Q1_saw_blade" );
		m_nAttachSaw[1] = LookupAttachment( "Q2_saw_blade" );
		m_nAttachSaw[2] = LookupAttachment( "Q3_saw_blade" );
		m_nAttachSaw[3] = LookupAttachment( "Q4_saw_blade" );
		m_nAttachArcEnd[0] = LookupAttachment( "Arc1_e" );
		m_nAttachArcEnd[1] = LookupAttachment( "Arc2_e" );
		m_nAttachArcEnd[2] = LookupAttachment( "Arc3_e" );
		m_nAttachArcStart[0] = LookupAttachment( "Arc1_s" );
		m_nAttachArcStart[1] = LookupAttachment( "Arc2_s" );
		m_nAttachArcStart[2] = LookupAttachment( "Arc3_s" );
		m_nAttachSpark[0] = LookupAttachment( "Spark2" );
		m_nAttachSpark[1] = LookupAttachment( "Spark3" );
		m_nAttachSpark[2] = LookupAttachment( "Smoke1" );
		m_nAttachSpark[3] = LookupAttachment( "Smoke2" );
		m_nAttachSpark[4] = LookupAttachment( "Smoke3" );
		m_nAttachSpark[5] = LookupAttachment( "Q1_arm_end" );
		m_nAttachSpark[6] = LookupAttachment( "Q2_arm_end" );
		m_nAttachSpark[7] = LookupAttachment( "Q3_arm_end" );
		m_nAttachSpark[8] = LookupAttachment( "Q4_arm_end" );

		BaseClass::PopulatePoseParameters();
	}

	void SurgeryBotTouch( CBaseEntity *pOther )
	{
		Vector vecDir = pOther->GetAbsOrigin() - GetAbsOrigin();
		vecDir.z = 0.0f;

		CTakeDamageInfo info;
		info.SetInflictor( this );
		info.SetAttacker( this );
		info.SetDamageType( DMG_SLASH | DMG_ALWAYSGIB );

		if ( pOther->IsPlayer() )
		{
			info.SetDamage( sk_prop_plr_damage.GetFloat() );

			VectorNormalize( vecDir );
			vecDir *= sk_prop_surgerybot_force.GetFloat();
			vecDir.z += 64.0f;

			pOther->ApplyAbsVelocityImpulse( vecDir );
			SetGroundEntity( NULL );
		}
		else
		{
			info.SetDamage( pOther->GetHealth() );
		}

		info.SetDamageForce( vecDir );
		info.SetDamageForce( pOther->GetAbsOrigin() );

		pOther->TakeDamage( info );
		EmitSound( "MedicalRobot.Slice" );
	}

	void AnimateThink( void )
	{
		StudioFrameAdvance();
		DispatchAnimEvents( this );

		if ( m_hPropWires )
		{
			m_hPropWires->StudioFrameAdvance();
			m_hPropWires->DispatchAnimEvents( this );
		}

		m_BoneFollowerManager.UpdateBoneFollowers( this );

		if ( m_bEffectsActive )
		{
#ifdef _MSC_VER
			UpdateSparks();
			UpdateArcs();
			UpdateSmoke();
			UpdateBlood();
#else
			UpdateEffects();
#endif
		}

		SetNextThink( gpGlobals->curtime + gpGlobals->interval_per_tick );
	}

	void InputTurnOn( inputdata_t &inputdata )
	{
		if ( m_bActive )
			return;

		m_bActive = true;
		SetTouch( &CProp_Qe_SurgeryBot::SurgeryBotTouch );
		ResetSequence( m_nSequenceActive );

		if ( m_sndLoop )
		{
			CSoundEnvelopeController::GetController().SoundChangeVolume( m_sndLoop, 1.0f, 1.0f );
		}

		if ( m_hPropWires )
		{
			m_hPropWires->ResetSequence( m_nWireSequenceActive );
		}
	}

	void InputTurnOff( inputdata_t &inputdata )
	{
		if ( !m_bActive )
			return;

		m_bActive = false;
		SetTouch( NULL );
		ResetSequence( m_nSequenceShutdown );

		if ( m_sndLoop )
		{
			CSoundEnvelopeController::GetController().SoundChangeVolume( m_sndLoop, 0.0f, 1.0f );
		}

		EmitSound( "MedicalRobot.StopLoop" );

		if ( m_hPropWires )
		{
			m_hPropWires->ResetSequence( m_nWireSequenceShutdown );
		}
	}

	void InputToggle( inputdata_t &inputdata )
	{
		if ( m_bActive )
		{
			InputTurnOff( inputdata );
		}
		else if ( !m_bActive )
		{
			InputTurnOn( inputdata );
		}
	}

	void InputStartEffects( inputdata_t &inputdata );
	void InputStopEffects( inputdata_t &inputdata );
#ifdef _MSC_VER
	void UpdateSparks( void );
	void UpdateArcs( void );
	void UpdateSmoke( void );
	void UpdateBlood( void );
#else
	inline void UpdateEffects( void );
	inline void UpdateSmoke( void );
	inline void UpdateBlood( void );
#endif

private:
	CBoneFollowerManager	m_BoneFollowerManager;
	CHandle<CDynamicProp>	m_hPropWires;
	bool					m_bStartActive;
	bool					m_bActive;
	bool					m_bEffectsActive;
	bool					m_bIsAnimating;
	int						m_nSequenceActive;
	int						m_nSequenceIdle;
	int						m_nSequenceShutdown;
	int						m_nWireSequenceActive;
	int						m_nWireSequenceIdle;
	int						m_nWireSequenceShutdown;
	CSoundPatch				*m_sndLoop;
	int						m_nAttachKnife[4];
	int						m_nAttachSaw[4];
	int						m_nAttachArcEnd[3];
	int						m_nAttachArcStart[3];
	int						m_nAttachSpark[9];
	float					m_flNextSpark;
	float					m_flNextSmoke;
	float					m_flNextArc;
	float					m_flNextBlood;
};

#ifdef _MSC_VER
void CProp_Qe_SurgeryBot::UpdateSparks( void )
{
	if ( m_flNextSpark >= gpGlobals->curtime )
		return;

	int iAttachment = m_nAttachSpark[RandomInt( 0, 8 )];
	DispatchParticleEffect( "surgerybot_spark", PATTACH_POINT_FOLLOW, this, iAttachment, false );

	Vector vecOrigin;
	QAngle angAngles;
	if ( GetAttachment( iAttachment, vecOrigin, angAngles ) )
	{
		CPASAttenuationFilter filter( this, "MedicalRobot.Spark" );
		EmitSound( filter, entindex(), "MedicalRobot.Spark", &vecOrigin );
	}

	m_flNextSpark = gpGlobals->curtime + RandomFloat( 1.0f, 4.0f );
}

void CProp_Qe_SurgeryBot::UpdateArcs( void )
{
	if ( m_flNextArc >= gpGlobals->curtime )
		return;

	int iArc = RandomInt( 0, 2 );
	int iStart = m_nAttachArcEnd[iArc];
	int iEnd = m_nAttachArcStart[iArc];
	if ( iArc < 2 )
	{
		if ( RandomInt( 0, 2 ) == 0 )
		{
			iEnd = m_nAttachSpark[RandomInt( 5, 8 )];
		}
	}

	float flLife = RandomFloat( 1.0f, 4.0f );

	CBeam *pBeam = CBeam::BeamCreate( "sprites/lgtning.vmt", 2.0f );
	if ( pBeam )
	{
		pBeam->EntsInit( this, this );
		pBeam->SetStartAttachment( iStart );
		pBeam->SetEndAttachment( iEnd );
		pBeam->SetNoise( RandomFloat( 4.0f, 6.0f ) );
		pBeam->SetThink( &CBaseEntity::SUB_Remove );
		pBeam->SetNextThink( gpGlobals->curtime + flLife * 0.5f );
		pBeam->SetBrightness( 200 );
		pBeam->SetColor( 102, 102, 164 );
		pBeam->RelinkBeam();
	}

	m_flNextArc = gpGlobals->curtime + flLife;
}

void CProp_Qe_SurgeryBot::UpdateSmoke( void )
{
	if ( !m_bActive && m_flNextSmoke < gpGlobals->curtime )
	{
		DispatchParticleEffect( "surgerybot_smoke", PATTACH_POINT_FOLLOW, this, m_nAttachSpark[RandomInt( 2, 8 )], false );
		m_flNextBlood = gpGlobals->curtime + RandomFloat( 1.0f, 5.0f );
	}
}

void CProp_Qe_SurgeryBot::UpdateBlood( void )
#else
inline void CProp_Qe_SurgeryBot::UpdateEffects( void )
{
	if ( gpGlobals->curtime > m_flNextSpark )
	{
		int iAttachment = m_nAttachSpark[RandomInt( 0, 8 )];
		DispatchParticleEffect( "surgerybot_spark", PATTACH_POINT_FOLLOW, this, iAttachment, false );

		Vector vecOrigin;
		QAngle angAngles;
		if ( GetAttachment( iAttachment, vecOrigin, angAngles ) )
		{
			CPASAttenuationFilter filter( this, "MedicalRobot.Spark" );
			EmitSound( filter, entindex(), "MedicalRobot.Spark", &vecOrigin );
		}

		m_flNextSpark = gpGlobals->curtime + RandomFloat( 1.0f, 4.0f );
	}

	if ( gpGlobals->curtime > m_flNextArc )
	{
		int iArc = RandomInt( 0, 2 );
		int iStart = m_nAttachArcEnd[iArc];
		int iEnd = m_nAttachArcStart[iArc];
		if ( iArc < 2 && RandomInt( 0, 2 ) == 0 )
		{
			iEnd = m_nAttachSpark[RandomInt( 5, 8 )];
		}

		float flLife = RandomFloat( 1.0f, 4.0f );

		CBeam *pBeam = CBeam::BeamCreate( "sprites/lgtning.vmt", 2.0f );
		if ( pBeam )
		{
			pBeam->EntsInit( this, this );
			pBeam->SetStartAttachment( iStart );
			pBeam->SetEndAttachment( iEnd );
			pBeam->SetNoise( RandomFloat( 4.0f, 6.0f ) );
			pBeam->SetThink( &CBaseEntity::SUB_Remove );
			pBeam->SetNextThink( gpGlobals->curtime + flLife * 0.5f );
			pBeam->SetBrightness( 200 );
			pBeam->SetColor( 102, 102, 164 );
			pBeam->RelinkBeam();
		}

		m_flNextArc = gpGlobals->curtime + flLife;
	}

	UpdateSmoke();
	UpdateBlood();
}

inline void CProp_Qe_SurgeryBot::UpdateSmoke( void )
{
	if ( !m_bActive && gpGlobals->curtime > m_flNextSmoke )
	{
		int iAttachment = m_nAttachSpark[RandomInt( 2, 8 )];
		DispatchParticleEffect( "surgerybot_smoke", PATTACH_POINT_FOLLOW, this, iAttachment, false );
		m_flNextBlood = gpGlobals->curtime + RandomFloat( 1.0f, 5.0f );
	}
}

inline void CProp_Qe_SurgeryBot::UpdateBlood( void )
#endif
{
	if ( !m_bActive || m_flNextBlood >= gpGlobals->curtime )
		return;

	int iArm = RandomInt( 0, 3 );
	int iType = RandomInt( 0, 1 );
	switch ( iType )
	{
	case 1:
		DispatchParticleEffect( "surgerybot_blood_knife", PATTACH_POINT_FOLLOW, this, m_nAttachKnife[iArm], false );
		break;
	case 2:
		DispatchParticleEffect( "surgerybot_blood_saw", PATTACH_POINT_FOLLOW, this, m_nAttachSaw[iArm], false );
		break;
	}

	m_flNextBlood = gpGlobals->curtime + RandomFloat( 1.0f, 5.0f );
}

BEGIN_DATADESC( CProp_Qe_SurgeryBot )
	DEFINE_SOUNDPATCH( m_sndLoop ),
	DEFINE_FIELD( m_hPropWires, FIELD_EHANDLE ),
	DEFINE_EMBEDDED( m_BoneFollowerManager ),
	DEFINE_FIELD( m_bIsAnimating, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_nSequenceActive, FIELD_INTEGER ),
	DEFINE_FIELD( m_nSequenceIdle, FIELD_INTEGER ),
	DEFINE_FIELD( m_nSequenceShutdown, FIELD_INTEGER ),
	DEFINE_FIELD( m_nWireSequenceActive, FIELD_INTEGER ),
	DEFINE_FIELD( m_nWireSequenceIdle, FIELD_INTEGER ),
	DEFINE_FIELD( m_nWireSequenceShutdown, FIELD_INTEGER ),
	DEFINE_FIELD( m_bActive, FIELD_BOOLEAN ),
	DEFINE_KEYFIELD( m_bStartActive, FIELD_BOOLEAN, "startactive" ),

	DEFINE_ENTITYFUNC( SurgeryBotTouch ),
	DEFINE_THINKFUNC( AnimateThink ),

	DEFINE_INPUTFUNC( FIELD_VOID, "TurnOn", InputTurnOn ),
	DEFINE_INPUTFUNC( FIELD_VOID, "TurnOff", InputTurnOff ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Toggle", InputToggle ),
	DEFINE_INPUTFUNC( FIELD_VOID, "StartEffects", InputStartEffects ),
	DEFINE_INPUTFUNC( FIELD_VOID, "StopEffects", InputStopEffects ),

	DEFINE_FIELD( m_flNextSpark, FIELD_TIME ),
	DEFINE_FIELD( m_flNextSmoke, FIELD_TIME ),
	DEFINE_FIELD( m_flNextArc, FIELD_TIME ),
	DEFINE_FIELD( m_flNextBlood, FIELD_TIME ),
	DEFINE_FIELD( m_bEffectsActive, FIELD_BOOLEAN ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( prop_surgerybot, CProp_Qe_SurgeryBot );

void CProp_Qe_SurgeryBot::InputStartEffects( inputdata_t &inputdata )
{
	m_bEffectsActive = true;
}

void CProp_Qe_SurgeryBot::InputStopEffects( inputdata_t &inputdata )
{
	m_bEffectsActive = false;
}
