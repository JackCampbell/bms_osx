#include "shaderlib/cshader.h"
class gb4way_ps30_togl_Static_Index
{
private:
	int m_nBUMPMAP_COUNT;
#ifdef _DEBUG
	bool m_bBUMPMAP_COUNT;
#endif
public:
	void SetBUMPMAP_COUNT( int i )
	{
		Assert( i >= 0 && i <= 4 );
		m_nBUMPMAP_COUNT = i;
#ifdef _DEBUG
		m_bBUMPMAP_COUNT = true;
#endif
	}
	void SetBUMPMAP_COUNT( bool i )
	{
		m_nBUMPMAP_COUNT = i ? 1 : 0;
#ifdef _DEBUG
		m_bBUMPMAP_COUNT = true;
#endif
	}
private:
	int m_nBUMPMAP;
#ifdef _DEBUG
	bool m_bBUMPMAP;
#endif
public:
	void SetBUMPMAP( int i )
	{
		Assert( i >= 0 && i <= 2 );
		m_nBUMPMAP = i;
#ifdef _DEBUG
		m_bBUMPMAP = true;
#endif
	}
	void SetBUMPMAP( bool i )
	{
		m_nBUMPMAP = i ? 1 : 0;
#ifdef _DEBUG
		m_bBUMPMAP = true;
#endif
	}
private:
	int m_nCUBEMAP;
#ifdef _DEBUG
	bool m_bCUBEMAP;
#endif
public:
	void SetCUBEMAP( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nCUBEMAP = i;
#ifdef _DEBUG
		m_bCUBEMAP = true;
#endif
	}
	void SetCUBEMAP( bool i )
	{
		m_nCUBEMAP = i ? 1 : 0;
#ifdef _DEBUG
		m_bCUBEMAP = true;
#endif
	}
private:
	int m_nBASEALPHAENVMAPMASK;
#ifdef _DEBUG
	bool m_bBASEALPHAENVMAPMASK;
#endif
public:
	void SetBASEALPHAENVMAPMASK( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nBASEALPHAENVMAPMASK = i;
#ifdef _DEBUG
		m_bBASEALPHAENVMAPMASK = true;
#endif
	}
	void SetBASEALPHAENVMAPMASK( bool i )
	{
		m_nBASEALPHAENVMAPMASK = i ? 1 : 0;
#ifdef _DEBUG
		m_bBASEALPHAENVMAPMASK = true;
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
private:
	int m_nTEXTURE3_BLENDMODE;
#ifdef _DEBUG
	bool m_bTEXTURE3_BLENDMODE;
#endif
public:
	void SetTEXTURE3_BLENDMODE( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nTEXTURE3_BLENDMODE = i;
#ifdef _DEBUG
		m_bTEXTURE3_BLENDMODE = true;
#endif
	}
	void SetTEXTURE3_BLENDMODE( bool i )
	{
		m_nTEXTURE3_BLENDMODE = i ? 1 : 0;
#ifdef _DEBUG
		m_bTEXTURE3_BLENDMODE = true;
#endif
	}
private:
	int m_nTEXTURE4_BLENDMODE;
#ifdef _DEBUG
	bool m_bTEXTURE4_BLENDMODE;
#endif
public:
	void SetTEXTURE4_BLENDMODE( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nTEXTURE4_BLENDMODE = i;
#ifdef _DEBUG
		m_bTEXTURE4_BLENDMODE = true;
#endif
	}
	void SetTEXTURE4_BLENDMODE( bool i )
	{
		m_nTEXTURE4_BLENDMODE = i ? 1 : 0;
#ifdef _DEBUG
		m_bTEXTURE4_BLENDMODE = true;
#endif
	}
private:
	int m_nDETAIL_BLEND_MODE;
#ifdef _DEBUG
	bool m_bDETAIL_BLEND_MODE;
#endif
public:
	void SetDETAIL_BLEND_MODE( int i )
	{
		Assert( i >= 0 && i <= 12 );
		m_nDETAIL_BLEND_MODE = i;
#ifdef _DEBUG
		m_bDETAIL_BLEND_MODE = true;
#endif
	}
	void SetDETAIL_BLEND_MODE( bool i )
	{
		m_nDETAIL_BLEND_MODE = i ? 1 : 0;
#ifdef _DEBUG
		m_bDETAIL_BLEND_MODE = true;
#endif
	}
private:
	int m_nMOSS;
#ifdef _DEBUG
	bool m_bMOSS;
#endif
public:
	void SetMOSS( int i )
	{
		Assert( i >= 0 && i <= 0 );
		m_nMOSS = i;
#ifdef _DEBUG
		m_bMOSS = true;
#endif
	}
	void SetMOSS( bool i )
	{
		m_nMOSS = i ? 1 : 0;
#ifdef _DEBUG
		m_bMOSS = true;
#endif
	}
private:
	int m_nNEW_SPECMAP;
#ifdef _DEBUG
	bool m_bNEW_SPECMAP;
#endif
public:
	void SetNEW_SPECMAP( int i )
	{
		Assert( i >= 0 && i <= 0 );
		m_nNEW_SPECMAP = i;
#ifdef _DEBUG
		m_bNEW_SPECMAP = true;
#endif
	}
	void SetNEW_SPECMAP( bool i )
	{
		m_nNEW_SPECMAP = i ? 1 : 0;
#ifdef _DEBUG
		m_bNEW_SPECMAP = true;
#endif
	}
private:
	int m_nSHADER_SPECIAL_MODE;
#ifdef _DEBUG
	bool m_bSHADER_SPECIAL_MODE;
#endif
public:
	void SetSHADER_SPECIAL_MODE( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nSHADER_SPECIAL_MODE = i;
#ifdef _DEBUG
		m_bSHADER_SPECIAL_MODE = true;
#endif
	}
	void SetSHADER_SPECIAL_MODE( bool i )
	{
		m_nSHADER_SPECIAL_MODE = i ? 1 : 0;
#ifdef _DEBUG
		m_bSHADER_SPECIAL_MODE = true;
#endif
	}
private:
	int m_nUSE_FAST_NORMALS;
#ifdef _DEBUG
	bool m_bUSE_FAST_NORMALS;
#endif
public:
	void SetUSE_FAST_NORMALS( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nUSE_FAST_NORMALS = i;
#ifdef _DEBUG
		m_bUSE_FAST_NORMALS = true;
#endif
	}
	void SetUSE_FAST_NORMALS( bool i )
	{
		m_nUSE_FAST_NORMALS = i ? 1 : 0;
#ifdef _DEBUG
		m_bUSE_FAST_NORMALS = true;
#endif
	}
public:
	gb4way_ps30_togl_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bBUMPMAP_COUNT = false;
#endif // _DEBUG
		m_nBUMPMAP_COUNT = 0;
#ifdef _DEBUG
		m_bBUMPMAP = false;
#endif // _DEBUG
		m_nBUMPMAP = 0;
#ifdef _DEBUG
		m_bCUBEMAP = false;
#endif // _DEBUG
		m_nCUBEMAP = 0;
#ifdef _DEBUG
		m_bBASEALPHAENVMAPMASK = false;
#endif // _DEBUG
		m_nBASEALPHAENVMAPMASK = 0;
#ifdef _DEBUG
		m_bSEAMLESS = false;
#endif // _DEBUG
		m_nSEAMLESS = 0;
#ifdef _DEBUG
		m_bTEXTURE3_BLENDMODE = false;
#endif // _DEBUG
		m_nTEXTURE3_BLENDMODE = 0;
#ifdef _DEBUG
		m_bTEXTURE4_BLENDMODE = false;
#endif // _DEBUG
		m_nTEXTURE4_BLENDMODE = 0;
#ifdef _DEBUG
		m_bDETAIL_BLEND_MODE = false;
#endif // _DEBUG
		m_nDETAIL_BLEND_MODE = 0;
#ifdef _DEBUG
		m_bMOSS = false;
#endif // _DEBUG
		m_nMOSS = 0;
#ifdef _DEBUG
		m_bNEW_SPECMAP = false;
#endif // _DEBUG
		m_nNEW_SPECMAP = 0;
#ifdef _DEBUG
		m_bSHADER_SPECIAL_MODE = false;
#endif // _DEBUG
		m_nSHADER_SPECIAL_MODE = 0;
#ifdef _DEBUG
		m_bUSE_FAST_NORMALS = false;
#endif // _DEBUG
		m_nUSE_FAST_NORMALS = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bBUMPMAP_COUNT && m_bBUMPMAP && m_bCUBEMAP && m_bBASEALPHAENVMAPMASK && m_bSEAMLESS && m_bTEXTURE3_BLENDMODE && m_bTEXTURE4_BLENDMODE && m_bDETAIL_BLEND_MODE && m_bMOSS && m_bNEW_SPECMAP && m_bSHADER_SPECIAL_MODE && m_bUSE_FAST_NORMALS;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 192 * m_nBUMPMAP_COUNT ) + ( 960 * m_nBUMPMAP ) + ( 2880 * m_nCUBEMAP ) + ( 5760 * m_nBASEALPHAENVMAPMASK ) + ( 11520 * m_nSEAMLESS ) + ( 23040 * m_nTEXTURE3_BLENDMODE ) + ( 46080 * m_nTEXTURE4_BLENDMODE ) + ( 92160 * m_nDETAIL_BLEND_MODE ) + ( 1198080 * m_nMOSS ) + ( 1198080 * m_nNEW_SPECMAP ) + ( 1198080 * m_nSHADER_SPECIAL_MODE ) + ( 2396160 * m_nUSE_FAST_NORMALS ) + 0;
	}
};
#define shaderStaticTest_gb4way_ps30_togl psh_forgot_to_set_static_BUMPMAP_COUNT + psh_forgot_to_set_static_BUMPMAP + psh_forgot_to_set_static_CUBEMAP + psh_forgot_to_set_static_BASEALPHAENVMAPMASK + psh_forgot_to_set_static_SEAMLESS + psh_forgot_to_set_static_TEXTURE3_BLENDMODE + psh_forgot_to_set_static_TEXTURE4_BLENDMODE + psh_forgot_to_set_static_DETAIL_BLEND_MODE + psh_forgot_to_set_static_MOSS + psh_forgot_to_set_static_NEW_SPECMAP + psh_forgot_to_set_static_SHADER_SPECIAL_MODE + psh_forgot_to_set_static_USE_FAST_NORMALS + 0
class gb4way_ps30_togl_Dynamic_Index
{
private:
	int m_nFASTPATHENVMAPCONTRAST;
#ifdef _DEBUG
	bool m_bFASTPATHENVMAPCONTRAST;
#endif
public:
	void SetFASTPATHENVMAPCONTRAST( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nFASTPATHENVMAPCONTRAST = i;
#ifdef _DEBUG
		m_bFASTPATHENVMAPCONTRAST = true;
#endif
	}
	void SetFASTPATHENVMAPCONTRAST( bool i )
	{
		m_nFASTPATHENVMAPCONTRAST = i ? 1 : 0;
#ifdef _DEBUG
		m_bFASTPATHENVMAPCONTRAST = true;
#endif
	}
private:
	int m_nFASTPATH;
#ifdef _DEBUG
	bool m_bFASTPATH;
#endif
public:
	void SetFASTPATH( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nFASTPATH = i;
#ifdef _DEBUG
		m_bFASTPATH = true;
#endif
	}
	void SetFASTPATH( bool i )
	{
		m_nFASTPATH = i ? 1 : 0;
#ifdef _DEBUG
		m_bFASTPATH = true;
#endif
	}
private:
	int m_nWRITEWATERFOGTODESTALPHA;
#ifdef _DEBUG
	bool m_bWRITEWATERFOGTODESTALPHA;
#endif
public:
	void SetWRITEWATERFOGTODESTALPHA( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nWRITEWATERFOGTODESTALPHA = i;
#ifdef _DEBUG
		m_bWRITEWATERFOGTODESTALPHA = true;
#endif
	}
	void SetWRITEWATERFOGTODESTALPHA( bool i )
	{
		m_nWRITEWATERFOGTODESTALPHA = i ? 1 : 0;
#ifdef _DEBUG
		m_bWRITEWATERFOGTODESTALPHA = true;
#endif
	}
private:
	int m_nWRITE_DEPTH_TO_DESTALPHA;
#ifdef _DEBUG
	bool m_bWRITE_DEPTH_TO_DESTALPHA;
#endif
public:
	void SetWRITE_DEPTH_TO_DESTALPHA( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nWRITE_DEPTH_TO_DESTALPHA = i;
#ifdef _DEBUG
		m_bWRITE_DEPTH_TO_DESTALPHA = true;
#endif
	}
	void SetWRITE_DEPTH_TO_DESTALPHA( bool i )
	{
		m_nWRITE_DEPTH_TO_DESTALPHA = i ? 1 : 0;
#ifdef _DEBUG
		m_bWRITE_DEPTH_TO_DESTALPHA = true;
#endif
	}
private:
	int m_nCASCADED_SHADOW_MAPPING;
#ifdef _DEBUG
	bool m_bCASCADED_SHADOW_MAPPING;
#endif
public:
	void SetCASCADED_SHADOW_MAPPING( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nCASCADED_SHADOW_MAPPING = i;
#ifdef _DEBUG
		m_bCASCADED_SHADOW_MAPPING = true;
#endif
	}
	void SetCASCADED_SHADOW_MAPPING( bool i )
	{
		m_nCASCADED_SHADOW_MAPPING = i ? 1 : 0;
#ifdef _DEBUG
		m_bCASCADED_SHADOW_MAPPING = true;
#endif
	}
private:
	int m_nPIXELFOGTYPE;
#ifdef _DEBUG
	bool m_bPIXELFOGTYPE;
#endif
public:
	void SetPIXELFOGTYPE( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nPIXELFOGTYPE = i;
#ifdef _DEBUG
		m_bPIXELFOGTYPE = true;
#endif
	}
	void SetPIXELFOGTYPE( bool i )
	{
		m_nPIXELFOGTYPE = i ? 1 : 0;
#ifdef _DEBUG
		m_bPIXELFOGTYPE = true;
#endif
	}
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
public:
	gb4way_ps30_togl_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
	{
#ifdef _DEBUG
		m_bFASTPATHENVMAPCONTRAST = false;
#endif // _DEBUG
		m_nFASTPATHENVMAPCONTRAST = 0;
#ifdef _DEBUG
		m_bFASTPATH = false;
#endif // _DEBUG
		m_nFASTPATH = 0;
#ifdef _DEBUG
		m_bWRITEWATERFOGTODESTALPHA = false;
#endif // _DEBUG
		m_nWRITEWATERFOGTODESTALPHA = 0;
#ifdef _DEBUG
		m_bWRITE_DEPTH_TO_DESTALPHA = false;
#endif // _DEBUG
		m_nWRITE_DEPTH_TO_DESTALPHA = 0;
#ifdef _DEBUG
		m_bCASCADED_SHADOW_MAPPING = false;
#endif // _DEBUG
		m_nCASCADED_SHADOW_MAPPING = 0;
#ifdef _DEBUG
		m_bPIXELFOGTYPE = false;
#endif // _DEBUG
		m_nPIXELFOGTYPE = 0;
#ifdef _DEBUG
		m_bLIGHTBUFFER_QUALITY = false;
#endif // _DEBUG
		m_nLIGHTBUFFER_QUALITY = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllDynamicVarsDefined = m_bFASTPATHENVMAPCONTRAST && m_bFASTPATH && m_bWRITEWATERFOGTODESTALPHA && m_bWRITE_DEPTH_TO_DESTALPHA && m_bCASCADED_SHADOW_MAPPING && m_bPIXELFOGTYPE && m_bLIGHTBUFFER_QUALITY;
		Assert( bAllDynamicVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nFASTPATHENVMAPCONTRAST ) + ( 2 * m_nFASTPATH ) + ( 4 * m_nWRITEWATERFOGTODESTALPHA ) + ( 8 * m_nWRITE_DEPTH_TO_DESTALPHA ) + ( 16 * m_nCASCADED_SHADOW_MAPPING ) + ( 32 * m_nPIXELFOGTYPE ) + ( 64 * m_nLIGHTBUFFER_QUALITY ) + 0;
	}
};
#define shaderDynamicTest_gb4way_ps30_togl psh_forgot_to_set_dynamic_FASTPATHENVMAPCONTRAST + psh_forgot_to_set_dynamic_FASTPATH + psh_forgot_to_set_dynamic_WRITEWATERFOGTODESTALPHA + psh_forgot_to_set_dynamic_WRITE_DEPTH_TO_DESTALPHA + psh_forgot_to_set_dynamic_CASCADED_SHADOW_MAPPING + psh_forgot_to_set_dynamic_PIXELFOGTYPE + psh_forgot_to_set_dynamic_LIGHTBUFFER_QUALITY + 0

static const ShaderComboInformation_t s_DynamicComboArray_GB4way_ps30_togl[7] = 
{
	{ "FASTPATHENVMAPCONTRAST", 0, 1 },
	{ "FASTPATH", 0, 1 },
	{ "WRITEWATERFOGTODESTALPHA", 0, 1 },
	{ "WRITE_DEPTH_TO_DESTALPHA", 0, 1 },
	{ "CASCADED_SHADOW_MAPPING", 0, 1 },
	{ "PIXELFOGTYPE", 0, 1 },
	{ "LIGHTBUFFER_QUALITY", 0, 2 },
};

static const ShaderComboInformation_t s_StaticComboArray_GB4way_ps30_togl[12] = 
{
	{ "BUMPMAP_COUNT", 0, 4 },
	{ "BUMPMAP", 0, 2 },
	{ "CUBEMAP", 0, 1 },
	{ "BASEALPHAENVMAPMASK", 0, 1 },
	{ "SEAMLESS", 0, 1 },
	{ "TEXTURE3_BLENDMODE", 0, 1 },
	{ "TEXTURE4_BLENDMODE", 0, 1 },
	{ "DETAIL_BLEND_MODE", 0, 12 },
	{ "MOSS", 0, 0 },
	{ "NEW_SPECMAP", 0, 0 },
	{ "SHADER_SPECIAL_MODE", 0, 1 },
	{ "USE_FAST_NORMALS", 0, 1 },
};
static const ShaderComboSemantics_t GB4way_ps30_togl_combos =
{
	"GB4way_ps30_togl", s_DynamicComboArray_GB4way_ps30_togl, 7, s_StaticComboArray_GB4way_ps30_togl, 12 
};

class ConstructMe_GB4way_ps30_togl
{
public:
	ConstructMe_GB4way_ps30_togl()
	{
		GetShaderDLL()->AddShaderComboInformation( &GB4way_ps30_togl_combos );
	}
};

static ConstructMe_GB4way_ps30_togl s_ConstructMe_GB4way_ps30_togl;
