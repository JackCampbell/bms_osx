exec(open('/Users/yashsingh/.t3/worktrees/source-engine/t3-40c2622c-f09b9714060df958/devtools/bytematch/bms/cb-weapons3/model/xb_think.py').read())
THR_IF = '\t\t\tif ( m_tMyState != XEN_BARREL_STATE_IDLE )\n\t\t\t{\n\t\t\t\tGoToIdle();\n\t\t\t}\n\t\t\treturn;\n\t\t}\n\n\t\tif ( bDamaged'
SW1 = (THR_IF, '\t\t\tswitch ( m_tMyState )\n\t\t\t{\n\t\t\tcase XEN_BARREL_STATE_IDLE:\n\t\t\t\tbreak;\n\t\t\tdefault:\n\t\t\t\tGoToIdle();\n\t\t\t\tbreak;\n\t\t\t}\n\t\t\treturn;\n\t\t}\n\n\t\tif ( bDamaged')
SW2 = (THR_IF, '\t\t\tswitch ( m_tMyState )\n\t\t\t{\n\t\t\tdefault:\n\t\t\t\tGoToIdle();\n\t\t\t\tbreak;\n\t\t\tcase XEN_BARREL_STATE_IDLE:\n\t\t\t\tbreak;\n\t\t\t}\n\t\t\treturn;\n\t\t}\n\n\t\tif ( bDamaged')
PASTE = (THR_IF, '\t\t\tif ( m_tMyState != XEN_BARREL_STATE_IDLE )\n\t\t\t{\n\t\t\t\tPropSetSequence( SelectIdleSequence() );\n\t\t\t\tm_tMyState = XEN_BARREL_STATE_IDLE;\n\t\t\t}\n\t\t\treturn;\n\t\t}\n\n\t\tif ( bDamaged')
BOOL = (THR_IF, '\t\t\tbool bIdle = m_tMyState == XEN_BARREL_STATE_IDLE;\n\t\t\tif ( !bIdle )\n\t\t\t{\n\t\t\t\tGoToIdle();\n\t\t\t}\n\t\t\treturn;\n\t\t}\n\n\t\tif ( bDamaged')
FIN_IF = '\t\tif ( m_tMyState != XEN_BARREL_STATE_IDLE )\n\t\t{\n\t\t\tGoToIdle();\n\t\t}\n\t}'
FSW = (FIN_IF, '\t\tswitch ( m_tMyState )\n\t\t{\n\t\tcase XEN_BARREL_STATE_IDLE:\n\t\t\tbreak;\n\t\tdefault:\n\t\t\tGoToIdle();\n\t\t\tbreak;\n\t\t}\n\t}')
VARIANTS = {
    'SW1': [DEAD_NEST, SW1],
    'SW2': [DEAD_NEST, SW2],
    'SW1F': [DEAD_NEST, SW1, FSW],
    'PASTE': [DEAD_NEST, PASTE],
    'BOOL': [DEAD_NEST, BOOL],
    'SW1n': [SW1],
}
