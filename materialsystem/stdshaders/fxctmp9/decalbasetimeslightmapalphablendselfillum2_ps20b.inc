#include "shaderlib/cshader.h"
class decalbasetimeslightmapalphablendselfillum2_ps20b_Static_Index
{
private:
	int m_nCONVERT_TO_SRGB;
#ifdef _DEBUG
	bool m_bCONVERT_TO_SRGB;
#endif
public:
	void SetCONVERT_TO_SRGB( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nCONVERT_TO_SRGB = i;
#ifdef _DEBUG
		m_bCONVERT_TO_SRGB = true;
#endif
	}
	void SetCONVERT_TO_SRGB( bool i )
	{
		m_nCONVERT_TO_SRGB = i ? 1 : 0;
#ifdef _DEBUG
		m_bCONVERT_TO_SRGB = true;
#endif
	}
public:
	decalbasetimeslightmapalphablendselfillum2_ps20b_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bCONVERT_TO_SRGB = true;
#endif // _DEBUG
		m_nCONVERT_TO_SRGB =  g_pHardwareConfig->NeedsShaderSRGBConversion();
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bCONVERT_TO_SRGB;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 2 * m_nCONVERT_TO_SRGB ) + 0;
	}
};
#define shaderStaticTest_decalbasetimeslightmapalphablendselfillum2_ps20b 0
class decalbasetimeslightmapalphablendselfillum2_ps20b_Dynamic_Index
{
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
public:
	decalbasetimeslightmapalphablendselfillum2_ps20b_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
	{
#ifdef _DEBUG
		m_bPIXELFOGTYPE = false;
#endif // _DEBUG
		m_nPIXELFOGTYPE = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllDynamicVarsDefined = m_bPIXELFOGTYPE;
		Assert( bAllDynamicVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nPIXELFOGTYPE ) + 0;
	}
};
#define shaderDynamicTest_decalbasetimeslightmapalphablendselfillum2_ps20b psh_forgot_to_set_dynamic_PIXELFOGTYPE + 0

static const ShaderComboInformation_t s_DynamicComboArray_decalbasetimeslightmapalphablendselfillum2_ps20b[1] = 
{
	{ "PIXELFOGTYPE", 0, 1 },
};

static const ShaderComboInformation_t s_StaticComboArray_decalbasetimeslightmapalphablendselfillum2_ps20b[1] = 
{
	{ "CONVERT_TO_SRGB", 0, 1 },
};
static const ShaderComboSemantics_t decalbasetimeslightmapalphablendselfillum2_ps20b_combos =
{
	"decalbasetimeslightmapalphablendselfillum2_ps20b", s_DynamicComboArray_decalbasetimeslightmapalphablendselfillum2_ps20b, 1, s_StaticComboArray_decalbasetimeslightmapalphablendselfillum2_ps20b, 1 
};

class ConstructMe_decalbasetimeslightmapalphablendselfillum2_ps20b
{
public:
	ConstructMe_decalbasetimeslightmapalphablendselfillum2_ps20b()
	{
		GetShaderDLL()->AddShaderComboInformation( &decalbasetimeslightmapalphablendselfillum2_ps20b_combos );
	}
};

static ConstructMe_decalbasetimeslightmapalphablendselfillum2_ps20b s_ConstructMe_decalbasetimeslightmapalphablendselfillum2_ps20b;
