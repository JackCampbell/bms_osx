#!/usr/bin/env python3
"""Write public/tier1/convar.h variants with CS:GO's ConVar accessor forms (Kisak-Strike 9cec48a).

usage: cvacc.py <convar.h> <outdir>
  gs   GetString reads m_pszString once: `char const *str = ...; return str ? str : "";`
  ge   GetFloat/GetInt as `if ( m_pParent == this ) return ...; else return m_pParent->Get...();`
  gu   ge plus CS:GO's FORCEINLINE ObscureConvarValue helpers (union for the float)
  all  gs + gu
  gp   diagnostic: GetFloat/GetInt/GetVector compare m_pParent and this as integers
"""
import os
import sys

SRC = open(sys.argv[1]).read()
OUT = sys.argv[2]

GS_OLD = """		return "FCVAR_NEVER_AS_STRING";

	return ( m_pParent->m_Value.m_pszString ) ? m_pParent->m_Value.m_pszString : "";
"""
GS_NEW = """		return "FCVAR_NEVER_AS_STRING";
	char const *str = m_pParent->m_Value.m_pszString;
	return str ? str : "";
"""

GF_OLD = """	if ( m_pParent == this )
	{
		uint32 nValue = *(const uint32 *)&m_Value.m_fValue ^ (uint32)this;
		return *(float *)&nValue;
	}

	return m_pParent->GetFloat();
"""
GF_E = """	if ( m_pParent == this )
	{
		uint32 nValue = *(const uint32 *)&m_Value.m_fValue ^ (uint32)this;
		return *(float *)&nValue;
	}
	else
		return m_pParent->GetFloat();
"""
GF_U = """	if ( m_pParent == this )
		return ObscureConvarValue( m_Value.m_fValue, ( intp ) this );
	else
		return m_pParent->GetFloat();
"""
GI_OLD = """	if ( m_pParent == this )
		return m_Value.m_nValue ^ (int)this;

	return m_pParent->GetInt();
"""
GI_E = """	if ( m_pParent == this )
		return m_Value.m_nValue ^ (int)this;
	else
		return m_pParent->GetInt();
"""
GI_U = """	if ( m_pParent == this )
		return ObscureConvarValue( m_Value.m_nValue, ( intp ) this );
	else
		return m_pParent->GetInt();
"""
HELP_OLD = """class ConCommandBase;
struct characterset_t;
"""
HELP_NEW = HELP_OLD + """
#define ObscureConvarValue StoreValue
#define nObscuring loc
FORCEINLINE float ObscureConvarValue( float fVal, int nObscuring )
{
	union FloatIntUnion_t
	{
		float fValue;
		int   nValue;
	} a;

	a.fValue = fVal;
	a.nValue ^= nObscuring;

	return a.fValue;
}

FORCEINLINE int ObscureConvarValue( int nVal, int nObscuring )
{
	return nVal ^ nObscuring;
}

#undef nObscuring
"""


def sub(text, old, new):
    assert text.count(old) == 1, old
    return text.replace(old, new)


def gs(t):
    return sub(t, GS_OLD, GS_NEW)


def ge(t):
    return sub(sub(t, GF_OLD, GF_E), GI_OLD, GI_E)


def gu(t):
    return sub(sub(sub(t, GF_OLD, GF_U), GI_OLD, GI_U), HELP_OLD, HELP_NEW)


def gp(t):
    """Diagnostic, no source evidence: integer compare, so GCC's pointer heuristic doesn't fire."""
    old = '	if ( m_pParent == this )\n'
    assert t.count(old) == 3
    return t.replace(old, '	if ( (intp)m_pParent == (intp)this )\n')


os.makedirs(OUT, exist_ok=True)
for name, t in (('gs', gs(SRC)), ('ge', ge(SRC)), ('gu', gu(SRC)), ('all', gs(gu(SRC))), ('gp', gp(SRC))):
    open(os.path.join(OUT, name + '.h'), 'w').write(t)
