//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Material proxy AnimatedWeaponSheen: sheen sweeping across pickups along their longest side, tinted
//			with the local player's team colour. Black on everything that is not a pickup.
//			Parameters: animatedTextureVar and animatedTextureFrameNumVar. The material also needs every
//			$sheen variable that Init looks up.
//
//=============================================================================//

#include "cbase.h"
#include "baseanimatedtextureproxy.h"
#include "materialsystem/imaterialvar.h"
#include "materialsystem/itexture.h"
#include "bm_mp_teamplay_gamerules.h"
#include "hud_bms_player.h"
#include "mathlib/vector4d.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Stand-in for the client pickup class until its header exists
class C_BasePickup : public C_BaseAnimating
{
public:
	virtual ~C_BasePickup();
};

ConVar bm_sheen_framerate( "bm_sheen_framerate", "25", FCVAR_HIDDEN, "Set Sheen Frame Rate" );

class CProxyAnimatedWeaponSheen : public CBaseAnimatedTextureProxy, private CAutoGameSystem
{
public:
	CProxyAnimatedWeaponSheen() : CAutoGameSystem( "CProxyAnimatedWeaponSheen" ) {}
#ifdef _MSC_VER
	virtual ~CProxyAnimatedWeaponSheen() {}
#endif

	virtual bool Init( IMaterial *pMaterial, KeyValues *pKeyValues );
	virtual void OnBind( void *pC_BaseEntity );
	virtual float GetAnimationStartTime( void *pBaseEntity ) { return 0; }

	virtual void LevelInitPreEntity() { m_flSheenStartTime = 0; }

private:
	IMaterialVar	*m_pSheenIndexVar;
	IMaterialVar	*m_pSheenTintVar;
	IMaterialVar	*m_pMaskScaleXVar;
	IMaterialVar	*m_pMaskScaleYVar;
	IMaterialVar	*m_pMaskOffsetXVar;
	IMaterialVar	*m_pMaskOffsetYVar;
	IMaterialVar	*m_pMaskDirectionVar;
	float			m_flSheenStartTime;
	float			m_flMaskScaleX;
	float			m_flMaskScaleY;
	float			m_flMaskOffsetX;
	float			m_flMaskOffsetY;
	int				m_nMaskDirection;

	void			ClearSheen();
};

EXPOSE_INTERFACE( CProxyAnimatedWeaponSheen, IMaterialProxy, "AnimatedWeaponSheen" IMATERIAL_PROXY_INTERFACE_VERSION );

void CProxyAnimatedWeaponSheen::OnBind( void *pC_BaseEntity )
{
	if ( m_AnimatedTextureVar->GetType() != MATERIAL_VAR_TYPE_TEXTURE || !pC_BaseEntity )
		return;

	ITexture *pTexture = m_AnimatedTextureVar->GetTextureValue();
	int numFrames = pTexture->GetNumAnimationFrames();
	if ( numFrames <= 0 )
		return;

	IClientRenderable *pRenderable = (IClientRenderable *)pC_BaseEntity;
	C_BaseEntity *pEntity = pRenderable->GetIClientUnknown()->GetBaseEntity();
	C_BasePickup *pPickup = dynamic_cast< C_BasePickup * >( pEntity );
	if ( !pPickup || gpGlobals->curtime < m_flSheenStartTime )
	{
		ClearSheen();
		return;
	}

	// Measured once, on the first pickup drawn with the material. Models of different size that share a
	// material all get the size of the first.
	if ( m_flMaskScaleX < 0 )
	{
		Vector mins, maxs;
		pRenderable->GetRenderBounds( mins, maxs );
		float flSizeX = maxs.x - mins.x;
		float flSizeZ = maxs.z - mins.z;
		float flSizeY = maxs.y - mins.y;

		m_flMaskScaleX = flSizeX;
		m_flMaskOffsetX = mins.x;
		m_flMaskScaleY = flSizeZ;
		m_flMaskOffsetY = mins.z;
		m_nMaskDirection = 0;
		if ( flSizeY > m_flMaskScaleX )
		{
			m_flMaskScaleX = flSizeY;
			m_flMaskOffsetX = mins.y;
			m_flMaskScaleY = flSizeX;
			m_flMaskOffsetY = mins.x;
			m_nMaskDirection = 1;
		}
		if ( flSizeZ > m_flMaskScaleX )
		{
			m_flMaskScaleX = flSizeZ;
			m_flMaskOffsetX = mins.z;
			m_flMaskScaleY = flSizeY;
			m_flMaskOffsetY = mins.y;
			m_nMaskDirection = 2;
		}
	}

	float deltaTime = gpGlobals->curtime;
	float prevTime = deltaTime - gpGlobals->frametime;

	if ( deltaTime < 0.0f )
		deltaTime = 0.0f;
	if ( prevTime < 0.0f )
		prevTime = 0.0f;

	float frame = bm_sheen_framerate.GetInt() * deltaTime;
	float prevFrame = bm_sheen_framerate.GetInt() * prevTime;

	int intFrame = ( (int)frame ) % numFrames;
	int intPrevFrame = ( (int)prevFrame ) % numFrames;
	if ( intPrevFrame > intFrame )
	{
		intFrame = 0;
		m_flSheenStartTime = gpGlobals->curtime;
	}

	C_BlackMesaPlayer *pPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
	Color clrTeam;
	if ( !BlackMesaMPTeamplayGameRules() || !BlackMesaMPTeamplayGameRules()->GetTeamColor( pPlayer->GetTeamNumber(), clrTeam ) )
		clrTeam.SetColor( 255, 176, 0, 255 );

	// Integer division: a channel is 1 at exactly 255 and 0 below. The orange 255 176 0 comes out pure red.
	float flTint[4] = { (float)( clrTeam.r() / 255 ), (float)( clrTeam.g() / 255 ), (float)( clrTeam.b() / 255 ), 1.0f };
	m_pSheenTintVar->SetVecValue( flTint, 4 );
	m_AnimatedTextureFrameNumVar->SetIntValue( intFrame );
	m_pMaskScaleXVar->SetFloatValue( m_flMaskScaleX );
	m_pMaskScaleYVar->SetFloatValue( m_flMaskScaleY );
	m_pMaskOffsetXVar->SetFloatValue( m_flMaskOffsetX );
	m_pMaskOffsetYVar->SetFloatValue( m_flMaskOffsetY );
	m_pMaskDirectionVar->SetIntValue( m_nMaskDirection );
	m_pSheenIndexVar->SetIntValue( 0 );
}

#ifdef _MSC_VER
__declspec(noinline)
#endif
void CProxyAnimatedWeaponSheen::ClearSheen()
{
	m_pSheenTintVar->SetVecValue( 0, 0, 0 );
	m_AnimatedTextureFrameNumVar->SetIntValue( 0 );
}

bool CProxyAnimatedWeaponSheen::Init( IMaterial *pMaterial, KeyValues *pKeyValues )
{
	bool bFound = false;
	m_flSheenStartTime = 0;
	m_flMaskScaleX = -1.0f;
	m_flMaskScaleY = -1.0f;
	m_flMaskOffsetX = 0;
	m_flMaskOffsetY = 0;
	m_nMaskDirection = 0;
	m_pMaskScaleXVar = NULL;
	m_pMaskScaleYVar = NULL;
	m_pMaskOffsetXVar = NULL;
	m_pMaskOffsetYVar = NULL;
	m_pMaskDirectionVar = NULL;
	m_pSheenIndexVar = NULL;

	m_pSheenTintVar = pMaterial->FindVar( "$sheenmaptint", &bFound );
	if ( !bFound )
		return false;

	m_pSheenIndexVar = pMaterial->FindVar( "$sheenindex", &bFound );
	if ( !bFound )
		return false;

	m_pMaskScaleXVar = pMaterial->FindVar( "$sheenmapmaskscaleX", &bFound );
	if ( !bFound )
		return false;

	m_pMaskScaleYVar = pMaterial->FindVar( "$sheenmapmaskscaleY", &bFound );
	if ( !bFound )
		return false;

	m_pMaskOffsetXVar = pMaterial->FindVar( "$sheenmapmaskoffsetX", &bFound );
	if ( !bFound )
		return false;

	m_pMaskOffsetYVar = pMaterial->FindVar( "$sheenmapmaskoffsetY", &bFound );
	if ( !bFound )
		return false;

	m_pMaskDirectionVar = pMaterial->FindVar( "$sheenmapmaskdirection", &bFound );
	if ( !bFound )
		return false;

	return CBaseAnimatedTextureProxy::Init( pMaterial, pKeyValues );
}
