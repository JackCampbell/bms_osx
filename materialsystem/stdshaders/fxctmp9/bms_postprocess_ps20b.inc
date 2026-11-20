#include "shaderlib/cshader.h"
class bms_postprocess_ps20b_Static_Index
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
	bms_postprocess_ps20b_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bCONVERT_TO_SRGB = true;
#endif // _DEBUG
		m_nCONVERT_TO_SRGB = g_pHardwareConfig->NeedsShaderSRGBConversion();
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bCONVERT_TO_SRGB;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 16 * m_nCONVERT_TO_SRGB ) + 0;
	}
};
#define shaderStaticTest_bms_postprocess_ps20b 0
class bms_postprocess_ps20b_Dynamic_Index
{
private:
	int m_nCHROMATIC_ENABLED;
#ifdef _DEBUG
	bool m_bCHROMATIC_ENABLED;
#endif
public:
	void SetCHROMATIC_ENABLED( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nCHROMATIC_ENABLED = i;
#ifdef _DEBUG
		m_bCHROMATIC_ENABLED = true;
#endif
	}
	void SetCHROMATIC_ENABLED( bool i )
	{
		m_nCHROMATIC_ENABLED = i ? 1 : 0;
#ifdef _DEBUG
		m_bCHROMATIC_ENABLED = true;
#endif
	}
private:
	int m_nCHROMATIC_DISPERTION;
#ifdef _DEBUG
	bool m_bCHROMATIC_DISPERTION;
#endif
public:
	void SetCHROMATIC_DISPERTION( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nCHROMATIC_DISPERTION = i;
#ifdef _DEBUG
		m_bCHROMATIC_DISPERTION = true;
#endif
	}
	void SetCHROMATIC_DISPERTION( bool i )
	{
		m_nCHROMATIC_DISPERTION = i ? 1 : 0;
#ifdef _DEBUG
		m_bCHROMATIC_DISPERTION = true;
#endif
	}
private:
	int m_nCHROMATIC_CUBIC_DISTORTION;
#ifdef _DEBUG
	bool m_bCHROMATIC_CUBIC_DISTORTION;
#endif
public:
	void SetCHROMATIC_CUBIC_DISTORTION( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nCHROMATIC_CUBIC_DISTORTION = i;
#ifdef _DEBUG
		m_bCHROMATIC_CUBIC_DISTORTION = true;
#endif
	}
	void SetCHROMATIC_CUBIC_DISTORTION( bool i )
	{
		m_nCHROMATIC_CUBIC_DISTORTION = i ? 1 : 0;
#ifdef _DEBUG
		m_bCHROMATIC_CUBIC_DISTORTION = true;
#endif
	}
private:
	int m_nNOISE_ENABLE;
#ifdef _DEBUG
	bool m_bNOISE_ENABLE;
#endif
public:
	void SetNOISE_ENABLE( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nNOISE_ENABLE = i;
#ifdef _DEBUG
		m_bNOISE_ENABLE = true;
#endif
	}
	void SetNOISE_ENABLE( bool i )
	{
		m_nNOISE_ENABLE = i ? 1 : 0;
#ifdef _DEBUG
		m_bNOISE_ENABLE = true;
#endif
	}
public:
	bms_postprocess_ps20b_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
	{
#ifdef _DEBUG
		m_bCHROMATIC_ENABLED = false;
#endif // _DEBUG
		m_nCHROMATIC_ENABLED = 0;
#ifdef _DEBUG
		m_bCHROMATIC_DISPERTION = false;
#endif // _DEBUG
		m_nCHROMATIC_DISPERTION = 0;
#ifdef _DEBUG
		m_bCHROMATIC_CUBIC_DISTORTION = false;
#endif // _DEBUG
		m_nCHROMATIC_CUBIC_DISTORTION = 0;
#ifdef _DEBUG
		m_bNOISE_ENABLE = false;
#endif // _DEBUG
		m_nNOISE_ENABLE = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllDynamicVarsDefined = m_bCHROMATIC_ENABLED && m_bCHROMATIC_DISPERTION && m_bCHROMATIC_CUBIC_DISTORTION && m_bNOISE_ENABLE;
		Assert( bAllDynamicVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nCHROMATIC_ENABLED ) + ( 2 * m_nCHROMATIC_DISPERTION ) + ( 4 * m_nCHROMATIC_CUBIC_DISTORTION ) + ( 8 * m_nNOISE_ENABLE ) + 0;
	}
};
#define shaderDynamicTest_bms_postprocess_ps20b psh_forgot_to_set_dynamic_CHROMATIC_ENABLED + psh_forgot_to_set_dynamic_CHROMATIC_DISPERTION + psh_forgot_to_set_dynamic_CHROMATIC_CUBIC_DISTORTION + psh_forgot_to_set_dynamic_NOISE_ENABLE + 0

static const ShaderComboInformation_t s_DynamicComboArray_bms_postprocess_ps20b[4] = 
{
	{ "CHROMATIC_ENABLED", 0, 1 },
	{ "CHROMATIC_DISPERTION", 0, 1 },
	{ "CHROMATIC_CUBIC_DISTORTION", 0, 1 },
	{ "NOISE_ENABLE", 0, 1 },
};

static const ShaderComboInformation_t s_StaticComboArray_bms_postprocess_ps20b[1] = 
{
	{ "CONVERT_TO_SRGB", 0, 1 },
};
static const ShaderComboSemantics_t bms_postprocess_ps20b_combos =
{
	"bms_postprocess_ps20b", s_DynamicComboArray_bms_postprocess_ps20b, 4, s_StaticComboArray_bms_postprocess_ps20b, 1 
};

class ConstructMe_bms_postprocess_ps20b
{
public:
	ConstructMe_bms_postprocess_ps20b()
	{
		GetShaderDLL()->AddShaderComboInformation( &bms_postprocess_ps20b_combos );
	}
};

static ConstructMe_bms_postprocess_ps20b s_ConstructMe_bms_postprocess_ps20b;
