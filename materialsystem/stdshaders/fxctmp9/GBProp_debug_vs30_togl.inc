#include "shaderlib/cshader.h"
class gbprop_debug_vs30_togl_Static_Index
{
private:
	int m_nTREESWAY;
#ifdef _DEBUG
	bool m_bTREESWAY;
#endif
public:
	void SetTREESWAY( int i )
	{
		Assert( i >= 0 && i <= 2 );
		m_nTREESWAY = i;
#ifdef _DEBUG
		m_bTREESWAY = true;
#endif
	}
	void SetTREESWAY( bool i )
	{
		m_nTREESWAY = i ? 1 : 0;
#ifdef _DEBUG
		m_bTREESWAY = true;
#endif
	}
private:
	int m_nSEAMLESS;
#ifdef _DEBUG
	bool m_bSEAMLESS;
#endif
public:
	void SetSEAMLESS( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nSEAMLESS = i;
#ifdef _DEBUG
		m_bSEAMLESS = true;
#endif
	}
	void SetSEAMLESS( bool i )
	{
		m_nSEAMLESS = i ? 1 : 0;
#ifdef _DEBUG
		m_bSEAMLESS = true;
#endif
	}
public:
	gbprop_debug_vs30_togl_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bTREESWAY = true;
#endif // _DEBUG
		m_nTREESWAY = 0;
#ifdef _DEBUG
		m_bSEAMLESS = false;
#endif // _DEBUG
		m_nSEAMLESS = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bTREESWAY && m_bSEAMLESS;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 8 * m_nTREESWAY ) + ( 24 * m_nSEAMLESS ) + 0;
	}
};
#define shaderStaticTest_gbprop_debug_vs30_togl vsh_forgot_to_set_static_SEAMLESS + vsh_forgot_to_set_static_TREESWAY + 0
class gbprop_debug_vs30_togl_Dynamic_Index
{
private:
	int m_nCOMPRESSED_VERTS;
#ifdef _DEBUG
	bool m_bCOMPRESSED_VERTS;
#endif
public:
	void SetCOMPRESSED_VERTS( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nCOMPRESSED_VERTS = i;
#ifdef _DEBUG
		m_bCOMPRESSED_VERTS = true;
#endif
	}
	void SetCOMPRESSED_VERTS( bool i )
	{
		m_nCOMPRESSED_VERTS = i ? 1 : 0;
#ifdef _DEBUG
		m_bCOMPRESSED_VERTS = true;
#endif
	}
private:
	int m_nSKINNING;
#ifdef _DEBUG
	bool m_bSKINNING;
#endif
public:
	void SetSKINNING( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nSKINNING = i;
#ifdef _DEBUG
		m_bSKINNING = true;
#endif
	}
	void SetSKINNING( bool i )
	{
		m_nSKINNING = i ? 1 : 0;
#ifdef _DEBUG
		m_bSKINNING = true;
#endif
	}
private:
	int m_nMORPHING;
#ifdef _DEBUG
	bool m_bMORPHING;
#endif
public:
	void SetMORPHING( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nMORPHING = i;
#ifdef _DEBUG
		m_bMORPHING = true;
#endif
	}
	void SetMORPHING( bool i )
	{
		m_nMORPHING = i ? 1 : 0;
#ifdef _DEBUG
		m_bMORPHING = true;
#endif
	}
private:
	int m_nSTATIC_LIGHTING;
#ifdef _DEBUG
	bool m_bSTATIC_LIGHTING;
#endif
public:
	void SetSTATIC_LIGHTING( int i )
	{
		Assert( i >= 0 && i <= 0 );
		m_nSTATIC_LIGHTING = i;
#ifdef _DEBUG
		m_bSTATIC_LIGHTING = true;
#endif
	}
	void SetSTATIC_LIGHTING( bool i )
	{
		m_nSTATIC_LIGHTING = i ? 1 : 0;
#ifdef _DEBUG
		m_bSTATIC_LIGHTING = true;
#endif
	}
public:
	gbprop_debug_vs30_togl_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
	{
#ifdef _DEBUG
		m_bCOMPRESSED_VERTS = false;
#endif // _DEBUG
		m_nCOMPRESSED_VERTS = 0;
#ifdef _DEBUG
		m_bSKINNING = false;
#endif // _DEBUG
		m_nSKINNING = 0;
#ifdef _DEBUG
		m_bMORPHING = false;
#endif // _DEBUG
		m_nMORPHING = 0;
#ifdef _DEBUG
		m_bSTATIC_LIGHTING = false;
#endif // _DEBUG
		m_nSTATIC_LIGHTING = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllDynamicVarsDefined = m_bCOMPRESSED_VERTS && m_bSKINNING && m_bMORPHING && m_bSTATIC_LIGHTING;
		Assert( bAllDynamicVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nCOMPRESSED_VERTS ) + ( 2 * m_nSKINNING ) + ( 4 * m_nMORPHING ) + ( 8 * m_nSTATIC_LIGHTING ) + 0;
	}
};
#define shaderDynamicTest_gbprop_debug_vs30_togl vsh_forgot_to_set_dynamic_COMPRESSED_VERTS + vsh_forgot_to_set_dynamic_SKINNING + vsh_forgot_to_set_dynamic_MORPHING + vsh_forgot_to_set_dynamic_STATIC_LIGHTING + 0

static const ShaderComboInformation_t s_DynamicComboArray_GBProp_debug_vs30_togl[4] = 
{
	{ "COMPRESSED_VERTS", 0, 1 },
	{ "SKINNING", 0, 1 },
	{ "MORPHING", 0, 1 },
	{ "STATIC_LIGHTING", 0, 0 },
};

static const ShaderComboInformation_t s_StaticComboArray_GBProp_debug_vs30_togl[2] = 
{
	{ "TREESWAY", 0, 2 },
	{ "SEAMLESS", 0, 1 },
};
static const ShaderComboSemantics_t GBProp_debug_vs30_togl_combos =
{
	"GBProp_debug_vs30_togl", s_DynamicComboArray_GBProp_debug_vs30_togl, 4, s_StaticComboArray_GBProp_debug_vs30_togl, 2 
};

class ConstructMe_GBProp_debug_vs30_togl
{
public:
	ConstructMe_GBProp_debug_vs30_togl()
	{
		GetShaderDLL()->AddShaderComboInformation( &GBProp_debug_vs30_togl_combos );
	}
};

static ConstructMe_GBProp_debug_vs30_togl s_ConstructMe_GBProp_debug_vs30_togl;
