# animbeam Spawn: VectorNormalize after VectorAngles (sweep2's order:342, 2336 -> 943 diff lines, 17506 B vs retail
# 17490), as the starting point for --iterate
N = '\t\tVectorNormalize( vecDir );\n\n\t\tVectorAngles( vecDir, Vector( 0, 0, 1 ), angles );\n'
VARIANTS = {
    'norm_after': [(N, '\t\tVectorAngles( vecDir, Vector( 0, 0, 1 ), angles );\n\n\t\tVectorNormalize( vecDir );\n')],
    'norm_after_set': [(N + '\t\tSetAbsAngles( angles );\n',
                        '\t\tVectorAngles( vecDir, Vector( 0, 0, 1 ), angles );\n\t\tSetAbsAngles( angles );\n\n'
                        '\t\tVectorNormalize( vecDir );\n')],
}
