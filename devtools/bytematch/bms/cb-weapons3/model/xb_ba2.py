A = '\t\t\t\t{ const QAngle &angles = GetAbsAngles(); VectorCopy( GetAbsOrigin(), vecO1 ); DispatchParticleEffect( "int_cyst_explosion", vecO1, angles ); }\n'
B = '\t\t\t\t{ const QAngle &angles = GetAbsAngles(); VectorCopy( GetAbsOrigin(), vecO2 ); DispatchParticleEffect( "xen_barrel_cactus_explosion_underwater", vecO2, angles ); }\n'
OLD = '\t\t\tif ( m_nVariantType == XEN_BARREL_INTERLOPER || m_nVariantType == XEN_BARREL_INTERLOPER_SMALL )\n\t\t\t{\n' + A + '\t\t\t}\n\t\t\telse\n\t\t\t{\n' + B + '\t\t\t}\n'
NEG = '\t\t\tif ( m_nVariantType != XEN_BARREL_INTERLOPER && m_nVariantType != XEN_BARREL_INTERLOPER_SMALL )\n\t\t\t{\n' + B + '\t\t\t}\n\t\t\telse\n\t\t\t{\n' + A + '\t\t\t}\n'
SW = '\t\t\tswitch ( m_nVariantType )\n\t\t\t{\n\t\t\tcase XEN_BARREL_INTERLOPER:\n\t\t\tcase XEN_BARREL_INTERLOPER_SMALL:\n' + A + '\t\t\t\tbreak;\n\t\t\tdefault:\n' + B + '\t\t\t\tbreak;\n\t\t\t}\n'
SW2 = '\t\t\tswitch ( m_nVariantType )\n\t\t\t{\n\t\t\tdefault:\n' + B + '\t\t\t\tbreak;\n\t\t\tcase XEN_BARREL_INTERLOPER:\n\t\t\tcase XEN_BARREL_INTERLOPER_SMALL:\n' + A + '\t\t\t\tbreak;\n\t\t\t}\n'
REV = '\t\t\tif ( m_nVariantType == XEN_BARREL_INTERLOPER_SMALL || m_nVariantType == XEN_BARREL_INTERLOPER )\n\t\t\t{\n' + A + '\t\t\t}\n\t\t\telse\n\t\t\t{\n' + B + '\t\t\t}\n'
VARIANTS = {'0': [], 'NEG': [(OLD, NEG)], 'SW': [(OLD, SW)], 'SW2': [(OLD, SW2)], 'REV': [(OLD, REV)]}
DECL = ('\t\tVector vecO1, vecO2, vecO3, vecO4, vecO5;\n', '\t\tVector vecO5, vecO3, vecO4, vecO2, vecO1;\n')
VARIANTS = {'SW': [(OLD, SW)], 'SWD': [(OLD, SW), DECL]}
