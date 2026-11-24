//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa: 3D preview of the character being edited
//
//=============================================================================//

#include "CharacterPreview.h"

#include "materialsystem/imaterialsystem.h"
#include "materialsystem/imaterial.h"
#include "materialsystem/imaterialvar.h"
#include "matsys_controls/matsyscontrols.h"
#include "datacache/imdlcache.h"
#include "istudiorender.h"
#include "studio.h"
#include "tier3/tier3.h"
#include "mathlib/mathlib.h"
#include "tier0/platform.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

//-----------------------------------------------------------------------------
// Purpose: Eases the pottery wheel camera to a new offset, angle and FOV
//-----------------------------------------------------------------------------
class CCameraTween
{
public:
	CCameraTween( CPotteryWheelPanel *pPanel ) : m_pPanel( pPanel )
	{
		m_vecStartOffset.Init();
		m_vecEndOffset.Init();
		m_angStart.Init();
		m_angEnd.Init();
		m_flEndFOV = 0;
		m_flStartFOV = 0;
		m_flStartTime = 0;
		m_flDuration = 0;
		m_bDone = false;
	}

		void Start( const Vector &vecOffset, const QAngle &angles, int nFOV, float flDuration = 0.5f );

	bool IsDone()
	{
		if ( m_bDone )
			return true;

		Vector vecPos;
		QAngle angles;
		m_pPanel->GetCameraPositionAndAngles( vecPos, angles );
		if ( angles.LengthSqr() == m_angEnd.LengthSqr() )
		{
			m_pPanel->GetCameraOffset( vecPos );
			if ( vecPos == m_vecEndOffset && m_pPanel->GetCameraFOV() == m_flEndFOV )
			{
				m_bDone = true;
				return true;
			}
		}

		return false;
	}

	Vector GetOffset()
	{
		if ( Plat_FloatTime() >= m_flStartTime + m_flDuration )
			return m_vecEndOffset;

		float t = 1.0f - (float)( ( Plat_FloatTime() - m_flStartTime ) / m_flDuration );
		t = 1.0f - t * t;
		return ( m_vecEndOffset - m_vecStartOffset ) * t + m_vecStartOffset;
	}

	QAngle GetAngles()
	{
		if ( Plat_FloatTime() >= m_flStartTime + m_flDuration )
			return m_angEnd;

		float t = 1.0f - (float)( ( Plat_FloatTime() - m_flStartTime ) / m_flDuration );
		if ( m_angStart == m_angEnd )
			return m_angStart;

		Quaternion qStart, qEnd, q;
		AngleQuaternion( m_angStart, qStart );
		AngleQuaternion( m_angEnd, qEnd );
		QuaternionSlerp( qStart, qEnd, 1.0f - t * t, q );

		QAngle angles;
		QuaternionAngles( q, angles );
		return angles;
	}

	float GetFOV()
	{
		if ( Plat_FloatTime() >= m_flStartTime + m_flDuration )
			return m_flEndFOV;

		float t = 1.0f - (float)( ( Plat_FloatTime() - m_flStartTime ) / m_flDuration );
		return ( 1.0f - t * t ) * ( m_flEndFOV - m_flStartFOV ) + m_flStartFOV;
	}

	Vector m_vecStartOffset;
	Vector m_vecEndOffset;
	QAngle m_angStart;
	QAngle m_angEnd;
	float m_flStartFOV;
	float m_flEndFOV;
	double m_flStartTime;
	float m_flDuration;
	bool m_bDone;
	CPotteryWheelPanel *m_pPanel;
};

//-----------------------------------------------------------------------------
// Purpose: Fades the weight of the overlay sequence layer
//-----------------------------------------------------------------------------
class CLayerFade
{
public:
	CLayerFade()
	{
		m_nSequence = 0;
		m_flTarget = 0;
		m_flWeight = 0;
		m_flDuration = 0;
		m_flStartTime = 0;
	}

#ifdef _MSC_VER
	bool IsFading()
	{
		return Plat_FloatTime() < m_flStartTime + m_flDuration;
	}
#endif

	void FadeTo( int nSequence, float flTarget )
	{
		if ( flTarget != m_flWeight )
		{
			m_flStartTime = Plat_FloatTime();
			m_nSequence = nSequence;
			m_flTarget = flTarget;
			m_flDuration = 0.5f;
		}
	}

	double m_flStartTime;
	float m_flDuration;
	int m_nSequence;
	float m_flWeight;
	float m_flTarget;
};

void CCharacterPreview::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );
}

void CCharacterPreview::Paint()
{
	if ( m_bMaterialsChanged )
	{
		m_hMaterialLock = materials->Lock();
	}

	BaseClass::Paint();

	if ( m_bMaterialsChanged )
	{
		materials->Unlock( m_hMaterialLock );
		m_hMaterialLock = NULL;
		m_bMaterialsChanged = false;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Frames the whole body, turned to flYaw
//-----------------------------------------------------------------------------
void CCharacterPreview::LookAtBody( float flYaw, bool bAnimate )
{
	CStudioHdr studioHdr( g_pMDLCache->GetStudioHdr( m_RootMDL.m_MDL.GetMDL() ), NULL );
	if ( !studioHdr.IsValid() )
		return;

	Vector vecMin = studioHdr.hull_min();
	Vector vecMax = studioHdr.hull_max();
	m_pCameraTween->Start( Vector( -128.0f, 0.0f, ( vecMax.z - vecMin.z ) * 0.5f ), QAngle( 0, flYaw, 0 ), 27, 0.5f );
	m_pLayerFade->FadeTo( m_nLayerSequence, 0.0f );
}

void CCharacterPreview::SetCamera( const Vector &vecOffset, const QAngle &angles, float flFOV, bool bAnimate )
{
	if ( bAnimate )
	{
		m_pCameraTween->Start( vecOffset, angles, flFOV );
	}
	else
	{
		SetCameraOffset( vecOffset );
		SetCameraPositionAndAngles( vec3_origin, angles, true );
		SetCameraFOV( flFOV );
	}
}

void CCharacterPreview::SetMergeModel( const char *pszModel )
{
	if ( m_hMergeMDL != MDLHANDLE_INVALID )
	{
		RemoveMergeMDL( m_hMergeMDL );
	}

	m_hMergeMDL = SetMergeMDL( pszModel );
}

void CCharacterPreview::SetColor( unsigned int nIndex, const Color &color )
{
	if ( nIndex <= ARRAYSIZE( m_Colors ) - 1 )
	{
		m_Colors[nIndex] = color;
	}
}

void CCharacterPreview::UpdateCamera()
{
	if ( !m_pCameraTween->IsDone() )
	{
		SetCameraOffset( m_pCameraTween->GetOffset() );
		SetCameraPositionAndAngles( vec3_origin, m_pCameraTween->GetAngles(), true );
		SetCameraFOV( m_pCameraTween->GetFOV() );
	}
}

void CCharacterPreview::OnTick()
{
	BaseClass::OnTick();

	UpdateCamera();
#ifdef _MSC_VER
	CLayerFade *pFade = m_pLayerFade;

	float t = ( Plat_FloatTime() - pFade->m_flStartTime ) / pFade->m_flDuration;
	float flWeight = 1.0f - fabsf( pFade->m_flTarget - fabsf( t ) );
	pFade->m_flWeight = pFade->IsFading() ? flWeight : pFade->m_flTarget;

	MDLSquenceLayer_t layer;
	layer.m_bNoLoop = true;
	layer.m_flCycleBeganAt = pFade->m_flStartTime;
	layer.m_nSequenceIndex = pFade->m_nSequence;
	layer.m_flWeight = pFade->m_flWeight;
	SetSequenceLayers( &layer, 1 );
}
#else
	UpdateLayer();
}

void CCharacterPreview::UpdateLayer()
{
	CLayerFade *pFade = m_pLayerFade;

	double flNow = Plat_FloatTime();
	double flStartTime = pFade->m_flStartTime;
	float flDuration = pFade->m_flDuration;
	float flTarget = pFade->m_flTarget;

	float flWeight;
	if ( Plat_FloatTime() < pFade->m_flStartTime + pFade->m_flDuration )
	{
		float t = ( flNow - flStartTime ) / flDuration;
		flWeight = 1.0f - fabsf( flTarget - fabsf( t ) );
	}
	else
	{
		flWeight = pFade->m_flTarget;
	}

	MDLSquenceLayer_t layer;
	layer.m_flCycleBeganAt = pFade->m_flStartTime;
	layer.m_nSequenceIndex = pFade->m_nSequence;
	pFade->m_flWeight = flWeight;
	layer.m_bNoLoop = true;
	layer.m_flWeight = flWeight;
	SetSequenceLayers( &layer, 1 );
}
#endif

void CCharacterPreview::UpdateMaterialColors()
{
	if ( !g_pMDLCache->GetStudioHdr( m_RootMDL.m_MDL.GetMDL() ) )
		return;

	float flColors[3][4] = { { 1.0f, 1.0f, 1.0f }, { 1.0f, 1.0f, 1.0f }, { 1.0f, 1.0f, 1.0f } };
	const char *pszColorVars[3] = { "$primarycolor", "$secondarycolor", "$tertiarycolor" };

	for ( int i = 0; i < m_nMaterials; i++ )
	{
		if ( !m_pMaterials[i] )
			continue;

		for ( int j = 0; j < 3; j++ )
		{
			bool bFound;
			IMaterialVar *pVar = m_pMaterials[i]->FindVar( pszColorVars[j], &bFound, false );
			if ( bFound )
			{
				pVar->SetVecValue( flColors[j][0], flColors[j][1], flColors[j][2], flColors[j][3] );
			}
		}
	}
}

void CCharacterPreview::PrePaint3D( IMatRenderContext *pRenderContext )
{
	UpdateMaterialColors();
}

//-----------------------------------------------------------------------------
// Purpose: Camera offset that frames the "eyes" attachment
//-----------------------------------------------------------------------------
Vector CCharacterPreview::GetEyePosition()
{
	CStudioHdr studioHdr( g_pMDLCache->GetStudioHdr( m_RootMDL.m_MDL.GetMDL() ), NULL );

	Vector vecMin = studioHdr.hull_min();
	Vector vecMax = studioHdr.hull_max();
	float flDefaultZ = ( vecMax.z - vecMin.z ) * 0.9 + studioHdr.hull_min().z;

	for ( int i = 0; i < studioHdr.GetNumAttachments(); i++ )
	{
		const mstudioattachment_t &attachment = studioHdr.pAttachment( i );
		int iBone = studioHdr.GetAttachmentBone( i );
		if ( !V_stricmp( attachment.pszName(), "eyes" ) )
		{
			mstudiobone_t *pBone = studioHdr.pBone( iBone );
			if ( pBone )
			{
				matrix3x4_t matBoneToPose, matAttachment;
				MatrixInvert( pBone->poseToBone, matBoneToPose );
				ConcatTransforms( matBoneToPose, attachment.local, matAttachment );

				Vector vecEyes;
				VectorITransform( vec3_origin, matAttachment, vecEyes );
				flDefaultZ = studioHdr.hull_min().z - vecEyes.z;
				break;
			}
		}
	}

	return Vector( 0, 0, flDefaultZ );
}

//-----------------------------------------------------------------------------
// Purpose: Zooms onto the face
//-----------------------------------------------------------------------------
void CCharacterPreview::LookAtFace( bool bAnimate )
{
	Vector vecEyes;
	CStudioHdr studioHdr( g_pMDLCache->GetStudioHdr( m_RootMDL.m_MDL.GetMDL() ), NULL );
	if ( !studioHdr.IsValid() )
		return;

	m_pCameraTween->Start( GetEyePosition() - Vector( 128.0f, 0.0f, 0.0f ), QAngle( 0, 180, 0 ), 4, 0.5f );
	m_pLayerFade->FadeTo( m_nLayerSequence, 1.0f );
}

void CCameraTween::Start( const Vector &vecOffset, const QAngle &angles, int nFOV, float flDuration )
{
	Vector vecPos;
	m_pPanel->GetCameraPositionAndAngles( vecPos, m_angStart );
	m_angEnd = angles;
	m_pPanel->GetCameraOffset( m_vecStartOffset );
	m_vecEndOffset = vecOffset;
	m_flEndFOV = nFOV;
	m_flStartFOV = m_pPanel->GetCameraFOV();
	m_flStartTime = Plat_FloatTime();
	m_flDuration = flDuration;
	m_bDone = false;
}

int CCharacterPreview::FindSequence( const char *pszName )
{
	CStudioHdr studioHdr( g_pMDLCache->GetStudioHdr( m_RootMDL.m_MDL.GetMDL() ), NULL );

	int nCount = studioHdr.GetNumSeq();
	for ( int i = 0; i < nCount; i++ )
	{
		if ( !V_strcmp( pszName, studioHdr.pSeqdesc( i ).pszActivityName() ) )
			return i;
	}

	return 0;
}

void CCharacterPreview::SetModel( const char *pszModel, const char *pszIdleSequence, const char *pszLayerSequence )
{
	BaseClass::SetMDL( pszModel );

	m_nIdleSequence = FindSequence( pszIdleSequence );
	m_nLayerSequence = FindSequence( pszLayerSequence );
	SetSequence( m_nIdleSequence );

	UpdateMaterials();
	m_bMaterialsChanged = true;
}

void CCharacterPreview::UpdateMaterials()
{
	studiohdr_t *pStudioHdr = g_pMDLCache->GetStudioHdr( m_RootMDL.m_MDL.GetMDL() );
	memset( m_pMaterials, 0, sizeof( m_pMaterials ) );
	m_nMaterials = vgui::StudioRender()->GetMaterialList( pStudioHdr, ARRAYSIZE( m_pMaterials ), m_pMaterials );
}

bool CCharacterPreview::HasMaterialsChanged()
{
	return m_bMaterialsChanged;
}

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CCharacterPreview::CCharacterPreview( vgui::Panel *parent, const char *pName ) : BaseClass( parent, pName )
{
	SetGroundGrid( true );

	m_pCameraTween = new CCameraTween( this );
	m_pLayerFade = new CLayerFade;
	m_hMergeMDL = MDLHANDLE_INVALID;

	memset( m_pMaterials, 0, sizeof( m_pMaterials ) );

	for ( int i = 0; i < ARRAYSIZE( m_Colors ); i++ )
	{
		m_Colors[i].SetColor( 255, 255, 255, 255 );
	}

	m_bMaterialsChanged = false;
}

DECLARE_BUILD_FACTORY( CCharacterPreview );

CCharacterPreview::~CCharacterPreview()
{
	delete m_pCameraTween;
	delete m_pLayerFade;
}

void CCharacterPreview::RemoveMergeModel( const char *pszModel )
{
	CUtlString strModel( pszModel );
	unsigned short i = m_MergeModels.Find( strModel );
	if ( !m_MergeModels.IsValidIndex( i ) )
		return;

	RemoveMergeMDL( m_MergeModels[i] );
	m_MergeModels.RemoveAt( i );
}

void CCharacterPreview::AddMergeModel( const char *pszModel )
{
	MDLHandle_t hMDL = SetMergeMDL( pszModel );
	m_MergeModels.InsertOrReplace( CUtlString( pszModel ), hMDL );
}
