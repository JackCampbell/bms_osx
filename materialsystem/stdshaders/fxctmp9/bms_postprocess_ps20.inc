#include "shaderlib/cshader.h"
class bms_postprocess_ps20_Static_Index
{
public:
	bms_postprocess_ps20_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
#endif // _DEBUG
		return 0;
	}
};
#define shaderStaticTest_bms_postprocess_ps20 0
class bms_postprocess_ps20_Dynamic_Index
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
	bms_postprocess_ps20_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_bms_postprocess_ps20 psh_forgot_to_set_dynamic_CHROMATIC_ENABLED + psh_forgot_to_set_dynamic_CHROMATIC_DISPERTION + psh_forgot_to_set_dynamic_CHROMATIC_CUBIC_DISTORTION + psh_forgot_to_set_dynamic_NOISE_ENABLE + 0

static const ShaderComboInformation_t s_DynamicComboArray_bms_postprocess_ps20[4] = 
{
	{ "CHROMATIC_ENABLED", 0, 1 },
	{ "CHROMATIC_DISPERTION", 0, 1 },
	{ "CHROMATIC_CUBIC_DISTORTION", 0, 1 },
	{ "NOISE_ENABLE", 0, 1 },
};
static const ShaderComboSemantics_t bms_postprocess_ps20_combos =
{
	"bms_postprocess_ps20", s_DynamicComboArray_bms_postprocess_ps20, 4, NULL, 0 
};

class ConstructMe_bms_postprocess_ps20
{
public:
	ConstructMe_bms_postprocess_ps20()
	{
		GetShaderDLL()->AddShaderComboInformation( &bms_postprocess_ps20_combos );
	}
};

static ConstructMe_bms_postprocess_ps20 s_ConstructMe_bms_postprocess_ps20;
