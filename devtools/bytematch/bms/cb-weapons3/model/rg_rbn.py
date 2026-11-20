# prop_breakable_ragdoll RagdollBreakNormal: retail puts RandomFloat( 2, 4 ) (buckshot multiplier) in a cold block
M = '\t\t\tfloat flMultiplier = bBuckshot ? RandomFloat( 2, 4 ) : 1.0f;\n'
BK = '\t\t\tbool bBuckshot = ( info.GetDamageType() & DMG_BUCKSHOT ) != 0;\n'
VARIANTS = {
    'mult_if': [(M, '\t\t\tfloat flMultiplier = 1.0f;\n\t\t\tif ( bBuckshot )\n\t\t\t\tflMultiplier = RandomFloat( 2, 4 );\n')],
    'mult_ifelse': [(M, '\t\t\tfloat flMultiplier;\n\t\t\tif ( bBuckshot )\n\t\t\t\tflMultiplier = RandomFloat( 2, 4 );\n'
                        '\t\t\telse\n\t\t\t\tflMultiplier = 1.0f;\n')],
    'mult_direct': [(BK, ''), (M, '\t\t\tfloat flMultiplier = ( info.GetDamageType() & DMG_BUCKSHOT ) ? RandomFloat( 2, 4 ) : 1.0f;\n')],
    'mult_flip': [(M, '\t\t\tfloat flMultiplier = !bBuckshot ? 1.0f : RandomFloat( 2, 4 );\n')],
    'mult_inline': [(M, ''), ('fpmax( flMultiplier * flForce, flMinForce )',
                              'fpmax( ( bBuckshot ? RandomFloat( 2, 4 ) : 1.0f ) * flForce, flMinForce )')],
    'mult_if_force': [(M, ''), ('\t\t\tflForce = fpmax( flMultiplier * flForce, flMinForce );\n',
                                '\t\t\tif ( bBuckshot )\n\t\t\t\tflForce *= RandomFloat( 2, 4 );\n'
                                '\t\t\tflForce = fpmax( flForce, flMinForce );\n')],
}
