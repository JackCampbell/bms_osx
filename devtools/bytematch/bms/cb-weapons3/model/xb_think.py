DEAD = ('\t\t\tGoToExplode();\n\t\t\treturn;\n\t\t}\n\n\t\tif ( m_nIamDead == 0',
        '\t\t\tGoToExplode();\n\t\t}\n\t\telse if ( m_nIamDead == 0')
THR = ('\t\t\t\tGoToIdle();\n\t\t\t}\n\t\t\treturn;\n\t\t}\n\n\t\tif ( bDamaged',
       '\t\t\t\tGoToIdle();\n\t\t\t}\n\t\t}\n\t\telse if ( bDamaged')
FL = ('\t\t\t\tm_tMyState = XEN_BARREL_STATE_FLINCH;\n\t\t\t}\n\t\t\treturn;\n\t\t}\n\n\t\tif ( m_nVariantType',
      '\t\t\t\tm_tMyState = XEN_BARREL_STATE_FLINCH;\n\t\t\t}\n\t\t}\n\t\telse if ( m_nVariantType')
RG = ('\t\t\t\tm_tMyState = XEN_BARREL_STATE_REGENERATE;\n\t\t\t}\n\t\t\treturn;\n\t\t}\n\n\t\tif ( m_tMyState',
      '\t\t\t\tm_tMyState = XEN_BARREL_STATE_REGENERATE;\n\t\t\t}\n\t\t}\n\t\telse if ( m_tMyState')
THR_NEG = ('\t\t\tif ( m_tMyState != XEN_BARREL_STATE_IDLE )\n\t\t\t{\n\t\t\t\tGoToIdle();\n\t\t\t}\n\t\t\treturn;\n\t\t}\n\n\t\tif ( bDamaged',
           '\t\t\tif ( m_tMyState == XEN_BARREL_STATE_IDLE )\n\t\t\t\treturn;\n\t\t\tGoToIdle();\n\t\t\treturn;\n\t\t}\n\n\t\tif ( bDamaged')
FL_NEG = ('\t\t\tif ( m_tMyState != XEN_BARREL_STATE_FLINCH )\n\t\t\t{\n\t\t\t\tPropSetSequence( m_nSeqFlinch );\n\t\t\t\tm_tMyState = XEN_BARREL_STATE_FLINCH;\n\t\t\t}\n\t\t\treturn;',
          '\t\t\tif ( m_tMyState == XEN_BARREL_STATE_FLINCH )\n\t\t\t\treturn;\n\t\t\tPropSetSequence( m_nSeqFlinch );\n\t\t\tm_tMyState = XEN_BARREL_STATE_FLINCH;\n\t\t\treturn;')
DEAD_NEST = ('\t\tif ( m_nIamDead == 0 && m_iHealth < sk_xen_barrel_hp_explosion_threshold.GetInt() )\n\t\t{',
             '\t\tif ( m_nIamDead == 0 )\n\t\tif ( m_iHealth < sk_xen_barrel_hp_explosion_threshold.GetInt() )\n\t\t{')
FL_NEST = ('\t\tif ( bDamaged && gpGlobals->curtime > m_flNextFlinchTime )\n\t\t{',
           '\t\tif ( bDamaged )\n\t\tif ( gpGlobals->curtime > m_flNextFlinchTime )\n\t\t{')
VARIANTS = {
    '0': [],
    'A': [DEAD, THR, FL, RG],
    'B': [THR, FL, RG],
    'C': [THR],
    'D': [THR, FL],
    'E': [THR_NEG],
    'F': [THR_NEG, FL_NEG],
    'G': [DEAD_NEST],
    'H': [FL_NEST],
    'I': [DEAD_NEST, FL_NEST],
    'K': [FL_NEG],
}
