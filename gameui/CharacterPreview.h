//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa: 3D preview of the character being edited
//
//=============================================================================//

#ifndef CHARACTERPREVIEW_H
#define CHARACTERPREVIEW_H
#ifdef _WIN32
#pragma once
#endif

#include "matsys_controls/mdlpanel.h"
#include "tier1/utlmap.h"
#include "tier1/utlstring.h"
#include "Color.h"

class IMaterial;
class CCameraTween;
class CLayerFade;

class CCharacterPreview : public CMDLPanel
{
	DECLARE_CLASS_SIMPLE( CCharacterPreview, CMDLPanel );

public:
	CCharacterPreview( vgui::Panel *parent, const char *pName );
	virtual ~CCharacterPreview();

	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void Paint();
	virtual void OnTick();

	void LookAtBody( float flYaw, bool bAnimate );
	void LookAtFace( bool bAnimate );
	void SetCamera( const Vector &vecOffset, const QAngle &angles, float flFOV, bool bAnimate );

	void SetModel( const char *pszModel, const char *pszIdleSequence, const char *pszLayerSequence );
	void SetMergeModel( const char *pszModel );
	void AddMergeModel( const char *pszModel );
	void RemoveMergeModel( const char *pszModel );
	void SetColor( unsigned int nIndex, const Color &color );

	void UpdateMaterials();
	bool HasMaterialsChanged();

	Vector GetEyePosition();
	int FindSequence( const char *pszName );

	MDLHandle_t GetMDLHandle() const { return m_RootMDL.m_MDL.GetMDL(); }
	studiohdr_t *GetStudioHdr() const { return g_pMDLCache->GetStudioHdr( m_RootMDL.m_MDL.GetMDL() ); }
	friend class CCharacterDialog;
	friend class CCharacterSubTab;
	void SetFlexControl( int nIndex, float flValue ) { m_RootMDL.m_MDL.m_pFlexControls[nIndex] = flValue; }

private:
	virtual void PrePaint3D( IMatRenderContext *pRenderContext );

	void UpdateCamera();
#ifndef _MSC_VER
	void UpdateLayer();
#endif
	void UpdateMaterialColors();

	CCameraTween *m_pCameraTween;
	CLayerFade *m_pLayerFade;
	int m_nLayerSequence;
	int m_nIdleSequence;
	Color m_Colors[3];
	IMaterial *m_pMaterials[32];
	int m_nMaterials;
	MDLHandle_t m_hMergeMDL;
	CUtlMap< CUtlString, MDLHandle_t > m_MergeModels;
	bool m_bMaterialsChanged;
	MaterialLock_t m_hMaterialLock;
};

#endif // CHARACTERPREVIEW_H
