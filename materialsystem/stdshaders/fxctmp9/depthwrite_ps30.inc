#include "shaderlib/cshader.h"
class depthwrite_ps30_Static_Index
{
private:
	int m_nALPHACLIP;
#ifdef _DEBUG
	bool m_bALPHACLIP;
#endif
public:
	void SetALPHACLIP( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nALPHACLIP = i;
#ifdef _DEBUG
		m_bALPHACLIP = true;
#endif
	}
	void SetALPHACLIP( bool i )
	{
		m_nALPHACLIP = i ? 1 : 0;
#ifdef _DEBUG
		m_bALPHACLIP = true;
#endif
	}
private:
	int m_nWRITECOLOR;
#ifdef _DEBUG
	bool m_bWRITECOLOR;
#endif
public:
	void SetWRITECOLOR( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nWRITECOLOR = i;
#ifdef _DEBUG
		m_bWRITECOLOR = true;
#endif
	}
	void SetWRITECOLOR( bool i )
	{
		m_nWRITECOLOR = i ? 1 : 0;
#ifdef _DEBUG
		m_bWRITECOLOR = true;
#endif
	}
public:
	depthwrite_ps30_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bALPHACLIP = true;
#endif // _DEBUG
		m_nALPHACLIP = 0;
#ifdef _DEBUG
		m_bWRITECOLOR = true;
#endif // _DEBUG
		m_nWRITECOLOR = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bALPHACLIP && m_bWRITECOLOR;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nALPHACLIP ) + ( 2 * m_nWRITECOLOR ) + 0;
	}
};
#define shaderStaticTest_depthwrite_ps30 psh_forgot_to_set_static_ALPHACLIP + psh_forgot_to_set_static_WRITECOLOR + 0
class depthwrite_ps30_Dynamic_Index
{
public:
	depthwrite_ps30_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_depthwrite_ps30 0

static const ShaderComboInformation_t s_StaticComboArray_depthwrite_ps30[2] = 
{
	{ "ALPHACLIP", 0, 1 },
	{ "WRITECOLOR", 0, 1 },
};
static const ShaderComboSemantics_t depthwrite_ps30_combos =
{
	"depthwrite_ps30", NULL, 0, s_StaticComboArray_depthwrite_ps30, 2 
};

class ConstructMe_depthwrite_ps30
{
public:
	ConstructMe_depthwrite_ps30()
	{
		GetShaderDLL()->AddShaderComboInformation( &depthwrite_ps30_combos );
	}
};

static ConstructMe_depthwrite_ps30 s_ConstructMe_depthwrite_ps30;
