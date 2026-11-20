#include "shaderlib/cshader.h"
class gbskin_debug_ps30_togl_Static_Index
{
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
	int m_nSELFILLUM;
#ifdef _DEBUG
	bool m_bSELFILLUM;
#endif
public:
	void SetSELFILLUM( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nSELFILLUM = i;
#ifdef _DEBUG
		m_bSELFILLUM = true;
#endif
	}
	void SetSELFILLUM( bool i )
	{
		m_nSELFILLUM = i ? 1 : 0;
#ifdef _DEBUG
		m_bSELFILLUM = true;
#endif
	}
private:
	int m_nSELFILLUMFRESNEL;
#ifdef _DEBUG
	bool m_bSELFILLUMFRESNEL;
#endif
public:
	void SetSELFILLUMFRESNEL( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nSELFILLUMFRESNEL = i;
#ifdef _DEBUG
		m_bSELFILLUMFRESNEL = true;
#endif
	}
	void SetSELFILLUMFRESNEL( bool i )
	{
		m_nSELFILLUMFRESNEL = i ? 1 : 0;
#ifdef _DEBUG
		m_bSELFILLUMFRESNEL = true;
#endif
	}
private:
	int m_nLIGHTWARPTEXTURE;
#ifdef _DEBUG
	bool m_bLIGHTWARPTEXTURE;
#endif
public:
	void SetLIGHTWARPTEXTURE( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nLIGHTWARPTEXTURE = i;
#ifdef _DEBUG
		m_bLIGHTWARPTEXTURE = true;
#endif
	}
	void SetLIGHTWARPTEXTURE( bool i )
	{
		m_nLIGHTWARPTEXTURE = i ? 1 : 0;
#ifdef _DEBUG
		m_bLIGHTWARPTEXTURE = true;
#endif
	}
private:
	int m_nPHONGWARPTEXTURE;
#ifdef _DEBUG
	bool m_bPHONGWARPTEXTURE;
#endif
public:
	void SetPHONGWARPTEXTURE( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nPHONGWARPTEXTURE = i;
#ifdef _DEBUG
		m_bPHONGWARPTEXTURE = true;
#endif
	}
	void SetPHONGWARPTEXTURE( bool i )
	{
		m_nPHONGWARPTEXTURE = i ? 1 : 0;
#ifdef _DEBUG
		m_bPHONGWARPTEXTURE = true;
#endif
	}
private:
	int m_nWRINKLEMAP;
#ifdef _DEBUG
	bool m_bWRINKLEMAP;
#endif
public:
	void SetWRINKLEMAP( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nWRINKLEMAP = i;
#ifdef _DEBUG
		m_bWRINKLEMAP = true;
#endif
	}
	void SetWRINKLEMAP( bool i )
	{
		m_nWRINKLEMAP = i ? 1 : 0;
#ifdef _DEBUG
		m_bWRINKLEMAP = true;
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
		Assert( i >= 0 && i <= 6 );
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
	int m_nDETAILTEXTURE;
#ifdef _DEBUG
	bool m_bDETAILTEXTURE;
#endif
public:
	void SetDETAILTEXTURE( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nDETAILTEXTURE = i;
#ifdef _DEBUG
		m_bDETAILTEXTURE = true;
#endif
	}
	void SetDETAILTEXTURE( bool i )
	{
		m_nDETAILTEXTURE = i ? 1 : 0;
#ifdef _DEBUG
		m_bDETAILTEXTURE = true;
#endif
	}
private:
	int m_nRIMLIGHT;
#ifdef _DEBUG
	bool m_bRIMLIGHT;
#endif
public:
	void SetRIMLIGHT( int i )
	{
		Assert( i >= 0 && i <= 0 );
		m_nRIMLIGHT = i;
#ifdef _DEBUG
		m_bRIMLIGHT = true;
#endif
	}
	void SetRIMLIGHT( bool i )
	{
		m_nRIMLIGHT = i ? 1 : 0;
#ifdef _DEBUG
		m_bRIMLIGHT = true;
#endif
	}
private:
	int m_nFASTPATH_NOBUMP;
#ifdef _DEBUG
	bool m_bFASTPATH_NOBUMP;
#endif
public:
	void SetFASTPATH_NOBUMP( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nFASTPATH_NOBUMP = i;
#ifdef _DEBUG
		m_bFASTPATH_NOBUMP = true;
#endif
	}
	void SetFASTPATH_NOBUMP( bool i )
	{
		m_nFASTPATH_NOBUMP = i ? 1 : 0;
#ifdef _DEBUG
		m_bFASTPATH_NOBUMP = true;
#endif
	}
private:
	int m_nBLENDTINTBYBASEALPHA;
#ifdef _DEBUG
	bool m_bBLENDTINTBYBASEALPHA;
#endif
public:
	void SetBLENDTINTBYBASEALPHA( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nBLENDTINTBYBASEALPHA = i;
#ifdef _DEBUG
		m_bBLENDTINTBYBASEALPHA = true;
#endif
	}
	void SetBLENDTINTBYBASEALPHA( bool i )
	{
		m_nBLENDTINTBYBASEALPHA = i ? 1 : 0;
#ifdef _DEBUG
		m_bBLENDTINTBYBASEALPHA = true;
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
	int m_nWEBBURN;
#ifdef _DEBUG
	bool m_bWEBBURN;
#endif
public:
	void SetWEBBURN( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nWEBBURN = i;
#ifdef _DEBUG
		m_bWEBBURN = true;
#endif
	}
	void SetWEBBURN( bool i )
	{
		m_nWEBBURN = i ? 1 : 0;
#ifdef _DEBUG
		m_bWEBBURN = true;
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
	int m_nPOM;
#ifdef _DEBUG
	bool m_bPOM;
#endif
public:
	void SetPOM( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nPOM = i;
#ifdef _DEBUG
		m_bPOM = true;
#endif
	}
	void SetPOM( bool i )
	{
		m_nPOM = i ? 1 : 0;
#ifdef _DEBUG
		m_bPOM = true;
#endif
	}
public:
	gbskin_debug_ps30_togl_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bCUBEMAP = false;
#endif // _DEBUG
		m_nCUBEMAP = 0;
#ifdef _DEBUG
		m_bSELFILLUM = false;
#endif // _DEBUG
		m_nSELFILLUM = 0;
#ifdef _DEBUG
		m_bSELFILLUMFRESNEL = false;
#endif // _DEBUG
		m_nSELFILLUMFRESNEL = 0;
#ifdef _DEBUG
		m_bLIGHTWARPTEXTURE = false;
#endif // _DEBUG
		m_nLIGHTWARPTEXTURE = 0;
#ifdef _DEBUG
		m_bPHONGWARPTEXTURE = false;
#endif // _DEBUG
		m_nPHONGWARPTEXTURE = 0;
#ifdef _DEBUG
		m_bWRINKLEMAP = false;
#endif // _DEBUG
		m_nWRINKLEMAP = 0;
#ifdef _DEBUG
		m_bDETAIL_BLEND_MODE = false;
#endif // _DEBUG
		m_nDETAIL_BLEND_MODE = 0;
#ifdef _DEBUG
		m_bDETAILTEXTURE = false;
#endif // _DEBUG
		m_nDETAILTEXTURE = 0;
#ifdef _DEBUG
		m_bRIMLIGHT = false;
#endif // _DEBUG
		m_nRIMLIGHT = 0;
#ifdef _DEBUG
		m_bFASTPATH_NOBUMP = false;
#endif // _DEBUG
		m_nFASTPATH_NOBUMP = 0;
#ifdef _DEBUG
		m_bBLENDTINTBYBASEALPHA = false;
#endif // _DEBUG
		m_nBLENDTINTBYBASEALPHA = 0;
#ifdef _DEBUG
		m_bMOSS = false;
#endif // _DEBUG
		m_nMOSS = 0;
#ifdef _DEBUG
		m_bWEBBURN = false;
#endif // _DEBUG
		m_nWEBBURN = 0;
#ifdef _DEBUG
		m_bSHADER_SPECIAL_MODE = false;
#endif // _DEBUG
		m_nSHADER_SPECIAL_MODE = 0;
#ifdef _DEBUG
		m_bPOM = false;
#endif // _DEBUG
		m_nPOM = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bCUBEMAP && m_bSELFILLUM && m_bSELFILLUMFRESNEL && m_bLIGHTWARPTEXTURE && m_bPHONGWARPTEXTURE && m_bWRINKLEMAP && m_bDETAIL_BLEND_MODE && m_bDETAILTEXTURE && m_bRIMLIGHT && m_bFASTPATH_NOBUMP && m_bBLENDTINTBYBASEALPHA && m_bMOSS && m_bWEBBURN && m_bSHADER_SPECIAL_MODE && m_bPOM;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 48 * m_nCUBEMAP ) + ( 96 * m_nSELFILLUM ) + ( 192 * m_nSELFILLUMFRESNEL ) + ( 384 * m_nLIGHTWARPTEXTURE ) + ( 768 * m_nPHONGWARPTEXTURE ) + ( 1536 * m_nWRINKLEMAP ) + ( 3072 * m_nDETAIL_BLEND_MODE ) + ( 21504 * m_nDETAILTEXTURE ) + ( 43008 * m_nRIMLIGHT ) + ( 43008 * m_nFASTPATH_NOBUMP ) + ( 86016 * m_nBLENDTINTBYBASEALPHA ) + ( 172032 * m_nMOSS ) + ( 172032 * m_nWEBBURN ) + ( 344064 * m_nSHADER_SPECIAL_MODE ) + ( 688128 * m_nPOM ) + 0;
	}
};
#define shaderStaticTest_gbskin_debug_ps30_togl psh_forgot_to_set_static_CUBEMAP + psh_forgot_to_set_static_SELFILLUM + psh_forgot_to_set_static_SELFILLUMFRESNEL + psh_forgot_to_set_static_LIGHTWARPTEXTURE + psh_forgot_to_set_static_PHONGWARPTEXTURE + psh_forgot_to_set_static_WRINKLEMAP + psh_forgot_to_set_static_DETAIL_BLEND_MODE + psh_forgot_to_set_static_DETAILTEXTURE + psh_forgot_to_set_static_RIMLIGHT + psh_forgot_to_set_static_FASTPATH_NOBUMP + psh_forgot_to_set_static_BLENDTINTBYBASEALPHA + psh_forgot_to_set_static_MOSS + psh_forgot_to_set_static_WEBBURN + psh_forgot_to_set_static_SHADER_SPECIAL_MODE + psh_forgot_to_set_static_POM + 0
class gbskin_debug_ps30_togl_Dynamic_Index
{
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
	int m_nPHONG_USE_EXPONENT_FACTOR;
#ifdef _DEBUG
	bool m_bPHONG_USE_EXPONENT_FACTOR;
#endif
public:
	void SetPHONG_USE_EXPONENT_FACTOR( int i )
	{
		Assert( i >= 0 && i <= 0 );
		m_nPHONG_USE_EXPONENT_FACTOR = i;
#ifdef _DEBUG
		m_bPHONG_USE_EXPONENT_FACTOR = true;
#endif
	}
	void SetPHONG_USE_EXPONENT_FACTOR( bool i )
	{
		m_nPHONG_USE_EXPONENT_FACTOR = i ? 1 : 0;
#ifdef _DEBUG
		m_bPHONG_USE_EXPONENT_FACTOR = true;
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
	gbskin_debug_ps30_togl_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
	{
#ifdef _DEBUG
		m_bSTATIC_LIGHTING = false;
#endif // _DEBUG
		m_nSTATIC_LIGHTING = 0;
#ifdef _DEBUG
		m_bWRITEWATERFOGTODESTALPHA = false;
#endif // _DEBUG
		m_nWRITEWATERFOGTODESTALPHA = 0;
#ifdef _DEBUG
		m_bPIXELFOGTYPE = false;
#endif // _DEBUG
		m_nPIXELFOGTYPE = 0;
#ifdef _DEBUG
		m_bWRITE_DEPTH_TO_DESTALPHA = false;
#endif // _DEBUG
		m_nWRITE_DEPTH_TO_DESTALPHA = 0;
#ifdef _DEBUG
		m_bPHONG_USE_EXPONENT_FACTOR = false;
#endif // _DEBUG
		m_nPHONG_USE_EXPONENT_FACTOR = 0;
#ifdef _DEBUG
		m_bCASCADED_SHADOW_MAPPING = false;
#endif // _DEBUG
		m_nCASCADED_SHADOW_MAPPING = 0;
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
		bool bAllDynamicVarsDefined = m_bSTATIC_LIGHTING && m_bWRITEWATERFOGTODESTALPHA && m_bPIXELFOGTYPE && m_bWRITE_DEPTH_TO_DESTALPHA && m_bPHONG_USE_EXPONENT_FACTOR && m_bCASCADED_SHADOW_MAPPING && m_bLIGHTBUFFER_QUALITY;
		Assert( bAllDynamicVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nSTATIC_LIGHTING ) + ( 1 * m_nWRITEWATERFOGTODESTALPHA ) + ( 2 * m_nPIXELFOGTYPE ) + ( 4 * m_nWRITE_DEPTH_TO_DESTALPHA ) + ( 8 * m_nPHONG_USE_EXPONENT_FACTOR ) + ( 8 * m_nCASCADED_SHADOW_MAPPING ) + ( 16 * m_nLIGHTBUFFER_QUALITY ) + 0;
	}
};
#define shaderDynamicTest_gbskin_debug_ps30_togl psh_forgot_to_set_dynamic_STATIC_LIGHTING + psh_forgot_to_set_dynamic_WRITEWATERFOGTODESTALPHA + psh_forgot_to_set_dynamic_PIXELFOGTYPE + psh_forgot_to_set_dynamic_WRITE_DEPTH_TO_DESTALPHA + psh_forgot_to_set_dynamic_PHONG_USE_EXPONENT_FACTOR + psh_forgot_to_set_dynamic_CASCADED_SHADOW_MAPPING + psh_forgot_to_set_dynamic_LIGHTBUFFER_QUALITY + 0

static const ShaderComboInformation_t s_DynamicComboArray_GBSkin_debug_ps30_togl[7] = 
{
	{ "STATIC_LIGHTING", 0, 0 },
	{ "WRITEWATERFOGTODESTALPHA", 0, 1 },
	{ "PIXELFOGTYPE", 0, 1 },
	{ "WRITE_DEPTH_TO_DESTALPHA", 0, 1 },
	{ "PHONG_USE_EXPONENT_FACTOR", 0, 0 },
	{ "CASCADED_SHADOW_MAPPING", 0, 1 },
	{ "LIGHTBUFFER_QUALITY", 0, 2 },
};

static const ShaderComboInformation_t s_StaticComboArray_GBSkin_debug_ps30_togl[15] = 
{
	{ "CUBEMAP", 0, 1 },
	{ "SELFILLUM", 0, 1 },
	{ "SELFILLUMFRESNEL", 0, 1 },
	{ "LIGHTWARPTEXTURE", 0, 1 },
	{ "PHONGWARPTEXTURE", 0, 1 },
	{ "WRINKLEMAP", 0, 1 },
	{ "DETAIL_BLEND_MODE", 0, 6 },
	{ "DETAILTEXTURE", 0, 1 },
	{ "RIMLIGHT", 0, 0 },
	{ "FASTPATH_NOBUMP", 0, 1 },
	{ "BLENDTINTBYBASEALPHA", 0, 1 },
	{ "MOSS", 0, 0 },
	{ "WEBBURN", 0, 1 },
	{ "SHADER_SPECIAL_MODE", 0, 1 },
	{ "POM", 0, 1 },
};
static const ShaderComboSemantics_t GBSkin_debug_ps30_togl_combos =
{
	"GBSkin_debug_ps30_togl", s_DynamicComboArray_GBSkin_debug_ps30_togl, 7, s_StaticComboArray_GBSkin_debug_ps30_togl, 15 
};

class ConstructMe_GBSkin_debug_ps30_togl
{
public:
	ConstructMe_GBSkin_debug_ps30_togl()
	{
		GetShaderDLL()->AddShaderComboInformation( &GBSkin_debug_ps30_togl_combos );
	}
};

static ConstructMe_GBSkin_debug_ps30_togl s_ConstructMe_GBSkin_debug_ps30_togl;
