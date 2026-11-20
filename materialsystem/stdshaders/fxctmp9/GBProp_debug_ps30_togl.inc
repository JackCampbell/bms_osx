#include "shaderlib/cshader.h"
class gbprop_debug_ps30_togl_Static_Index
{
private:
	int m_nBUMPMAP;
#ifdef _DEBUG
	bool m_bBUMPMAP;
#endif
public:
	void SetBUMPMAP( int i )
	{
		Assert( i >= 0 && i <= 1 );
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
	int m_nNORMALMAPALPHAENVMAPMASK;
#ifdef _DEBUG
	bool m_bNORMALMAPALPHAENVMAPMASK;
#endif
public:
	void SetNORMALMAPALPHAENVMAPMASK( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nNORMALMAPALPHAENVMAPMASK = i;
#ifdef _DEBUG
		m_bNORMALMAPALPHAENVMAPMASK = true;
#endif
	}
	void SetNORMALMAPALPHAENVMAPMASK( bool i )
	{
		m_nNORMALMAPALPHAENVMAPMASK = i ? 1 : 0;
#ifdef _DEBUG
		m_bNORMALMAPALPHAENVMAPMASK = true;
#endif
	}
private:
	int m_nHALFLAMBERT;
#ifdef _DEBUG
	bool m_bHALFLAMBERT;
#endif
public:
	void SetHALFLAMBERT( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nHALFLAMBERT = i;
#ifdef _DEBUG
		m_bHALFLAMBERT = true;
#endif
	}
	void SetHALFLAMBERT( bool i )
	{
		m_nHALFLAMBERT = i ? 1 : 0;
#ifdef _DEBUG
		m_bHALFLAMBERT = true;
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
	int m_nDETAIL_BLEND_MODE;
#ifdef _DEBUG
	bool m_bDETAIL_BLEND_MODE;
#endif
public:
	void SetDETAIL_BLEND_MODE( int i )
	{
		Assert( i >= 0 && i <= 9 );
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
	int m_nENVMAPMASK;
#ifdef _DEBUG
	bool m_bENVMAPMASK;
#endif
public:
	void SetENVMAPMASK( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nENVMAPMASK = i;
#ifdef _DEBUG
		m_bENVMAPMASK = true;
#endif
	}
	void SetENVMAPMASK( bool i )
	{
		m_nENVMAPMASK = i ? 1 : 0;
#ifdef _DEBUG
		m_bENVMAPMASK = true;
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
	int m_nSELFILLUM_ENVMAPMASK_ALPHA;
#ifdef _DEBUG
	bool m_bSELFILLUM_ENVMAPMASK_ALPHA;
#endif
public:
	void SetSELFILLUM_ENVMAPMASK_ALPHA( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nSELFILLUM_ENVMAPMASK_ALPHA = i;
#ifdef _DEBUG
		m_bSELFILLUM_ENVMAPMASK_ALPHA = true;
#endif
	}
	void SetSELFILLUM_ENVMAPMASK_ALPHA( bool i )
	{
		m_nSELFILLUM_ENVMAPMASK_ALPHA = i ? 1 : 0;
#ifdef _DEBUG
		m_bSELFILLUM_ENVMAPMASK_ALPHA = true;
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
	int m_nALPHATEST2;
#ifdef _DEBUG
	bool m_bALPHATEST2;
#endif
public:
	void SetALPHATEST2( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nALPHATEST2 = i;
#ifdef _DEBUG
		m_bALPHATEST2 = true;
#endif
	}
	void SetALPHATEST2( bool i )
	{
		m_nALPHATEST2 = i ? 1 : 0;
#ifdef _DEBUG
		m_bALPHATEST2 = true;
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
	gbprop_debug_ps30_togl_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bBUMPMAP = false;
#endif // _DEBUG
		m_nBUMPMAP = 0;
#ifdef _DEBUG
		m_bCUBEMAP = false;
#endif // _DEBUG
		m_nCUBEMAP = 0;
#ifdef _DEBUG
		m_bLIGHTWARPTEXTURE = false;
#endif // _DEBUG
		m_nLIGHTWARPTEXTURE = 0;
#ifdef _DEBUG
		m_bNORMALMAPALPHAENVMAPMASK = false;
#endif // _DEBUG
		m_nNORMALMAPALPHAENVMAPMASK = 0;
#ifdef _DEBUG
		m_bHALFLAMBERT = false;
#endif // _DEBUG
		m_nHALFLAMBERT = 0;
#ifdef _DEBUG
		m_bDETAILTEXTURE = false;
#endif // _DEBUG
		m_nDETAILTEXTURE = 0;
#ifdef _DEBUG
		m_bDETAIL_BLEND_MODE = false;
#endif // _DEBUG
		m_nDETAIL_BLEND_MODE = 0;
#ifdef _DEBUG
		m_bBLENDTINTBYBASEALPHA = false;
#endif // _DEBUG
		m_nBLENDTINTBYBASEALPHA = 0;
#ifdef _DEBUG
		m_bENVMAPMASK = false;
#endif // _DEBUG
		m_nENVMAPMASK = 0;
#ifdef _DEBUG
		m_bBASEALPHAENVMAPMASK = false;
#endif // _DEBUG
		m_nBASEALPHAENVMAPMASK = 0;
#ifdef _DEBUG
		m_bSELFILLUM = false;
#endif // _DEBUG
		m_nSELFILLUM = 0;
#ifdef _DEBUG
		m_bSELFILLUM_ENVMAPMASK_ALPHA = false;
#endif // _DEBUG
		m_nSELFILLUM_ENVMAPMASK_ALPHA = 0;
#ifdef _DEBUG
		m_bSELFILLUMFRESNEL = false;
#endif // _DEBUG
		m_nSELFILLUMFRESNEL = 0;
#ifdef _DEBUG
		m_bMOSS = false;
#endif // _DEBUG
		m_nMOSS = 0;
#ifdef _DEBUG
		m_bNEW_SPECMAP = false;
#endif // _DEBUG
		m_nNEW_SPECMAP = 0;
#ifdef _DEBUG
		m_bALPHATEST2 = false;
#endif // _DEBUG
		m_nALPHATEST2 = 0;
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
		bool bAllStaticVarsDefined = m_bBUMPMAP && m_bCUBEMAP && m_bLIGHTWARPTEXTURE && m_bNORMALMAPALPHAENVMAPMASK && m_bHALFLAMBERT && m_bDETAILTEXTURE && m_bDETAIL_BLEND_MODE && m_bBLENDTINTBYBASEALPHA && m_bENVMAPMASK && m_bBASEALPHAENVMAPMASK && m_bSELFILLUM && m_bSELFILLUM_ENVMAPMASK_ALPHA && m_bSELFILLUMFRESNEL && m_bMOSS && m_bNEW_SPECMAP && m_bALPHATEST2 && m_bSHADER_SPECIAL_MODE && m_bPOM;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 6 * m_nBUMPMAP ) + ( 12 * m_nCUBEMAP ) + ( 24 * m_nLIGHTWARPTEXTURE ) + ( 48 * m_nNORMALMAPALPHAENVMAPMASK ) + ( 96 * m_nHALFLAMBERT ) + ( 192 * m_nDETAILTEXTURE ) + ( 384 * m_nDETAIL_BLEND_MODE ) + ( 3840 * m_nBLENDTINTBYBASEALPHA ) + ( 7680 * m_nENVMAPMASK ) + ( 15360 * m_nBASEALPHAENVMAPMASK ) + ( 30720 * m_nSELFILLUM ) + ( 61440 * m_nSELFILLUM_ENVMAPMASK_ALPHA ) + ( 122880 * m_nSELFILLUMFRESNEL ) + ( 245760 * m_nMOSS ) + ( 245760 * m_nNEW_SPECMAP ) + ( 245760 * m_nALPHATEST2 ) + ( 491520 * m_nSHADER_SPECIAL_MODE ) + ( 983040 * m_nPOM ) + 0;
	}
};
#define shaderStaticTest_gbprop_debug_ps30_togl psh_forgot_to_set_static_BUMPMAP + psh_forgot_to_set_static_CUBEMAP + psh_forgot_to_set_static_LIGHTWARPTEXTURE + psh_forgot_to_set_static_NORMALMAPALPHAENVMAPMASK + psh_forgot_to_set_static_HALFLAMBERT + psh_forgot_to_set_static_DETAILTEXTURE + psh_forgot_to_set_static_DETAIL_BLEND_MODE + psh_forgot_to_set_static_BLENDTINTBYBASEALPHA + psh_forgot_to_set_static_ENVMAPMASK + psh_forgot_to_set_static_BASEALPHAENVMAPMASK + psh_forgot_to_set_static_SELFILLUM + psh_forgot_to_set_static_SELFILLUM_ENVMAPMASK_ALPHA + psh_forgot_to_set_static_SELFILLUMFRESNEL + psh_forgot_to_set_static_MOSS + psh_forgot_to_set_static_NEW_SPECMAP + psh_forgot_to_set_static_ALPHATEST2 + psh_forgot_to_set_static_SHADER_SPECIAL_MODE + psh_forgot_to_set_static_POM + 0
class gbprop_debug_ps30_togl_Dynamic_Index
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
	gbprop_debug_ps30_togl_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
	{
#ifdef _DEBUG
		m_bSTATIC_LIGHTING = false;
#endif // _DEBUG
		m_nSTATIC_LIGHTING = 0;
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
		bool bAllDynamicVarsDefined = m_bSTATIC_LIGHTING && m_bCASCADED_SHADOW_MAPPING && m_bLIGHTBUFFER_QUALITY;
		Assert( bAllDynamicVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nSTATIC_LIGHTING ) + ( 1 * m_nCASCADED_SHADOW_MAPPING ) + ( 2 * m_nLIGHTBUFFER_QUALITY ) + 0;
	}
};
#define shaderDynamicTest_gbprop_debug_ps30_togl psh_forgot_to_set_dynamic_STATIC_LIGHTING + psh_forgot_to_set_dynamic_CASCADED_SHADOW_MAPPING + psh_forgot_to_set_dynamic_LIGHTBUFFER_QUALITY + 0

static const ShaderComboInformation_t s_DynamicComboArray_GBProp_debug_ps30_togl[3] = 
{
	{ "STATIC_LIGHTING", 0, 0 },
	{ "CASCADED_SHADOW_MAPPING", 0, 1 },
	{ "LIGHTBUFFER_QUALITY", 0, 2 },
};

static const ShaderComboInformation_t s_StaticComboArray_GBProp_debug_ps30_togl[18] = 
{
	{ "BUMPMAP", 0, 1 },
	{ "CUBEMAP", 0, 1 },
	{ "LIGHTWARPTEXTURE", 0, 1 },
	{ "NORMALMAPALPHAENVMAPMASK", 0, 1 },
	{ "HALFLAMBERT", 0, 1 },
	{ "DETAILTEXTURE", 0, 1 },
	{ "DETAIL_BLEND_MODE", 0, 9 },
	{ "BLENDTINTBYBASEALPHA", 0, 1 },
	{ "ENVMAPMASK", 0, 1 },
	{ "BASEALPHAENVMAPMASK", 0, 1 },
	{ "SELFILLUM", 0, 1 },
	{ "SELFILLUM_ENVMAPMASK_ALPHA", 0, 1 },
	{ "SELFILLUMFRESNEL", 0, 1 },
	{ "MOSS", 0, 0 },
	{ "NEW_SPECMAP", 0, 0 },
	{ "ALPHATEST2", 0, 1 },
	{ "SHADER_SPECIAL_MODE", 0, 1 },
	{ "POM", 0, 1 },
};
static const ShaderComboSemantics_t GBProp_debug_ps30_togl_combos =
{
	"GBProp_debug_ps30_togl", s_DynamicComboArray_GBProp_debug_ps30_togl, 3, s_StaticComboArray_GBProp_debug_ps30_togl, 18 
};

class ConstructMe_GBProp_debug_ps30_togl
{
public:
	ConstructMe_GBProp_debug_ps30_togl()
	{
		GetShaderDLL()->AddShaderComboInformation( &GBProp_debug_ps30_togl_combos );
	}
};

static ConstructMe_GBProp_debug_ps30_togl s_ConstructMe_GBProp_debug_ps30_togl;
