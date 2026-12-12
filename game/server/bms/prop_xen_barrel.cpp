//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Xen barrel cactus and interloper cysts: swell when hurt, regrow,
//			and explode when they die
//
//=============================================================================//

#include "cbase.h"
#include "props.h"
#include "explode.h"
#include "newlights.h"
#include "particle_parse.h"
#include "eventlist.h"
#include "npcevent.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_xen_barrel_hp( "sk_xen_barrel_hp", "44", FCVAR_CHEAT, "HP " );
ConVar sk_xen_barrel_hp_explosion_threshold( "sk_xen_barrel_hp_explosion_threshold", "4", FCVAR_CHEAT, "HP " );
ConVar sk_xen_barrel_hp_regenrate( "sk_xen_barrel_hp_regenrate", "0.1", FCVAR_CHEAT, "HP regen rate per sec" );
ConVar sk_xen_barrel_flinch_delay_min( "sk_xen_barrel_flinch_delay_min", "1", FCVAR_CHEAT, "delay between flinch anims" );
ConVar sk_xen_barrel_flinch_delay_max( "sk_xen_barrel_flinch_delay_max", "4", FCVAR_CHEAT, "delay between flinch anims" );
ConVar sk_xen_barrel_explosion_radius( "sk_xen_barrel_explosion_radius", "256", FCVAR_CHEAT, " " );
ConVar sk_xen_barrel_explosion_dmg( "sk_xen_barrel_explosion_dmg", "120", FCVAR_CHEAT, " " );
ConVar sk_xen_barrel_explosion_force( "sk_xen_barrel_explosion_force", "10", FCVAR_CHEAT, " " );
ConVar sk_xen_barrel_light_enable( "sk_xen_barrel_light_enable", "1", FCVAR_CHEAT, " " );
ConVar sk_xen_barrel_light_color( "sk_xen_barrel_light_color", "232 83 37 255", FCVAR_CHEAT, "" );
ConVar sk_xen_barrel_light_color_interloper( "sk_xen_barrel_light_color_interloper", "0 255 0 255", FCVAR_CHEAT, "" );
ConVar sk_xen_barrel_light_intensity( "sk_xen_barrel_light_intensity", "20000", FCVAR_CHEAT, " " );
ConVar sk_xen_barrel_light_intensity_interloper( "sk_xen_barrel_light_intensity_interloper", "20000", FCVAR_CHEAT, " " );
ConVar sk_xen_barrel_light_style( "sk_xen_barrel_light_style", "6", FCVAR_CHEAT, " " );
ConVar sk_xen_barrel_light_style_interloper( "sk_xen_barrel_light_style_interloper", "6", FCVAR_CHEAT, " " );

#define XEN_BARREL_EXPLOSION_FLAGS	( SF_ENVEXPLOSION_NOFIREBALL | SF_ENVEXPLOSION_NOSMOKE | SF_ENVEXPLOSION_NODECAL | SF_ENVEXPLOSION_NOSPARKS | \
									  SF_ENVEXPLOSION_NOFIREBALLSMOKE | SF_ENVEXPLOSION_NOPARTICLES | SF_ENVEXPLOSION_NODLIGHTS | 0x00008000 )

#ifdef _MSC_VER
static const char *s_pszXenBarrelModels[] =
{
	"models/props_xen/foliage/xen_barrel_cactus.mdl",
	"models/props_xen/foliage/xen_barrel_cactus_semilarge.mdl",
	"models/props_xen/foliage/xen_barrel_cactus_adolescent.mdl",
	"models/props_xen/foliage/xen_barrel_cactus_infant.mdl",
	"models/props_xen/foliage/xen_barrel_cactus_exploder.mdl",
	"models/props_xen/foliage/xen_barrel_cactus_exploder.mdl",
	"models/props_xen/interloper/int_cyst_large.mdl",
	"models/props_xen/interloper/int_cyst_small.mdl",
};
#endif

#ifdef _MSC_VER
static const char *s_pszXenBarrelParticles[] =
#else
static const char *const s_pszXenBarrelParticles[] =
#endif
{
	"xen_barrel_cactus_explosion",
	"xen_barrel_cactus_explosion_small",
	"xen_barrel_cactus_explosion_underwater",
	"int_cyst_explosion",
};

enum XenBarrelVariant_t
{
	XEN_BARREL_CACTUS = 0,
	XEN_BARREL_CACTUS_SEMILARGE,
	XEN_BARREL_CACTUS_ADOLESCENT,
	XEN_BARREL_CACTUS_INFANT,
	XEN_BARREL_CACTUS_EXPLODER,
	XEN_BARREL_CACTUS_REGENERATOR,
	XEN_BARREL_INTERLOPER,
	XEN_BARREL_INTERLOPER_SMALL,
};

enum XenBarrelState_t
{
	XEN_BARREL_STATE_IDLE = 0,
	XEN_BARREL_STATE_REGENERATE,
	XEN_BARREL_STATE_FLINCH,
	XEN_BARREL_STATE_EXPLODE,
	XEN_BARREL_STATE_DEAD,
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CXenBarrel : public CDynamicProp
{
public:
	DECLARE_CLASS( CXenBarrel, CDynamicProp );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void Spawn()
	{
		SetModelScale( 1.0f );

#ifdef _MSC_VER
		const char *szModel = STRING( CBaseEntity::GetModelName() );
#else
		const char *szModel = STRING( GetModelName() );
#endif

		if ( m_nVariantType == XEN_BARREL_CACTUS_REGENERATOR )
		{
			m_nVariantType = XEN_BARREL_CACTUS_EXPLODER;
		}

		if ( !m_bOverrideModel )
		{
#ifdef _MSC_VER
			switch ( m_nVariantType )
			{
			default:
				szModel = s_pszXenBarrelModels[0];
				break;
			case XEN_BARREL_CACTUS_SEMILARGE:
				szModel = s_pszXenBarrelModels[1];
				break;
			case XEN_BARREL_CACTUS_ADOLESCENT:
				szModel = s_pszXenBarrelModels[2];
				break;
			case XEN_BARREL_CACTUS_INFANT:
				szModel = s_pszXenBarrelModels[3];
				break;
			case XEN_BARREL_CACTUS_EXPLODER:
				szModel = s_pszXenBarrelModels[4];
				break;
			case XEN_BARREL_CACTUS_REGENERATOR:
				szModel = s_pszXenBarrelModels[5];
				break;
			case XEN_BARREL_INTERLOPER:
				szModel = s_pszXenBarrelModels[6];
				break;
			case XEN_BARREL_INTERLOPER_SMALL:
				szModel = s_pszXenBarrelModels[7];
				break;
			}
#else
			switch ( m_nVariantType )
			{
			default:
				szModel = "models/props_xen/foliage/xen_barrel_cactus.mdl";
				break;
			case XEN_BARREL_CACTUS_SEMILARGE:
				szModel = "models/props_xen/foliage/xen_barrel_cactus_semilarge.mdl";
				break;
			case XEN_BARREL_CACTUS_ADOLESCENT:
				szModel = "models/props_xen/foliage/xen_barrel_cactus_adolescent.mdl";
				break;
			case XEN_BARREL_CACTUS_INFANT:
				szModel = "models/props_xen/foliage/xen_barrel_cactus_infant.mdl";
				break;
			case XEN_BARREL_CACTUS_EXPLODER:
			case XEN_BARREL_CACTUS_REGENERATOR:
				szModel = "models/props_xen/foliage/xen_barrel_cactus_exploder.mdl";
				break;
			case XEN_BARREL_INTERLOPER:
				szModel = "models/props_xen/interloper/int_cyst_large.mdl";
				break;
			case XEN_BARREL_INTERLOPER_SMALL:
				szModel = "models/props_xen/interloper/int_cyst_small.mdl";
				break;
			}
#endif
		}

#ifdef _MSC_VER
		if ( !szModel || !szModel[0] )
		{
			szModel = s_pszXenBarrelModels[0];
			Warning( "CNPCBarrelCactus at %.0f %.0f %0.f missing modelname Using default Model % s\n", GetAbsOrigin().x, GetAbsOrigin().y, GetAbsOrigin().z, szModel );
		}
#else
		if ( !szModel[0] )
		{
			szModel = "models/props_xen/foliage/xen_barrel_cactus.mdl";
			Warning( "CNPCBarrelCactus at %.0f %.0f %0.f missing modelname Using default Model % s\n", GetAbsOrigin().x, GetAbsOrigin().y, GetAbsOrigin().z, szModel );
		}
#endif

		PrecacheModel( szModel );
		PropBreakablePrecacheAll( MAKE_STRING( szModel ) );
		CXenBarrel::Precache();

#ifdef _MSC_VER
		CBaseAnimating::SetModel( szModel );
#else
		SetModel( szModel );
#endif
		SetSolid( SOLID_VPHYSICS );

		m_bAnimateEveryFrame = true;

		BaseClass::Spawn();

		SetHealth( sk_xen_barrel_hp.GetInt() );
		SetMaxHealth( sk_xen_barrel_hp.GetInt() );

		m_flRegenAccum = 0;
		m_nIamDead = 0;
		m_flNextFlinchTime = 0;
		m_flLastDamageTime = 0;
		m_tMyState = XEN_BARREL_STATE_IDLE;

		if ( sk_xen_barrel_light_enable.GetBool() )
		{
			switch ( m_nVariantType )
			{
			case XEN_BARREL_CACTUS:
			case XEN_BARREL_CACTUS_SEMILARGE:
				{
				m_pLight = (CNewLightPoint *)CreateEntityByName( "newlight_point" );
				m_pLight->SetParent( this, LookupAttachment( "explosion" ) );
				m_pLight->SetLocalOrigin( vec3_origin );
				DispatchSpawn( m_pLight );

				float flColor[4];
				UTIL_StringToFloatArray( flColor, 4, sk_xen_barrel_light_color.GetString() );
				m_pLight->m_tColor.SetR( flColor[0] );
				m_pLight->m_tColor.SetG( flColor[1] );
				m_pLight->m_tColor.SetB( flColor[2] );
				m_pLight->m_tColor.SetA( flColor[3] );
				m_pLight->m_fIntensity = sk_xen_barrel_light_intensity.GetFloat();
				m_pLight->m_fRange.Set( m_fLightRadius );
				m_pLight->m_iStyle = sk_xen_barrel_light_style.GetInt();
				m_pLight->m_tLightType = 2;
				m_pLight->m_bHasShadow = false;
#ifdef _MSC_VER
				m_pLight->bTexLight = true;
#else
				if ( !m_pLight->bTexLight ) m_pLight->bTexLight.GetForModify() = true;
#endif
				m_pLight->texName = MAKE_STRING( "lights/lightcookie_xen_barrel_cactus.vtf" );
				}
				break;
			case XEN_BARREL_INTERLOPER:
			case XEN_BARREL_INTERLOPER_SMALL:
				{
				m_pLight = (CNewLightPoint *)CreateEntityByName( "newlight_point" );
				m_pLight->SetParent( this, LookupAttachment( "explosion" ) );
				m_pLight->SetLocalOrigin( vec3_origin );
				DispatchSpawn( m_pLight );

				float flColor[4];
				UTIL_StringToFloatArray( flColor, 4, sk_xen_barrel_light_color_interloper.GetString() );
				m_pLight->m_tColor.SetR( flColor[0] );
				m_pLight->m_tColor.SetG( flColor[1] );
				m_pLight->m_tColor.SetB( flColor[2] );
				m_pLight->m_tColor.SetA( flColor[3] );
				m_pLight->m_fIntensity = sk_xen_barrel_light_intensity_interloper.GetFloat();
				m_pLight->m_fRange.Set( m_fLightRadius );
				m_pLight->m_iStyle = sk_xen_barrel_light_style_interloper.GetInt();
				m_pLight->m_tLightType = 2;
				m_pLight->m_bHasShadow = false;
#ifdef _MSC_VER
				m_pLight->bTexLight = true;
#else
				if ( !m_pLight->bTexLight ) m_pLight->bTexLight.GetForModify() = true;
#endif
				m_pLight->texName = MAKE_STRING( "lights/lightcookie_int_cyst.vtf" );
				}
				break;
			}
		}

		CXenBarrel::PopulatePoseParameters();

#ifdef _MSC_VER
		SetState( XEN_BARREL_STATE_IDLE );
#else
		SetState( XEN_BARREL_STATE_IDLE, true );
#endif

		m_takedamage = DAMAGE_YES;

		SetNextThink( gpGlobals->curtime );
		m_flLastUpdateTime = gpGlobals->curtime;
	}

	virtual void Precache()
	{
		PrecacheParticleSystem( s_pszXenBarrelParticles[0] );
		PrecacheParticleSystem( s_pszXenBarrelParticles[1] );
		PrecacheParticleSystem( s_pszXenBarrelParticles[2] );
		PrecacheParticleSystem( s_pszXenBarrelParticles[3] );

		BaseClass::Precache();
	}

	virtual void PopulatePoseParameters()
	{
		BaseClass::PopulatePoseParameters();

		m_nPoseSwell = LookupPoseParameter( "cactus_swell" );

		m_nSeqIdle = LookupSequence( "Idle" );
		m_nSeqIdle2 = LookupSequence( "Idle2" );
		m_nSeqIdle3 = LookupSequence( "Idle3" );
		m_nSeqIdle4 = LookupSequence( "Idle4" );
		m_nSeqFlinch = LookupSequence( "Flinch" );
		m_nSeqFlinch2 = LookupSequence( "Flinch2" );
		m_nSeqFlinch3 = LookupSequence( "Flinch3" );
		m_nSeqExplode = LookupSequence( "explode" );

		m_nAEExplode = EventList_RegisterPrivateEvent( "AE_BCACTUS_EXPLODE" );
		m_nAEFlinchOver = EventList_RegisterPrivateEvent( "AE_BCACTUS_FLINCH_OVER" );
		m_nAEBackToIdle = EventList_RegisterPrivateEvent( "AE_BCACTUS_BACK_TO_IDLE" );
	}

	virtual void Think()
	{
		BaseClass::Think();

		float flLastUpdateTime = m_flLastUpdateTime;
		float flCurTime = gpGlobals->curtime;
		SetNextThink( flCurTime );
		m_flLastUpdateTime = flCurTime;

		switch ( m_tMyState )
		{
		case XEN_BARREL_STATE_REGENERATE:
			{
				if ( gpGlobals->curtime - m_flLastDamageTime > 2.0f )
				{
					m_flRegenAccum += sk_xen_barrel_hp_regenrate.GetFloat() * ( flCurTime - flLastUpdateTime );
				}

				if ( m_flRegenAccum > 1.0f )
				{
					int nRegen = m_flRegenAccum;
					m_iHealth += nRegen;
					UpdateSwellPose();
					m_flRegenAccum -= nRegen;
				}

				if ( m_iHealth > m_iMaxHealth )
				{
					m_iHealth = m_iMaxHealth;
				}
			}
			break;

		case XEN_BARREL_STATE_FLINCH:
			UpdateSwellPose();
			if ( !IsSequenceFinished() )
				return;
			break;

		case XEN_BARREL_STATE_EXPLODE:
			if ( IsSequenceFinished() )
				return;
			break;

		case XEN_BARREL_STATE_DEAD:
			if ( !IsSequenceFinished() )
				return;
			break;
		}

		bool bDamaged = m_bDamaged;
		m_bDamaged = false;

#ifdef _MSC_VER
		if ( m_nIamDead > 0 )
		{
#ifdef BMS_WIN32_SERVER
			if ( m_tMyState != XEN_BARREL_STATE_EXPLODE )
				SetState( XEN_BARREL_STATE_EXPLODE );
#else
			GoToExplode();
#endif
			return;
		}

		if ( m_nIamDead == 0 )
		if ( m_iHealth < sk_xen_barrel_hp_explosion_threshold.GetInt() )
		{
			if ( m_tMyState != XEN_BARREL_STATE_IDLE )
			{
				PropSetSequence( SelectIdleSequence() );
				m_tMyState = XEN_BARREL_STATE_IDLE;
			}
			return;
		}

		if ( bDamaged && gpGlobals->curtime > m_flNextFlinchTime )
		{
			m_flNextFlinchTime = gpGlobals->curtime + RandomInt( sk_xen_barrel_flinch_delay_min.GetFloat(), sk_xen_barrel_flinch_delay_max.GetFloat() );
			if ( m_tMyState != XEN_BARREL_STATE_FLINCH )
			{
				PropSetSequence( m_nSeqFlinch );
				m_tMyState = XEN_BARREL_STATE_FLINCH;
			}
			return;
		}

		if ( m_nVariantType == XEN_BARREL_CACTUS_REGENERATOR && m_iMaxHealth != m_iHealth )
		{
			if ( m_tMyState != XEN_BARREL_STATE_REGENERATE )
			{
				m_flRegenAccum = 0;
				UpdateSwellPose();
				m_tMyState = XEN_BARREL_STATE_REGENERATE;
			}
			return;
		}

		if ( m_tMyState != XEN_BARREL_STATE_IDLE )
		{
			PropSetSequence( SelectIdleSequence() );
			m_tMyState = XEN_BARREL_STATE_IDLE;
		}
#else
		if ( m_nIamDead > 0 )
		{
			SetState( XEN_BARREL_STATE_EXPLODE );
		}
		else if ( m_nIamDead == 0 && m_iHealth < sk_xen_barrel_hp_explosion_threshold.GetInt() )
		{
			SetState( XEN_BARREL_STATE_IDLE );
		}
		else if ( bDamaged && gpGlobals->curtime > m_flNextFlinchTime )
		{
			m_flNextFlinchTime = gpGlobals->curtime + RandomInt( sk_xen_barrel_flinch_delay_min.GetFloat(), sk_xen_barrel_flinch_delay_max.GetFloat() );
			SetState( XEN_BARREL_STATE_FLINCH );
		}
		else if ( m_nVariantType == XEN_BARREL_CACTUS_REGENERATOR && m_iHealth != m_iMaxHealth )
		{
			SetState( XEN_BARREL_STATE_REGENERATE );
		}
		else
		{
			SetState( XEN_BARREL_STATE_IDLE );
		}
#endif
	}

	virtual int OnTakeDamage( const CTakeDamageInfo &info )
	{
		int ret = BaseClass::OnTakeDamage( info );

		if ( m_nIamDead > 0 )
			return 0;

		m_bDamaged = true;
		m_flLastDamageTime = gpGlobals->curtime;
		UpdateSwellPose();

		return ret;
	}

	virtual void Event_Killed( const CTakeDamageInfo &info )
	{
		if ( m_nIamDead == 0 )
		{
			SetHealth( info.GetDamage() );
			m_nIamDead = 1;
#ifdef _MSC_VER
			if ( m_tMyState != XEN_BARREL_STATE_EXPLODE )
			{
				PropSetSequence( m_nSeqExplode );
				if ( GetCycle() != 0.0f ) SetCycle( 0.0f );
				ResetSequenceInfo();
				m_tMyState = XEN_BARREL_STATE_EXPLODE;
			}
#else
			SetState( XEN_BARREL_STATE_EXPLODE );
#endif
			if ( m_nVariantType == XEN_BARREL_CACTUS_EXPLODER )
			{
				m_iHealth = m_iMaxHealth;
			}
		}
		else if ( m_nIamDead == 1 )
		{
			m_iHealth = m_iMaxHealth;
		}
		else if ( m_nIamDead == 2 )
		{
			if ( m_nVariantType == XEN_BARREL_CACTUS_EXPLODER )
			{
				DevMsg( "Barrel_Cactus->Event_Killed: VARIANT 4 case 2 \n" );
				m_nIamDead = 0;
				return;
			}

			DevMsg( "Barrel_Cactus->Event_Killed: case 2 \n" );
			BreakApart();

			if ( !m_bDisableGibs )
			{
				BaseClass::Event_Killed( info );
			}
		}
	}

	virtual void HandleAnimEvent( animevent_t *pEvent )
	{
		int nEvent = pEvent->Event();

		if ( nEvent == m_nAEExplode )
		{
			Explode();
		}

		if ( nEvent == m_nAEBackToIdle && m_nVariantType == XEN_BARREL_CACTUS_EXPLODER )
		{
			m_nIamDead = 0;
			m_iHealth = sk_xen_barrel_hp.GetFloat();
#ifdef _MSC_VER
			SetState( XEN_BARREL_STATE_IDLE );
#else
			SetState( XEN_BARREL_STATE_IDLE, true );
#endif
		}
	}

	void InputBreakNExplode( inputdata_t &inputdata )
	{
		Explode();
		BreakApart();
	}

	void UpdateSwellPose()
	{
		float flHealth = clamp( (float)m_iHealth / (float)m_iMaxHealth, 0.0f, 4.0f );
		float flPose = ( 1.0f - flHealth ) * 4.0f;
		SetPoseParameter( m_nPoseSwell, flPose );
	}

	int SelectIdleSequence()
	{
		switch ( RandomInt( 0, 4 ) )
		{
		case 1:
			return m_nSeqIdle2;
		case 2:
			return m_nSeqIdle3;
		case 3:
			return m_nSeqIdle4;
		default:
			return m_nSeqIdle;
		}
	}

#ifdef _MSC_VER
	void SetState( int nState )
	{
		switch ( nState )
		{
		case XEN_BARREL_STATE_IDLE:
			PropSetSequence( SelectIdleSequence() );
			m_tMyState = XEN_BARREL_STATE_IDLE;
			break;
		case XEN_BARREL_STATE_FLINCH:
			PropSetSequence( m_nSeqFlinch );
			m_tMyState = XEN_BARREL_STATE_FLINCH;
			break;
		case XEN_BARREL_STATE_REGENERATE:
			m_flRegenAccum = 0;
			UpdateSwellPose();
			m_tMyState = XEN_BARREL_STATE_REGENERATE;
			break;
		case XEN_BARREL_STATE_EXPLODE:
			PropSetSequence( m_nSeqExplode );
			SetCycle( 0 );
			ResetSequenceInfo();
			m_tMyState = XEN_BARREL_STATE_EXPLODE;
			break;
		}
	}

	void GoToIdle()
	{
		PropSetSequence( SelectIdleSequence() );
		m_tMyState = XEN_BARREL_STATE_IDLE;
	}

#ifndef BMS_WIN32_SERVER
	void GoToExplode()
	{
		if ( m_tMyState != XEN_BARREL_STATE_EXPLODE )
		{
			PropSetSequence( m_nSeqExplode );
			SetCycle( 0 );
			ResetSequenceInfo();
			m_tMyState = XEN_BARREL_STATE_EXPLODE;
		}
	}
#endif
#else
	void SetState( XenBarrelState_t tState, bool bForce = false )
	{
		if ( m_tMyState == tState && !bForce )
			return;

		switch ( tState )
		{
		case XEN_BARREL_STATE_IDLE:
			PropSetSequence( SelectIdleSequence() );
			break;
		case XEN_BARREL_STATE_FLINCH:
			PropSetSequence( m_nSeqFlinch );
			break;
		case XEN_BARREL_STATE_REGENERATE:
			m_flRegenAccum = 0;
			UpdateSwellPose();
			break;
		case XEN_BARREL_STATE_EXPLODE:
			PropSetSequence( m_nSeqExplode );
			if ( GetCycle() != 0.0f ) SetCycle( 0.0f );
			ResetSequenceInfo();
			break;
		}

		m_tMyState = tState;
	}
#endif

	void Explode()
	{
		m_OnCactusExplode.FireOutput( this, this );

		EHANDLE hSelf = this;
		ExplosionCreate( GetAbsOrigin(), GetAbsAngles(), this, sk_xen_barrel_explosion_dmg.GetInt(), sk_xen_barrel_explosion_radius.GetInt(),
			XEN_BARREL_EXPLOSION_FLAGS, sk_xen_barrel_explosion_force.GetFloat(), this, -1, &hSelf, CLASS_NONE );

		if ( m_nVariantType == XEN_BARREL_CACTUS_EXPLODER )
		{
			m_iHealth = sk_xen_barrel_hp.GetFloat();
		}
		else
		{
			m_nIamDead = 2;

			CTakeDamageInfo info;
			info.SetDamage( 1000 );
			info.SetAttacker( UTIL_GetLocalPlayer() );
			TakeDamage( info );
		}
	}

	void BreakApart()
	{
		Vector vecTop = GetAbsOrigin() + Vector( 0, 0, 128 );
#ifdef _MSC_VER
		if ( CollisionProp() )
		{
			Vector vecMins, vecMaxs;
			CollisionProp()->WorldSpaceSurroundingBounds( &vecMins, &vecMaxs );
			vecTop = vecMaxs;
		}
		Vector vecO;
		bool bInWater = ( enginetrace->GetPointContents( vecTop, CONTENTS_WATER ) & CONTENTS_WATER ) != 0;
		if ( bInWater )
		{
			switch ( m_nVariantType )
			{
			case XEN_BARREL_INTERLOPER:
			case XEN_BARREL_INTERLOPER_SMALL:
				{ const QAngle &angles = GetAbsAngles(); VectorCopy( GetAbsOrigin(), vecO ); DispatchParticleEffect( s_pszXenBarrelParticles[3], vecO, angles ); }
				break;
			default:
				{ const QAngle &angles = GetAbsAngles(); VectorCopy( GetAbsOrigin(), vecO ); DispatchParticleEffect( s_pszXenBarrelParticles[2], vecO, angles ); }
				break;
			}
		}
		else
		{
			switch ( m_nVariantType )
			{
			case XEN_BARREL_INTERLOPER:
			case XEN_BARREL_INTERLOPER_SMALL:
				{ const QAngle &angles = GetAbsAngles(); VectorCopy( GetAbsOrigin(), vecO ); DispatchParticleEffect( s_pszXenBarrelParticles[3], vecO, angles ); }
				break;
			case XEN_BARREL_CACTUS_ADOLESCENT:
			case XEN_BARREL_CACTUS_INFANT:
			case XEN_BARREL_CACTUS_EXPLODER:
				{ const QAngle &angles = GetAbsAngles(); VectorCopy( GetAbsOrigin(), vecO ); DispatchParticleEffect( s_pszXenBarrelParticles[1], vecO, angles ); }
				break;
			default:
				{ const QAngle &angles = GetAbsAngles(); VectorCopy( GetAbsOrigin(), vecO ); DispatchParticleEffect( s_pszXenBarrelParticles[0], vecO, angles ); }
				break;
			}
		}
#else
		{
			Vector vecMins, vecMaxs;
			CollisionProp()->WorldSpaceSurroundingBounds( &vecMins, &vecMaxs );
			vecTop = vecMaxs;
		}
		Vector vecO1, vecO2, vecO3, vecO4, vecO5;

		if ( enginetrace->GetPointContents( vecTop, CONTENTS_WATER ) & CONTENTS_WATER )
		{
			switch ( m_nVariantType )
			{
			case XEN_BARREL_INTERLOPER:
			case XEN_BARREL_INTERLOPER_SMALL:
				{ const QAngle &angles = GetAbsAngles(); VectorCopy( GetAbsOrigin(), vecO5 ); DispatchParticleEffect( "int_cyst_explosion", vecO5, angles ); }
				break;
			default:
				{ const QAngle &angles = GetAbsAngles(); VectorCopy( GetAbsOrigin(), vecO4 ); DispatchParticleEffect( "xen_barrel_cactus_explosion_underwater", vecO4, angles ); }
				break;
			}
		}
		else
		{
			switch ( m_nVariantType )
			{
			case XEN_BARREL_CACTUS_ADOLESCENT:
			case XEN_BARREL_CACTUS_INFANT:
			case XEN_BARREL_CACTUS_EXPLODER:
				{ const QAngle &angles = GetAbsAngles(); VectorCopy( GetAbsOrigin(), vecO2 ); DispatchParticleEffect( "xen_barrel_cactus_explosion_small", vecO2, angles ); }
				break;
			case XEN_BARREL_INTERLOPER:
			case XEN_BARREL_INTERLOPER_SMALL:
				{ const QAngle &angles = GetAbsAngles(); VectorCopy( GetAbsOrigin(), vecO3 ); DispatchParticleEffect( "int_cyst_explosion", vecO3, angles ); }
				break;
			default:
				{ const QAngle &angles = GetAbsAngles(); VectorCopy( GetAbsOrigin(), vecO1 ); DispatchParticleEffect( "xen_barrel_cactus_explosion", vecO1, angles ); }
				break;
			}
		}
#endif

		if ( m_bDisableGibs )
		{
			UTIL_Remove( this );
		}
		else
		{
			CTakeDamageInfo info;
			Break( this, info );
		}
	}

	CNetworkVar( int, m_tMyState );
	bool		m_bDamaged;
	int			m_nSeqIdle;
	int			m_nSeqIdle2;
	int			m_nSeqIdle3;
	int			m_nSeqIdle4;
	int			m_nSeqFlinch;
	int			m_nSeqFlinch2;
	int			m_nSeqFlinch3;
	int			m_nSeqExplode;
	float		m_flLastUpdateTime;
	float		m_flLastDamageTime;
	int			m_nPoseSwell;
	float		m_flRegenAccum;
	float		m_flNextFlinchTime;
	int			m_nIamDead;
	int			m_nVariantType;
	bool		m_bOverrideModel;
	bool		m_bDisableGibs;
	int			m_nAEExplode;
	int			m_nAEFlinchOver;
	int			m_nAEBackToIdle;
	float		m_fLightRadius;
	CNewLightPoint	*m_pLight;
	COutputEvent	m_OnCactusExplode;
};

BEGIN_DATADESC( CXenBarrel )
	DEFINE_KEYFIELD( m_nVariantType, FIELD_INTEGER, "cactustype" ),
	DEFINE_KEYFIELD( m_bOverrideModel, FIELD_BOOLEAN, "m_bOverrideModel" ),
	DEFINE_KEYFIELD( m_bDisableGibs, FIELD_BOOLEAN, "m_bDisableGibs" ),
	DEFINE_KEYFIELD( m_fLightRadius, FIELD_FLOAT, "lightRadius" ),
	DEFINE_INPUTFUNC( FIELD_STRING, "BreakNExplode", InputBreakNExplode ),
	DEFINE_OUTPUT( m_OnCactusExplode, "OnCactusExplode" ),
	DEFINE_FIELD( m_bDamaged, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flLastUpdateTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_flLastDamageTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_nIamDead, FIELD_INTEGER ),
	DEFINE_FIELD( m_tMyState, FIELD_INTEGER ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CXenBarrel, DT_XenBarrel )
	SendPropInt( SENDINFO( m_tMyState ) ),
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( prop_barrel_cactus, CXenBarrel );
LINK_ENTITY_TO_CLASS( prop_barrel_cactus_semilarge, CXenBarrel );
LINK_ENTITY_TO_CLASS( prop_barrel_cactus_adolescent, CXenBarrel );
LINK_ENTITY_TO_CLASS( prop_barrel_cactus_infant, CXenBarrel );
LINK_ENTITY_TO_CLASS( prop_barrel_cactus_exploder, CXenBarrel );
LINK_ENTITY_TO_CLASS( prop_barrel_interloper, CXenBarrel );
LINK_ENTITY_TO_CLASS( prop_barrel_interloper_small, CXenBarrel );
