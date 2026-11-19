L0 = '\t\t\tconst Vector &vecPlayer = UTIL_GetLocalPlayer()->GetAbsOrigin();\n\t\t\tbool bInRange = ( vecPlayer - GetAbsOrigin() ).Length() < m_flChargerRange;\n'
VARIANTS = {
    '0': [],
    'V': [(L0, '\t\t\tVector vecPlayer = UTIL_GetLocalPlayer()->GetAbsOrigin();\n\t\t\tbool bInRange = ( vecPlayer - GetAbsOrigin() ).Length() < m_flChargerRange;\n')],
    'VC': [(L0, '\t\t\tVector vecPlayer;\n\t\t\tVectorCopy( UTIL_GetLocalPlayer()->GetAbsOrigin(), vecPlayer );\n\t\t\tbool bInRange = ( vecPlayer - GetAbsOrigin() ).Length() < m_flChargerRange;\n')],
    'VA': [(L0, '\t\t\tVector vecPlayer;\n\t\t\tvecPlayer = UTIL_GetLocalPlayer()->GetAbsOrigin();\n\t\t\tbool bInRange = ( vecPlayer - GetAbsOrigin() ).Length() < m_flChargerRange;\n')],
    'VD': [(L0, '\t\t\tconst Vector &vecPlayer = UTIL_GetLocalPlayer()->GetAbsOrigin();\n\t\t\tVector vecDelta = vecPlayer - GetAbsOrigin();\n\t\t\tbool bInRange = vecDelta.Length() < m_flChargerRange;\n')],
    'VF': [(L0, '\t\t\tconst Vector &vecPlayer = UTIL_GetLocalPlayer()->GetAbsOrigin();\n\t\t\tfloat flDist = ( vecPlayer - GetAbsOrigin() ).Length();\n\t\t\tbool bInRange = flDist < m_flChargerRange;\n')],
    'VS': [(L0, '\t\t\tVector vecPlayer = UTIL_GetLocalPlayer()->GetAbsOrigin();\n\t\t\tVector vecDelta = vecPlayer - GetAbsOrigin();\n\t\t\tbool bInRange = vecDelta.Length() < m_flChargerRange;\n')],
    'VG': [(L0, '\t\t\tconst Vector &vecPlayer = UTIL_GetLocalPlayer()->GetAbsOrigin();\n\t\t\tconst Vector &vecOrigin = GetAbsOrigin();\n\t\t\tbool bInRange = ( vecPlayer - vecOrigin ).Length() < m_flChargerRange;\n')],
    'VW': [(L0, '\t\t\tconst Vector &vecPlayer = UTIL_GetLocalPlayer()->GetAbsOrigin();\n\t\t\tbool bInRange = vecPlayer.DistTo( GetAbsOrigin() ) < m_flChargerRange;\n')],
}
