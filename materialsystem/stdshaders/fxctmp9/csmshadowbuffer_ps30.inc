#include "shaderlib/cshader.h"
class csmshadowbuffer_ps30_Static_Index
{
private:
	int m_nSTATIC_CASCADE;
#ifdef _DEBUG
	bool m_bSTATIC_CASCADE;
#endif
public:
	void SetSTATIC_CASCADE( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nSTATIC_CASCADE = i;
#ifdef _DEBUG
		m_bSTATIC_CASCADE = true;
#endif
	}
	void SetSTATIC_CASCADE( bool i )
	{
		m_nSTATIC_CASCADE = i ? 1 : 0;
#ifdef _DEBUG
		m_bSTATIC_CASCADE = true;
#endif
	}
private:
	int m_nVIEWMODEL;
#ifdef _DEBUG
	bool m_bVIEWMODEL;
#endif
public:
	void SetVIEWMODEL( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nVIEWMODEL = i;
#ifdef _DEBUG
		m_bVIEWMODEL = true;
#endif
	}
	void SetVIEWMODEL( bool i )
	{
		m_nVIEWMODEL = i ? 1 : 0;
#ifdef _DEBUG
		m_bVIEWMODEL = true;
#endif
	}
private:
	int m_nCASCADE_SIZE;
#ifdef _DEBUG
	bool m_bCASCADE_SIZE;
#endif
public:
	void SetCASCADE_SIZE( int i )
	{
		Assert( i >= 0 && i <= 3 );
		m_nCASCADE_SIZE = i;
#ifdef _DEBUG
		m_bCASCADE_SIZE = true;
#endif
	}
	void SetCASCADE_SIZE( bool i )
	{
		m_nCASCADE_SIZE = i ? 1 : 0;
#ifdef _DEBUG
		m_bCASCADE_SIZE = true;
#endif
	}
private:
	int m_nCSM_MODE;
#ifdef _DEBUG
	bool m_bCSM_MODE;
#endif
public:
	void SetCSM_MODE( int i )
	{
		Assert( i >= 0 && i <= 4 );
		m_nCSM_MODE = i;
#ifdef _DEBUG
		m_bCSM_MODE = true;
#endif
	}
	void SetCSM_MODE( bool i )
	{
		m_nCSM_MODE = i ? 1 : 0;
#ifdef _DEBUG
		m_bCSM_MODE = true;
#endif
	}
public:
	csmshadowbuffer_ps30_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bSTATIC_CASCADE = false;
#endif // _DEBUG
		m_nSTATIC_CASCADE = 0;
#ifdef _DEBUG
		m_bVIEWMODEL = false;
#endif // _DEBUG
		m_nVIEWMODEL = 0;
#ifdef _DEBUG
		m_bCASCADE_SIZE = false;
#endif // _DEBUG
		m_nCASCADE_SIZE = 0;
#ifdef _DEBUG
		m_bCSM_MODE = false;
#endif // _DEBUG
		m_nCSM_MODE = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bSTATIC_CASCADE && m_bVIEWMODEL && m_bCASCADE_SIZE && m_bCSM_MODE;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nSTATIC_CASCADE ) + ( 2 * m_nVIEWMODEL ) + ( 4 * m_nCASCADE_SIZE ) + ( 16 * m_nCSM_MODE ) + 0;
	}
};
#define shaderStaticTest_csmshadowbuffer_ps30 psh_forgot_to_set_static_STATIC_CASCADE + psh_forgot_to_set_static_VIEWMODEL + psh_forgot_to_set_static_CASCADE_SIZE + psh_forgot_to_set_static_CSM_MODE + 0
class csmshadowbuffer_ps30_Dynamic_Index
{
public:
	csmshadowbuffer_ps30_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_csmshadowbuffer_ps30 0

static const ShaderComboInformation_t s_StaticComboArray_csmshadowbuffer_ps30[4] = 
{
	{ "STATIC_CASCADE", 0, 1 },
	{ "VIEWMODEL", 0, 1 },
	{ "CASCADE_SIZE", 0, 3 },
	{ "CSM_MODE", 0, 4 },
};
static const ShaderComboSemantics_t csmshadowbuffer_ps30_combos =
{
	"csmshadowbuffer_ps30", NULL, 0, s_StaticComboArray_csmshadowbuffer_ps30, 4 
};

class ConstructMe_csmshadowbuffer_ps30
{
public:
	ConstructMe_csmshadowbuffer_ps30()
	{
		GetShaderDLL()->AddShaderComboInformation( &csmshadowbuffer_ps30_combos );
	}
};

static ConstructMe_csmshadowbuffer_ps30 s_ConstructMe_csmshadowbuffer_ps30;
