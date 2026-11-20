RRS = 'DRAWWORLDLISTS_DRAW_REFRACTION | DRAWWORLDLISTS_DRAW_REFLECTION | DRAWWORLDLISTS_DRAW_SKYBOX'
OLD = '\t\tnEngineFlags &= ~( %s );\n\t\tif ( !bGBufferWater )\n\t\t\tnEngineFlags &= ~DRAWWORLDLISTS_DRAW_WATERSURFACE;\n' % RRS
VARIANTS = {
    'ifelse': [(OLD, '\t\tif ( bGBufferWater )\n\t\t\tnEngineFlags &= ~( %s );\n\t\telse\n\t\t\tnEngineFlags &= ~( %s | DRAWWORLDLISTS_DRAW_WATERSURFACE );\n' % (RRS, RRS))],
    'ifelse_neg': [(OLD, '\t\tif ( !bGBufferWater )\n\t\t\tnEngineFlags &= ~( %s | DRAWWORLDLISTS_DRAW_WATERSURFACE );\n\t\telse\n\t\t\tnEngineFlags &= ~( %s );\n' % (RRS, RRS))],
    'ternary': [(OLD, '\t\tnEngineFlags &= bGBufferWater ? ~( %s ) : ~( %s | DRAWWORLDLISTS_DRAW_WATERSURFACE );\n' % (RRS, RRS))],
    'waterfirst': [(OLD, '\t\tif ( !bGBufferWater )\n\t\t\tnEngineFlags &= ~DRAWWORLDLISTS_DRAW_WATERSURFACE;\n\t\tnEngineFlags &= ~( %s );\n' % RRS)],
    'braced': [(OLD, '\t\tnEngineFlags &= ~( %s );\n\t\tif ( !bGBufferWater )\n\t\t{\n\t\t\tnEngineFlags &= ~DRAWWORLDLISTS_DRAW_WATERSURFACE;\n\t\t}\n' % RRS)],
    'eqfalse': [(OLD, OLD.replace('!bGBufferWater', 'bGBufferWater == false'))],
    'int': [('bool bGBufferWater', 'int bGBufferWater')],
    'uchar': [('bool bGBufferWater', 'unsigned char bGBufferWater')],
    'int_ifelse': [('bool bGBufferWater', 'int bGBufferWater'), (OLD, '\t\tif ( bGBufferWater )\n\t\t\tnEngineFlags &= ~( %s );\n\t\telse\n\t\t\tnEngineFlags &= ~( %s | DRAWWORLDLISTS_DRAW_WATERSURFACE );\n' % (RRS, RRS))],
}
VARIANTS = {
    'static': [('static inline unsigned long', 'static unsigned long')],
    'static_ifelse': [('static inline unsigned long', 'static unsigned long')] + VARIANTS['ifelse'],
    'static_waterfirst': [('static inline unsigned long', 'static unsigned long')] + VARIANTS['waterfirst'],
}
