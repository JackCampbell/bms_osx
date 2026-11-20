#include "shaderlib/cshader.h"
class copyshader_ps30_Static_Index
{
private:
	int m_nCOPY_ALPHA;
#ifdef _DEBUG
	bool m_bCOPY_ALPHA;
#endif
public:
	void SetCOPY_ALPHA( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nCOPY_ALPHA = i;
#ifdef _DEBUG
		m_bCOPY_ALPHA = true;
#endif
	}
	void SetCOPY_ALPHA( bool i )
	{
		m_nCOPY_ALPHA = i ? 1 : 0;
#ifdef _DEBUG
		m_bCOPY_ALPHA = true;
#endif
	}
private:
	int m_nALPHA_TEST;
#ifdef _DEBUG
	bool m_bALPHA_TEST;
#endif
public:
	void SetALPHA_TEST( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nALPHA_TEST = i;
#ifdef _DEBUG
		m_bALPHA_TEST = true;
#endif
	}
	void SetALPHA_TEST( bool i )
	{
		m_nALPHA_TEST = i ? 1 : 0;
#ifdef _DEBUG
		m_bALPHA_TEST = true;
#endif
	}
private:
	int m_nFPSMODE;
#ifdef _DEBUG
	bool m_bFPSMODE;
#endif
public:
	void SetFPSMODE( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nFPSMODE = i;
#ifdef _DEBUG
		m_bFPSMODE = true;
#endif
	}
	void SetFPSMODE( bool i )
	{
		m_nFPSMODE = i ? 1 : 0;
#ifdef _DEBUG
		m_bFPSMODE = true;
#endif
	}
public:
	copyshader_ps30_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bCOPY_ALPHA = false;
#endif // _DEBUG
		m_nCOPY_ALPHA = 0;
#ifdef _DEBUG
		m_bALPHA_TEST = false;
#endif // _DEBUG
		m_nALPHA_TEST = 0;
#ifdef _DEBUG
		m_bFPSMODE = false;
#endif // _DEBUG
		m_nFPSMODE = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bCOPY_ALPHA && m_bALPHA_TEST && m_bFPSMODE;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nCOPY_ALPHA ) + ( 2 * m_nALPHA_TEST ) + ( 4 * m_nFPSMODE ) + 0;
	}
};
#define shaderStaticTest_copyshader_ps30 psh_forgot_to_set_static_COPY_ALPHA + psh_forgot_to_set_static_ALPHA_TEST + psh_forgot_to_set_static_FPSMODE + 0
class copyshader_ps30_Dynamic_Index
{
public:
	copyshader_ps30_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_copyshader_ps30 0

static const ShaderComboInformation_t s_StaticComboArray_copyshader_ps30[3] = 
{
	{ "COPY_ALPHA", 0, 1 },
	{ "ALPHA_TEST", 0, 1 },
	{ "FPSMODE", 0, 1 },
};
static const ShaderComboSemantics_t copyshader_ps30_combos =
{
	"copyshader_ps30", NULL, 0, s_StaticComboArray_copyshader_ps30, 3 
};

class ConstructMe_copyshader_ps30
{
public:
	ConstructMe_copyshader_ps30()
	{
		GetShaderDLL()->AddShaderComboInformation( &copyshader_ps30_combos );
	}
};

static ConstructMe_copyshader_ps30 s_ConstructMe_copyshader_ps30;
