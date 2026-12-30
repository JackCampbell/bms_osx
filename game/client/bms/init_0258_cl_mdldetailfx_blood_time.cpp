//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Model detail effects: blood and slime overlays on models and the
//			view model, applied through the $detail layer of the material.
//
// A material takes part if it has the proxy ModelDetailFx (no parameters) and $detail, $detailscale,
// $detailblendfactor, $detailblendmode and $detailtexturetransform. "$viewmodelhands" "1" marks the hands.
// Types: 0 = red blood, 1 = yellow blood, 2 = slime. A model shows one at a time and loses it after
// cl_mdldetailfx_blood_time or cl_mdldetailfx_slime_time seconds (ragdolls 666), fading during the last second.
//
//=============================================================================//

#include "cbase.h"
#include "proxyentity.h"
#include "materialsystem/imaterial.h"
#include "materialsystem/imaterialvar.h"
#include "materialsystem/itexture.h"
#include "mathlib/vmatrix.h"
#include "clienteffectprecachesystem.h"
#include "c_te_effect_dispatch.h"
#include "isaverestore.h"
#include "saverestore.h"
#include "igamesystem.h"
#include "c_baseviewmodel.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

CLIENTEFFECT_REGISTER_BEGIN( PrecacheMdlDetailFx )
CLIENTEFFECT_MATERIAL( "decals/bms_modelfx_red.vtf" )
CLIENTEFFECT_MATERIAL( "decals/bms_modelfx_yellow.vtf" )
CLIENTEFFECT_MATERIAL( "decals/slime_splat_02.vtf" )
CLIENTEFFECT_REGISTER_END()

ConVar cl_mdldetailfx_enable( "cl_mdldetailfx_enable", "1", FCVAR_ARCHIVE, "", true, 0.0f, true, 1.0f );
// 1 = the hands show the effect of the weapon that got dirty last, also while another weapon is held.
ConVar cl_mdldetailfx_universal_hands( "cl_mdldetailfx_universal_hands", "1", FCVAR_ARCHIVE, "", true, 0.0f, true, 1.0f );
ConVar cl_mdldetailfx_enable_hands( "cl_mdldetailfx_enable_hands", "1", FCVAR_ARCHIVE, "", true, 0.0f, true, 1.0f );
ConVar cl_mdldetailfx_blood_time( "cl_mdldetailfx_blood_time", "60", FCVAR_ARCHIVE, "", true, 0.0f, false, 0.0f );
ConVar cl_mdldetailfx_slime_time( "cl_mdldetailfx_slime_time", "10", FCVAR_ARCHIVE, "", true, 0.0f, false, 0.0f );

struct DetailFxType_t
{
	float	flScaleMin;
	float	flScaleMax;
	float	flBlendFactor;
	int		nBlendMode;
};

static short g_nDetailFxSaveVersion = 1;

// The texture scale is picked at random between the first two numbers.
DetailFxType_t g_DetailFxTypes[] =
{
	{ 0.75f, 1.75f, 0.75f, 2 },
	{ 0.75f, 1.75f, 0.75f, 2 },
	{ 0.75f, 1.75f, 1.0f, 6 },
};

static const char *const g_pszDetailFxTextures[] =
{
	"decals/bms_modelfx_red.vtf",
	"decals/bms_modelfx_yellow.vtf",
	"decals/slime_splat_02.vtf",
};

class ModelDetailFx : public CEntityMaterialProxy
{
public:
	ModelDetailFx() : m_pViewModelHands( NULL ), m_pDetail( NULL ), m_pDetailScale( NULL ), m_pDetailBlendFactor( NULL ),
		m_pDetailBlendMode( NULL ), m_pDetailTextureTransform( NULL ), m_pUnused1c( NULL ), m_bViewModelHands( false )
	{
		m_nUnused[0] = 0;
		m_nUnused[1] = 0;
		m_nUnused[2] = 0;
	}

	virtual ~ModelDetailFx();

	virtual bool Init( IMaterial *pMaterial, KeyValues *pKeyValues );
	virtual void OnBind( C_BaseEntity *pEntity );
	virtual IMaterial *GetMaterial();

	bool IsViewModelHands( void )
	{
		return m_bViewModelHands && m_pViewModelHands && m_pViewModelHands->GetIntValue();
	}

	bool ApplyDetailFx( C_BaseAnimating *pAnimating );
#ifdef _MSC_VER
	__declspec(noinline) bool InitMdlDetailFxTransform( C_BaseAnimating *pAnimating );
	__declspec(noinline) void ApplyDetailFxVars( const DetailFxType_t &type, ITexture *pTexture, float flTimeLeft, float flScale, float sOffset, float tOffset );
#endif

	IMaterialVar *m_pViewModelHands;
	IMaterialVar *m_pDetail;
	IMaterialVar *m_pDetailScale;
	IMaterialVar *m_pDetailBlendFactor;
	IMaterialVar *m_pDetailBlendMode;
	IMaterialVar *m_pDetailTextureTransform;
	IMaterialVar *m_pUnused1c;
	bool m_bViewModelHands;
	int m_nUnused[3];
};

void DetailModelFxCallback( const CEffectData &data )
{
	C_BaseEntity *pEntity = ClientEntityList().GetBaseEntity( data.entindex() );
	if ( !pEntity )
		return;

	C_BaseAnimating *pAnimating = dynamic_cast< C_BaseAnimating * >( pEntity );
	if ( !pAnimating )
		return;

	C_BasePlayer *pPlayer = ToBasePlayer( pAnimating );
	if ( pPlayer )
	{
		// On a player the effect goes to that player's view model, not to the body.
		pAnimating = pPlayer->GetViewModel( 0, true );
	}

	if ( !pAnimating )
		return;

	MdlDetailFxStart_t start = { (short)data.m_nMaterial, -1.0f };
	pAnimating->StartMdlDetailFx( start );
}

void DetailModelFxCloneCallback( const CEffectData &data )
{
	C_BaseEntity *pSourceEntity = ClientEntityList().GetBaseEntity( data.m_nDamageType );
	C_BaseAnimating *pSource = dynamic_cast< C_BaseAnimating * >( pSourceEntity );

	C_BaseEntity *pEntity = ClientEntityList().GetBaseEntity( data.entindex() );
	C_BaseAnimating *pAnimating = dynamic_cast< C_BaseAnimating * >( pEntity );
	if ( !pSource || !pAnimating )
		return;

	bool bClearSource = data.m_nMaterial != 0;
	pAnimating->CopyMdlDetailFx( pSource );
	if ( bClearSource )
	{
		pSource->ClearMdlDetailFx();
	}
}

EXPOSE_INTERFACE( ModelDetailFx, IMaterialProxy, "ModelDetailFx" IMATERIAL_PROXY_INTERFACE_VERSION );

static CHandle< C_BaseAnimating > g_hDetailFxWeapon;
static CUtlVector< ModelDetailFx * > g_DetailFxProxies;

void ViewModelDetailFx( short nType );

static void CC_ViewModelFx( const CCommand &args )
{
	short nType = RandomInt( 0, 2 );
	// Always true, the command name counts as an argument. Without a number the type is 0, not random.
	if ( args.ArgC() >= 1 )
	{
		nType = atoi( args.Arg( 1 ) );
	}
	ViewModelDetailFx( nType );
}

class CModelDetailFxWarmup : public CAutoGameSystem
{
public:
	CModelDetailFxWarmup( char const *name ) : CAutoGameSystem( name )
	{
	}

	virtual void LevelInitPostEntity();
};

static CModelDetailFxWarmup g_ModelDetailFxWarmup( "ModelDetailFxWarmup" );

class CDetailModelFxBlockHandler : public CDefSaveRestoreBlockHandler
{
public:
	const char *GetBlockName()
	{
		return "DetailModelFX";
	}

	void Save( ISave *pSave )
	{
		C_BaseEntity *pWeapon = g_hDetailFxWeapon.Get();
		bool bHasWeapon = false;
		if ( pWeapon )
		{
			bHasWeapon = true;
			pSave->WriteBool( &bHasWeapon );
			pSave->WriteEntityPtr( &pWeapon );
			return;
		}
		pSave->WriteBool( &bHasWeapon );
	}

	void WriteSaveHeaders( ISave *pSave )
	{
		pSave->WriteShort( &g_nDetailFxSaveVersion );
	}

	void ReadRestoreHeaders( IRestore *pRestore )
	{
		unsigned short nVersion = pRestore->ReadShort();
		m_bDoLoad = ( nVersion == (unsigned short)g_nDetailFxSaveVersion );
	}

	void Restore( IRestore *pRestore, bool fCreatePlayers )
	{
		if ( !m_bDoLoad )
			return;

		bool bHasWeapon;
		pRestore->ReadBool( &bHasWeapon );
		if ( !bHasWeapon )
			return;

		C_BaseEntity *pEntity;
		pRestore->ReadEntityPtr( &pEntity );
		g_hDetailFxWeapon = dynamic_cast< C_BaseAnimating * >( pEntity );
	}

private:
	bool m_bDoLoad;
};

static CDetailModelFxBlockHandler g_DetailModelFxBlockHandler;

ISaveRestoreBlockHandler *GetDetailModelFxSaveRestoreBlockHandler()
{
	return &g_DetailModelFxBlockHandler;
}

void ViewModelDetailFx( short nType )
{
	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( !pPlayer )
		return;

	C_BaseViewModel *pViewModel = pPlayer->GetViewModel( 0, true );
	if ( !pViewModel )
		return;

	MdlDetailFxStart_t start = { nType, -1.0f };
	pViewModel->StartMdlDetailFx( start );

	if ( !pPlayer->GetActiveWeapon() )
		return;

	if ( g_hDetailFxWeapon.Get() != pPlayer->GetActiveWeapon() )
	{
		g_hDetailFxWeapon = pPlayer->GetActiveWeapon();
	}

	if ( g_hDetailFxWeapon.Get() )
	{
		g_hDetailFxWeapon->CopyMdlDetailFx( pViewModel );
	}
}

IMaterial *ModelDetailFx::GetMaterial()
{
	if ( m_pDetail )
		return m_pDetail->GetOwningMaterial();

	return NULL;
}

// Switches every material to the slime blend mode and back once at level start.
void CModelDetailFxWarmup::LevelInitPostEntity()
{
	for ( int i = 0; i < g_DetailFxProxies.Count(); i++ )
	{
		ModelDetailFx *pProxy = g_DetailFxProxies[i];
		IMaterial *pMaterial = pProxy->GetMaterial();
		int nWarmupMode = g_DetailFxTypes[2].nBlendMode;
		int nBlendMode = pProxy->m_pDetailBlendMode->GetIntValue();
		if ( !pMaterial || !pProxy->m_pDetail->IsTexture() || nBlendMode == nWarmupMode )
			continue;

		pProxy->m_pDetailBlendMode->SetIntValue( nWarmupMode );
		pMaterial->RecomputeStateSnapshots();
		pProxy->m_pDetailBlendMode->SetIntValue( nBlendMode );
		pMaterial->RecomputeStateSnapshots();
	}
}

DECLARE_CLIENT_EFFECT( "DetailModelFx", DetailModelFxCallback );
DECLARE_CLIENT_EFFECT( "DetailModelFxClone", DetailModelFxCloneCallback );

static ConCommand viewmodelfx( "viewmodelfx", CC_ViewModelFx, 0, FCVAR_CHEAT );

ModelDetailFx::~ModelDetailFx()
{
	g_DetailFxProxies.FindAndFastRemove( this );
}

#ifdef _MSC_VER
bool ModelDetailFx::InitMdlDetailFxTransform( C_BaseAnimating *pAnimating )
{
	MdlDetailFx_t *pFx = pAnimating->GetMdlDetailFx();
	int nType = pFx->nType;
	if ( nType >= 0 && nType <= 2 )
	{
		const DetailFxType_t &type = g_DetailFxTypes[nType];
		float flScale = RandomFloat( type.flScaleMin, type.flScaleMax );
		float flX = gpGlobals->curtime * cos( M_PI ) * 0.5;
		float flY = gpGlobals->curtime * sin( M_PI ) * 0.5;
		if ( flX < 0.0f )
			flX += 1.0f - (int)flX;
		if ( flY < 0.0f )
			flY += 1.0f - (int)flY;
		flX -= (int)flX;
		flY -= (int)flY;
		float flTransform[3];
		flTransform[0] = flX;
		flTransform[1] = flY;
		flTransform[2] = flScale;
		return pAnimating->SetMdlDetailFxTransform( *reinterpret_cast< const Vector * >( flTransform ) );
	}
	else
	{
		pAnimating->ClearMdlDetailFx();
		return false;
	}
}

void ModelDetailFx::ApplyDetailFxVars( const DetailFxType_t &type, ITexture *pTexture, float flTimeLeft, float flScale, float sOffset, float tOffset )
{
	m_pDetailBlendFactor->SetFloatValue( clamp( flTimeLeft, 0.0f, 1.0f ) * type.flBlendFactor );
	m_pDetail->SetTextureValue( pTexture );

	if ( type.nBlendMode != m_pDetailBlendMode->GetIntValue() )
	{
		m_pDetailBlendMode->SetIntValue( type.nBlendMode );
		m_pDetail->GetOwningMaterial()->RecomputeStateSnapshots();
	}

	if ( m_pDetailTextureTransform->GetType() == MATERIAL_VAR_TYPE_MATRIX )
	{
		VMatrix mat;
		MatrixBuildTranslation( mat, sOffset, tOffset, 0.0f );
		m_pDetailTextureTransform->SetMatrixValue( mat );
	}
	else
	{
		m_pDetailTextureTransform->SetVecValue( sOffset, tOffset, 0.0f );
	}

	m_pDetailScale->SetFloatValue( flScale );
}
#endif

#ifndef _MSC_VER
static inline void InitMdlDetailFxTransform( C_BaseAnimating *pAnimating )
{
	MdlDetailFx_t *pFx = pAnimating->GetMdlDetailFx();
	int nType = pFx->nType;
	if ( (unsigned)nType >= ARRAYSIZE( g_DetailFxTypes ) )
	{
		pAnimating->ClearMdlDetailFx();
	}
	else
	{
		const DetailFxType_t &type = g_DetailFxTypes[nType];
		float flScale = RandomFloat( type.flScaleMin, type.flScaleMax );
		float flX = gpGlobals->curtime * cos( M_PI ) * 0.5;
		float flY = gpGlobals->curtime * sin( M_PI ) * 0.5;
		if ( flX < 0.0f )
			flX = flX + 1.0f + -(int)flX;
		if ( flY < 0.0f )
			flY = flY + 1.0f + -(int)flY;
		flX -= (int)flX;
		flY -= (int)flY;
		Vector vecTransform( flX, flY, flScale );
		pAnimating->SetMdlDetailFxTransform( vecTransform );
	}
}
#endif

inline bool ModelDetailFx::ApplyDetailFx( C_BaseAnimating *pAnimating )
{
	if ( !pAnimating )
		return false;

	MdlDetailFx_t *pFx = pAnimating->GetMdlDetailFx();
	if ( !pFx->bActive )
		return false;

	if ( !cl_mdldetailfx_enable.GetBool() )
	{
		pAnimating->ClearMdlDetailFx();
		return false;
	}

	if ( !cl_mdldetailfx_enable_hands.GetBool() )
	{
		if ( m_bViewModelHands )
		{
			if ( m_pViewModelHands && m_pViewModelHands->GetIntValue() )
				return false;
		}
	}

	int nType = pFx->nType;
	if ( nType < 0 || nType > 2 )
	{
		pAnimating->ClearMdlDetailFx();
		return false;
	}

	if ( !pFx->bIntialized )
	{
		InitMdlDetailFxTransform( pAnimating );
		if ( !pFx->bIntialized )
		{
			pAnimating->ClearMdlDetailFx();
			return false;
		}
	}

	float flTimeLeft = pFx->endTime - gpGlobals->curtime;
	if ( flTimeLeft < 0.01f )
	{
		pAnimating->ClearMdlDetailFx();
		return false;
	}

	float flScale = pFx->scale;
	float sOffset = pFx->sOffset;
	float tOffset = pFx->tOffset;

	ITexture *pTexture = materials->FindTexture( g_pszDetailFxTextures[nType], TEXTURE_GROUP_MODEL );
	if ( pTexture && !pTexture->IsError() )
	{
		const DetailFxType_t &type = g_DetailFxTypes[nType];
#ifdef _MSC_VER
		ApplyDetailFxVars( type, pTexture, flTimeLeft, flScale, sOffset, tOffset );
#else
		m_pDetailBlendFactor->SetFloatValue( clamp( flTimeLeft, 0.0f, 1.0f ) * type.flBlendFactor );
		m_pDetail->SetTextureValue( pTexture );

		if ( m_pDetailBlendMode->GetIntValue() != type.nBlendMode )
		{
			m_pDetailBlendMode->SetIntValue( type.nBlendMode );
			m_pDetail->GetOwningMaterial()->RecomputeStateSnapshots();
		}

		if ( m_pDetailTextureTransform->GetType() == MATERIAL_VAR_TYPE_MATRIX )
		{
			VMatrix mat;
			MatrixBuildTranslation( mat, sOffset, tOffset, 0.0f );
			m_pDetailTextureTransform->SetMatrixValue( mat );
		}
		else
		{
			m_pDetailTextureTransform->SetVecValue( sOffset, tOffset, 0.0f );
		}

		m_pDetailScale->SetFloatValue( flScale );
#endif
		return true;
	}

	pAnimating->ClearMdlDetailFx();
	return false;
}

void ModelDetailFx::OnBind( C_BaseEntity *pEntity )
{
	if ( m_bViewModelHands && m_pViewModelHands && m_pViewModelHands->GetIntValue() )
	{
		if ( cl_mdldetailfx_universal_hands.GetBool() && cl_mdldetailfx_enable_hands.GetBool() )
		{
			if ( ApplyDetailFx( g_hDetailFxWeapon.Get() ) )
				return;
		}
	}

	if ( ApplyDetailFx( pEntity->GetBaseAnimating() ) )
		return;

	m_pDetailBlendFactor->SetFloatValue( 0.0f );
}

static inline bool FindDetailVar( IMaterial *pMaterial, const char *pszName, IMaterialVar *&pVar )
{
	bool bFound = false;
	pVar = pMaterial->FindVar( pszName, &bFound, false );
	return bFound;
}

bool ModelDetailFx::Init( IMaterial *pMaterial, KeyValues *pKeyValues )
{
	if ( !FindDetailVar( pMaterial, "$detail", m_pDetail ) )
		return false;
	if ( !FindDetailVar( pMaterial, "$detailscale", m_pDetailScale ) )
		return false;
	if ( !FindDetailVar( pMaterial, "$detailblendfactor", m_pDetailBlendFactor ) )
		return false;
	if ( !FindDetailVar( pMaterial, "$detailblendmode", m_pDetailBlendMode ) )
		return false;
	if ( !FindDetailVar( pMaterial, "$detailtexturetransform", m_pDetailTextureTransform ) )
		return false;

	m_pViewModelHands = pMaterial->FindVar( "$viewmodelhands", &m_bViewModelHands, false );

	if ( !m_pDetail->IsDefined() )
	{
		ITexture *pTexture = materials->FindTexture( "decals/bms_modelfx_red.vtf", TEXTURE_GROUP_MODEL, false );
		if ( pTexture && !pTexture->IsError() )
		{
			m_pDetail->SetTextureValue( pTexture );
			m_pDetailBlendMode->SetIntValue( g_DetailFxTypes[0].nBlendMode );
			m_pDetailBlendFactor->SetFloatValue( 0.0f );
		}
	}

	g_DetailFxProxies.AddToTail( this );
	return true;
}
