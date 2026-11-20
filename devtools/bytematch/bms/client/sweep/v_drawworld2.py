RRS = 'DRAWWORLDLISTS_DRAW_REFRACTION | DRAWWORLDLISTS_DRAW_REFLECTION | DRAWWORLDLISTS_DRAW_SKYBOX'
OLD = '\t\tnEngineFlags &= ~( %s );\n\t\tif ( !bGBufferWater )\n\t\t\tnEngineFlags &= ~DRAWWORLDLISTS_DRAW_WATERSURFACE;\n' % RRS
GB = ['DRAWWORLDLISTS_DRAW_GBUFFER_FAST;', 'DRAWWORLDLISTS_DRAW_GBUFFER_FAST2;', 'DRAWWORLDLISTS_DRAW_GBUFFER_FAST3;', 'DRAWWORLDLISTS_DRAW_GBUFFER;']


def dup(g):
    old = OLD + '\t\tnEngineFlags |= %s\n' % g
    new = ('\t\tif ( bGBufferWater )\n\t\t{\n\t\t\tnEngineFlags &= ~( %s );\n\t\t\tnEngineFlags |= %s\n\t\t}\n\t\telse\n\t\t{\n'
           '\t\t\tnEngineFlags &= ~( %s | DRAWWORLDLISTS_DRAW_WATERSURFACE );\n\t\t\tnEngineFlags |= %s\n\t\t}\n') % (RRS, g, RRS, g)
    return (old, new)


VARIANTS = {
    'ternary': [(OLD, '\t\tnEngineFlags &= bGBufferWater ? ~( %s ) : ~( %s | DRAWWORLDLISTS_DRAW_WATERSURFACE );\n' % (RRS, RRS))],
    'masktern': [(OLD, '\t\tnEngineFlags &= ~( %s | ( bGBufferWater ? 0 : DRAWWORLDLISTS_DRAW_WATERSURFACE ) );\n' % RRS)],
    'int': [('bool bGBufferWater', 'int bGBufferWater')],
    'uchar': [('bool bGBufferWater', 'unsigned char bGBufferWater')],
    'ifelse_neg': [(OLD, '\t\tif ( !bGBufferWater )\n\t\t\tnEngineFlags &= ~( %s | DRAWWORLDLISTS_DRAW_WATERSURFACE );\n\t\telse\n\t\t\tnEngineFlags &= ~( %s );\n' % (RRS, RRS))],
    'dup': [dup(g) for g in GB],
    'gbfirst': [(OLD + '\t\tnEngineFlags |= %s\n' % g, '\t\tnEngineFlags |= %s\n' % g + OLD) for g in GB],
    'notlocal': [('\tunsigned long nEngineFlags = 0;\n', '\tunsigned long nEngineFlags = 0;\n\tbool bClearWater = !bGBufferWater;\n')]
    + [(OLD, OLD.replace('!bGBufferWater', 'bClearWater'))],
}
