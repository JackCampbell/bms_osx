import re
_src = open('/Users/yashsingh/.t3/worktrees/source-engine/t3-40c2622c-f09b9714060df958/game/server/bms/prop_xen_barrel.cpp').read()
_sites = re.findall(r'VectorCopy\( GetAbsOrigin\(\), (vecO\d) \); DispatchParticleEffect\( ("[^"]+"), vecO\d, GetAbsAngles\(\) \);', _src)
DECL = ('\t\tVector vecO1, vecO2, vecO3, vecO4, vecO5;\n', '')


def per_site(fmt, drop_decl=True):
    edits = [DECL] if drop_decl else []
    for v, name in _sites:
        old = 'VectorCopy( GetAbsOrigin(), %s ); DispatchParticleEffect( %s, %s, GetAbsAngles() );' % (v, name, v)
        edits.append((old, fmt.format(v=v, n=name)))
    return edits


TOP = ('\t\tVector vecO1, vecO2, vecO3, vecO4, vecO5;\n', '\t\tVector vecO1, vecO2, vecO3, vecO4, vecO5;\n\t\tconst QAngle &angles = GetAbsAngles();\n')
VARIANTS = {
    '0': [],
    'AQ': per_site('{{ const QAngle &angles = GetAbsAngles(); VectorCopy( GetAbsOrigin(), {v} ); DispatchParticleEffect( {n}, {v}, angles ); }}', False),
    'AQ3': [TOP] + per_site('VectorCopy( GetAbsOrigin(), {v} ); DispatchParticleEffect( {n}, {v}, angles );', False),
    'AQV': per_site('{{ const QAngle &angles = GetAbsAngles(); Vector {v}; VectorCopy( GetAbsOrigin(), {v} ); DispatchParticleEffect( {n}, {v}, angles ); }}'),
    'AQ4': per_site('{{ const Vector &vecOrigin = GetAbsOrigin(); const QAngle &angles = GetAbsAngles(); VectorCopy( vecOrigin, {v} ); DispatchParticleEffect( {n}, {v}, angles ); }}', False),
    'AQ5': per_site('{{ const QAngle &angles = GetAbsAngles(); const Vector &vecOrigin = GetAbsOrigin(); VectorCopy( vecOrigin, {v} ); DispatchParticleEffect( {n}, {v}, angles ); }}', False),
}
