#include "shaderlib/cshader.h"
class gbeye_refract_ps30_Static_Index
{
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
	int m_nSPHERETEXKILLCOMBO;
#ifdef _DEBUG
	bool m_bSPHERETEXKILLCOMBO;
#endif
public:
	void SetSPHERETEXKILLCOMBO( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nSPHERETEXKILLCOMBO = i;
#ifdef _DEBUG
		m_bSPHERETEXKILLCOMBO = true;
#endif
	}
	void SetSPHERETEXKILLCOMBO( bool i )
	{
		m_nSPHERETEXKILLCOMBO = i ? 1 : 0;
#ifdef _DEBUG
		m_bSPHERETEXKILLCOMBO = true;
#endif
	}
private:
	int m_nRAYTRACESPHERE;
#ifdef _DEBUG
	bool m_bRAYTRACESPHERE;
#endif
public:
	void SetRAYTRACESPHERE( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nRAYTRACESPHERE = i;
#ifdef _DEBUG
		m_bRAYTRACESPHERE = true;
#endif
	}
	void SetRAYTRACESPHERE( bool i )
	{
		m_nRAYTRACESPHERE = i ? 1 : 0;
#ifdef _DEBUG
		m_bRAYTRACESPHERE = true;
#endif
	}
public:
	gbeye_refract_ps30_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bLIGHTWARPTEXTURE = false;
#endif // _DEBUG
		m_nLIGHTWARPTEXTURE = 0;
#ifdef _DEBUG
		m_bSPHERETEXKILLCOMBO = false;
#endif // _DEBUG
		m_nSPHERETEXKILLCOMBO = 0;
#ifdef _DEBUG
		m_bRAYTRACESPHERE = false;
#endif // _DEBUG
		m_nRAYTRACESPHERE = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bLIGHTWARPTEXTURE && m_bSPHERETEXKILLCOMBO && m_bRAYTRACESPHERE;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 30 * m_nLIGHTWARPTEXTURE ) + ( 60 * m_nSPHERETEXKILLCOMBO ) + ( 120 * m_nRAYTRACESPHERE ) + 0;
	}
};
#define shaderStaticTest_gbeye_refract_ps30 psh_forgot_to_set_static_LIGHTWARPTEXTURE + psh_forgot_to_set_static_SPHERETEXKILLCOMBO + psh_forgot_to_set_static_RAYTRACESPHERE + 0
class gbeye_refract_ps30_Dynamic_Index
{
private:
	int m_nNUM_LIGHTS;
#ifdef _DEBUG
	bool m_bNUM_LIGHTS;
#endif
public:
	void SetNUM_LIGHTS( int i )
	{
		Assert( i >= 0 && i <= 4 );
		m_nNUM_LIGHTS = i;
#ifdef _DEBUG
		m_bNUM_LIGHTS = true;
#endif
	}
	void SetNUM_LIGHTS( bool i )
	{
		m_nNUM_LIGHTS = i ? 1 : 0;
#ifdef _DEBUG
		m_bNUM_LIGHTS = true;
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
	gbeye_refract_ps30_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
	{
#ifdef _DEBUG
		m_bNUM_LIGHTS = false;
#endif // _DEBUG
		m_nNUM_LIGHTS = 0;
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
		bool bAllDynamicVarsDefined = m_bNUM_LIGHTS && m_bCASCADED_SHADOW_MAPPING && m_bLIGHTBUFFER_QUALITY;
		Assert( bAllDynamicVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nNUM_LIGHTS ) + ( 5 * m_nCASCADED_SHADOW_MAPPING ) + ( 10 * m_nLIGHTBUFFER_QUALITY ) + 0;
	}
};
#define shaderDynamicTest_gbeye_refract_ps30 psh_forgot_to_set_dynamic_NUM_LIGHTS + psh_forgot_to_set_dynamic_CASCADED_SHADOW_MAPPING + psh_forgot_to_set_dynamic_LIGHTBUFFER_QUALITY + 0

static const ShaderComboInformation_t s_DynamicComboArray_GBEye_refract_ps30[3] = 
{
	{ "NUM_LIGHTS", 0, 4 },
	{ "CASCADED_SHADOW_MAPPING", 0, 1 },
	{ "LIGHTBUFFER_QUALITY", 0, 2 },
};

static const ShaderComboInformation_t s_StaticComboArray_GBEye_refract_ps30[3] = 
{
	{ "LIGHTWARPTEXTURE", 0, 1 },
	{ "SPHERETEXKILLCOMBO", 0, 1 },
	{ "RAYTRACESPHERE", 0, 1 },
};
static const ShaderComboSemantics_t GBEye_refract_ps30_combos =
{
	"GBEye_refract_ps30", s_DynamicComboArray_GBEye_refract_ps30, 3, s_StaticComboArray_GBEye_refract_ps30, 3 
};

class ConstructMe_GBEye_refract_ps30
{
public:
	ConstructMe_GBEye_refract_ps30()
	{
		GetShaderDLL()->AddShaderComboInformation( &GBEye_refract_ps30_combos );
	}
};

static ConstructMe_GBEye_refract_ps30 s_ConstructMe_GBEye_refract_ps30;
