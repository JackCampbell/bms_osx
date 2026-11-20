# prop_breakable_ragdoll ClampRagdollCoord( float ) forms, scored on RagdollBreakNormal (retail: maxss against the
# constant in memory three times, minss with a memory operand, no spilled constant)
B = '\treturn fpmax( fpmin( flValue, RAGDOLL_COORD_MAX ), -RAGDOLL_COORD_MAX );'
F = '\tif ( !IsFinite( flValue ) )\n\t\treturn -RAGDOLL_COORD_MAX;\n\n'
VARIANTS = {
    'minswap': [(B, '\treturn fpmax( fpmin( RAGDOLL_COORD_MAX, flValue ), -RAGDOLL_COORD_MAX );')],
    'maxswap': [(B, '\treturn fpmax( -RAGDOLL_COORD_MAX, fpmin( flValue, RAGDOLL_COORD_MAX ) );')],
    'bothswap': [(B, '\treturn fpmax( -RAGDOLL_COORD_MAX, fpmin( RAGDOLL_COORD_MAX, flValue ) );')],
    'maxmin': [(B, '\treturn fpmin( fpmax( flValue, -RAGDOLL_COORD_MAX ), RAGDOLL_COORD_MAX );')],
    'clamp': [(B, '\treturn clamp( flValue, -RAGDOLL_COORD_MAX, RAGDOLL_COORD_MAX );')],
    'Clamp': [(B, '\treturn Clamp( flValue, -RAGDOLL_COORD_MAX, RAGDOLL_COORD_MAX );')],
    'MAXMIN': [(B, '\treturn MAX( MIN( flValue, RAGDOLL_COORD_MAX ), -RAGDOLL_COORD_MAX );')],
    'MaxMin': [(B, '\treturn Max( Min( flValue, RAGDOLL_COORD_MAX ), -RAGDOLL_COORD_MAX );')],
    'ifs': [(B, '\tif ( flValue > RAGDOLL_COORD_MAX )\n\t\treturn RAGDOLL_COORD_MAX;\n\tif ( flValue < -RAGDOLL_COORD_MAX )\n'
                '\t\treturn -RAGDOLL_COORD_MAX;\n\treturn flValue;')],
    'ifs_lo': [(B, '\tif ( flValue < -RAGDOLL_COORD_MAX )\n\t\treturn -RAGDOLL_COORD_MAX;\n\tif ( flValue > RAGDOLL_COORD_MAX )\n'
                   '\t\treturn RAGDOLL_COORD_MAX;\n\treturn flValue;')],
    'local': [(B, '\tconst float flMax = RAGDOLL_COORD_MAX;\n\treturn fpmax( fpmin( flValue, flMax ), -flMax );')],
    'finite_last': [(F + B, '\treturn IsFinite( flValue ) ? fpmax( fpmin( flValue, RAGDOLL_COORD_MAX ), -RAGDOLL_COORD_MAX ) : '
                            '-RAGDOLL_COORD_MAX;')],
}
