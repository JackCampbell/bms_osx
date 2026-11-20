#include "shaderlib/cshader.h"
class gblight_ps30_togl_Static_Index
{
private:
	int m_nLIGHT_TYPE;
#ifdef _DEBUG
	bool m_bLIGHT_TYPE;
#endif
public:
	void SetLIGHT_TYPE( int i )
	{
		Assert( i >= 0 && i <= 2 );
		m_nLIGHT_TYPE = i;
#ifdef _DEBUG
		m_bLIGHT_TYPE = true;
#endif
	}
	void SetLIGHT_TYPE( bool i )
	{
		m_nLIGHT_TYPE = i ? 1 : 0;
#ifdef _DEBUG
		m_bLIGHT_TYPE = true;
#endif
	}
private:
	int m_nSHADOW;
#ifdef _DEBUG
	bool m_bSHADOW;
#endif
public:
	void SetSHADOW( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nSHADOW = i;
#ifdef _DEBUG
		m_bSHADOW = true;
#endif
	}
	void SetSHADOW( bool i )
	{
		m_nSHADOW = i ? 1 : 0;
#ifdef _DEBUG
		m_bSHADOW = true;
#endif
	}
private:
	int m_nTEXTLIGHT;
#ifdef _DEBUG
	bool m_bTEXTLIGHT;
#endif
public:
	void SetTEXTLIGHT( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nTEXTLIGHT = i;
#ifdef _DEBUG
		m_bTEXTLIGHT = true;
#endif
	}
	void SetTEXTLIGHT( bool i )
	{
		m_nTEXTLIGHT = i ? 1 : 0;
#ifdef _DEBUG
		m_bTEXTLIGHT = true;
#endif
	}
private:
	int m_nINSIDE_TYPE;
#ifdef _DEBUG
	bool m_bINSIDE_TYPE;
#endif
public:
	void SetINSIDE_TYPE( int i )
	{
		Assert( i >= 0 && i <= 2 );
		m_nINSIDE_TYPE = i;
#ifdef _DEBUG
		m_bINSIDE_TYPE = true;
#endif
	}
	void SetINSIDE_TYPE( bool i )
	{
		m_nINSIDE_TYPE = i ? 1 : 0;
#ifdef _DEBUG
		m_bINSIDE_TYPE = true;
#endif
	}
private:
	int m_nDX_TO_GL_ABSTRACTION;
#ifdef _DEBUG
	bool m_bDX_TO_GL_ABSTRACTION;
#endif
public:
	void SetDX_TO_GL_ABSTRACTION( int i )
	{
		Assert( i >= 0 && i <= 0 );
		m_nDX_TO_GL_ABSTRACTION = i;
#ifdef _DEBUG
		m_bDX_TO_GL_ABSTRACTION = true;
#endif
	}
	void SetDX_TO_GL_ABSTRACTION( bool i )
	{
		m_nDX_TO_GL_ABSTRACTION = i ? 1 : 0;
#ifdef _DEBUG
		m_bDX_TO_GL_ABSTRACTION = true;
#endif
	}
public:
	gblight_ps30_togl_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bLIGHT_TYPE = false;
#endif // _DEBUG
		m_nLIGHT_TYPE = 0;
#ifdef _DEBUG
		m_bSHADOW = false;
#endif // _DEBUG
		m_nSHADOW = 0;
#ifdef _DEBUG
		m_bTEXTLIGHT = false;
#endif // _DEBUG
		m_nTEXTLIGHT = 0;
#ifdef _DEBUG
		m_bINSIDE_TYPE = false;
#endif // _DEBUG
		m_nINSIDE_TYPE = 0;
#ifdef _DEBUG
		m_bDX_TO_GL_ABSTRACTION = false;
#endif // _DEBUG
		m_nDX_TO_GL_ABSTRACTION = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bLIGHT_TYPE && m_bSHADOW && m_bTEXTLIGHT && m_bINSIDE_TYPE && m_bDX_TO_GL_ABSTRACTION;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 576 * m_nLIGHT_TYPE ) + ( 1728 * m_nSHADOW ) + ( 3456 * m_nTEXTLIGHT ) + ( 6912 * m_nINSIDE_TYPE ) + ( 20736 * m_nDX_TO_GL_ABSTRACTION ) + 0;
	}
};
#define shaderStaticTest_gblight_ps30_togl psh_forgot_to_set_static_LIGHT_TYPE + psh_forgot_to_set_static_SHADOW + psh_forgot_to_set_static_TEXTLIGHT + psh_forgot_to_set_static_INSIDE_TYPE + psh_forgot_to_set_static_DX_TO_GL_ABSTRACTION + 0
class gblight_ps30_togl_Dynamic_Index
{
private:
	int m_nLIGHTBUFFER_QUALITY;
#ifdef _DEBUG
	bool m_bLIGHTBUFFER_QUALITY;
#endif
public:
	void SetLIGHTBUFFER_QUALITY( int i )
	{
		Assert( i >= 0 && i <= 2 );
		m_nLIGHTBUFFER_QUALITY = i;
#ifdef _DEBUG
		m_bLIGHTBUFFER_QUALITY = true;
#endif
	}
	void SetLIGHTBUFFER_QUALITY( bool i )
	{
		m_nLIGHTBUFFER_QUALITY = i ? 1 : 0;
#ifdef _DEBUG
		m_bLIGHTBUFFER_QUALITY = true;
#endif
	}
private:
	int m_nGBUFFER_QUALITY;
#ifdef _DEBUG
	bool m_bGBUFFER_QUALITY;
#endif
public:
	void SetGBUFFER_QUALITY( int i )
	{
		Assert( i >= 0 && i <= 2 );
		m_nGBUFFER_QUALITY = i;
#ifdef _DEBUG
		m_bGBUFFER_QUALITY = true;
#endif
	}
	void SetGBUFFER_QUALITY( bool i )
	{
		m_nGBUFFER_QUALITY = i ? 1 : 0;
#ifdef _DEBUG
		m_bGBUFFER_QUALITY = true;
#endif
	}
private:
	int m_nSHADOW_FILTER_QUALITY;
#ifdef _DEBUG
	bool m_bSHADOW_FILTER_QUALITY;
#endif
public:
	void SetSHADOW_FILTER_QUALITY( int i )
	{
		Assert( i >= 0 && i <= 3 );
		m_nSHADOW_FILTER_QUALITY = i;
#ifdef _DEBUG
		m_bSHADOW_FILTER_QUALITY = true;
#endif
	}
	void SetSHADOW_FILTER_QUALITY( bool i )
	{
		m_nSHADOW_FILTER_QUALITY = i ? 1 : 0;
#ifdef _DEBUG
		m_bSHADOW_FILTER_QUALITY = true;
#endif
	}
private:
	int m_nCLIP_RANGE_ENABLED;
#ifdef _DEBUG
	bool m_bCLIP_RANGE_ENABLED;
#endif
public:
	void SetCLIP_RANGE_ENABLED( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nCLIP_RANGE_ENABLED = i;
#ifdef _DEBUG
		m_bCLIP_RANGE_ENABLED = true;
#endif
	}
	void SetCLIP_RANGE_ENABLED( bool i )
	{
		m_nCLIP_RANGE_ENABLED = i ? 1 : 0;
#ifdef _DEBUG
		m_bCLIP_RANGE_ENABLED = true;
#endif
	}
private:
	int m_nCLIP_DIR_ENABLED;
#ifdef _DEBUG
	bool m_bCLIP_DIR_ENABLED;
#endif
public:
	void SetCLIP_DIR_ENABLED( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nCLIP_DIR_ENABLED = i;
#ifdef _DEBUG
		m_bCLIP_DIR_ENABLED = true;
#endif
	}
	void SetCLIP_DIR_ENABLED( bool i )
	{
		m_nCLIP_DIR_ENABLED = i ? 1 : 0;
#ifdef _DEBUG
		m_bCLIP_DIR_ENABLED = true;
#endif
	}
private:
	int m_nDEBUG_NORMALS;
#ifdef _DEBUG
	bool m_bDEBUG_NORMALS;
#endif
public:
	void SetDEBUG_NORMALS( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nDEBUG_NORMALS = i;
#ifdef _DEBUG
		m_bDEBUG_NORMALS = true;
#endif
	}
	void SetDEBUG_NORMALS( bool i )
	{
		m_nDEBUG_NORMALS = i ? 1 : 0;
#ifdef _DEBUG
		m_bDEBUG_NORMALS = true;
#endif
	}
private:
	int m_nFORCE_DIFFUSE_ONLY;
#ifdef _DEBUG
	bool m_bFORCE_DIFFUSE_ONLY;
#endif
public:
	void SetFORCE_DIFFUSE_ONLY( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nFORCE_DIFFUSE_ONLY = i;
#ifdef _DEBUG
		m_bFORCE_DIFFUSE_ONLY = true;
#endif
	}
	void SetFORCE_DIFFUSE_ONLY( bool i )
	{
		m_nFORCE_DIFFUSE_ONLY = i ? 1 : 0;
#ifdef _DEBUG
		m_bFORCE_DIFFUSE_ONLY = true;
#endif
	}
public:
	gblight_ps30_togl_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
	{
#ifdef _DEBUG
		m_bLIGHTBUFFER_QUALITY = false;
#endif // _DEBUG
		m_nLIGHTBUFFER_QUALITY = 0;
#ifdef _DEBUG
		m_bGBUFFER_QUALITY = false;
#endif // _DEBUG
		m_nGBUFFER_QUALITY = 0;
#ifdef _DEBUG
		m_bSHADOW_FILTER_QUALITY = false;
#endif // _DEBUG
		m_nSHADOW_FILTER_QUALITY = 0;
#ifdef _DEBUG
		m_bCLIP_RANGE_ENABLED = false;
#endif // _DEBUG
		m_nCLIP_RANGE_ENABLED = 0;
#ifdef _DEBUG
		m_bCLIP_DIR_ENABLED = false;
#endif // _DEBUG
		m_nCLIP_DIR_ENABLED = 0;
#ifdef _DEBUG
		m_bDEBUG_NORMALS = false;
#endif // _DEBUG
		m_nDEBUG_NORMALS = 0;
#ifdef _DEBUG
		m_bFORCE_DIFFUSE_ONLY = false;
#endif // _DEBUG
		m_nFORCE_DIFFUSE_ONLY = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllDynamicVarsDefined = m_bLIGHTBUFFER_QUALITY && m_bGBUFFER_QUALITY && m_bSHADOW_FILTER_QUALITY && m_bCLIP_RANGE_ENABLED && m_bCLIP_DIR_ENABLED && m_bDEBUG_NORMALS && m_bFORCE_DIFFUSE_ONLY;
		Assert( bAllDynamicVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nLIGHTBUFFER_QUALITY ) + ( 3 * m_nGBUFFER_QUALITY ) + ( 9 * m_nSHADOW_FILTER_QUALITY ) + ( 36 * m_nCLIP_RANGE_ENABLED ) + ( 72 * m_nCLIP_DIR_ENABLED ) + ( 144 * m_nDEBUG_NORMALS ) + ( 288 * m_nFORCE_DIFFUSE_ONLY ) + 0;
	}
};
#define shaderDynamicTest_gblight_ps30_togl psh_forgot_to_set_dynamic_LIGHTBUFFER_QUALITY + psh_forgot_to_set_dynamic_GBUFFER_QUALITY + psh_forgot_to_set_dynamic_SHADOW_FILTER_QUALITY + psh_forgot_to_set_dynamic_CLIP_RANGE_ENABLED + psh_forgot_to_set_dynamic_CLIP_DIR_ENABLED + psh_forgot_to_set_dynamic_DEBUG_NORMALS + psh_forgot_to_set_dynamic_FORCE_DIFFUSE_ONLY + 0

static const ShaderComboInformation_t s_DynamicComboArray_GBLight_ps30_togl[7] = 
{
	{ "LIGHTBUFFER_QUALITY", 0, 2 },
	{ "GBUFFER_QUALITY", 0, 2 },
	{ "SHADOW_FILTER_QUALITY", 0, 3 },
	{ "CLIP_RANGE_ENABLED", 0, 1 },
	{ "CLIP_DIR_ENABLED", 0, 1 },
	{ "DEBUG_NORMALS", 0, 1 },
	{ "FORCE_DIFFUSE_ONLY", 0, 1 },
};

static const ShaderComboInformation_t s_StaticComboArray_GBLight_ps30_togl[5] = 
{
	{ "LIGHT_TYPE", 0, 2 },
	{ "SHADOW", 0, 1 },
	{ "TEXTLIGHT", 0, 1 },
	{ "INSIDE_TYPE", 0, 2 },
	{ "DX_TO_GL_ABSTRACTION", 0, 0 },
};
static const ShaderComboSemantics_t GBLight_ps30_togl_combos =
{
	"GBLight_ps30_togl", s_DynamicComboArray_GBLight_ps30_togl, 7, s_StaticComboArray_GBLight_ps30_togl, 5 
};

class ConstructMe_GBLight_ps30_togl
{
public:
	ConstructMe_GBLight_ps30_togl()
	{
		GetShaderDLL()->AddShaderComboInformation( &GBLight_ps30_togl_combos );
	}
};

static ConstructMe_GBLight_ps30_togl s_ConstructMe_GBLight_ps30_togl;
