# RagdollBreakNormal force locals: buckshot test inside the ternary (rg_rbn mult_direct), declaration orders,
# blast test and damage inline
import itertools
T = '\t\t\t'
DMG = T + 'float flDamage = info.GetDamage();\n'
BL = T + 'bool bBlast = ( info.GetDamageType() & DMG_BLAST ) != 0;\n'
BK = T + 'bool bBuckshot = ( info.GetDamageType() & DMG_BUCKSHOT ) != 0;\n'
MIN = T + 'float flMinForce = RandomFloat( 1024, 2048 );\n'
FRC = T + 'float flForce = ( bBlast ? 32.0f : 128.0f ) * flDamage;\n'
MUL = T + 'float flMultiplier = bBuckshot ? RandomFloat( 2, 4 ) : 1.0f;\n'
OLD = DMG + BL + BK + MIN + FRC + MUL
MULD = T + 'float flMultiplier = ( info.GetDamageType() & DMG_BUCKSHOT ) ? RandomFloat( 2, 4 ) : 1.0f;\n'
FRCD = T + 'float flForce = ( ( info.GetDamageType() & DMG_BLAST ) ? 32.0f : 128.0f ) * flDamage;\n'
FRCI = T + 'float flForce = ( bBlast ? 32.0f : 128.0f ) * info.GetDamage();\n'
FRCDI = T + 'float flForce = ( ( info.GetDamageType() & DMG_BLAST ) ? 32.0f : 128.0f ) * info.GetDamage();\n'
VARIANTS = {
    'md': [(OLD, DMG + BL + MIN + FRC + MULD)],
    'md_minlast': [(OLD, DMG + BL + FRC + MIN + MULD)],
    'md_mulfirst': [(OLD, DMG + BL + MIN + MULD + FRC)],
    'md_bd': [(OLD, DMG + MIN + FRCD + MULD)],
    'md_bd_minlast': [(OLD, DMG + FRCD + MIN + MULD)],
    'md_di': [(OLD, BL + MIN + FRCI + MULD)],
    'md_bd_di': [(OLD, MIN + FRCDI + MULD)],
    'md_bd_di_minlast': [(OLD, FRCDI + MIN + MULD)],
    'md_bd_di_mulmid': [(OLD, MIN + MULD + FRCDI)],
    'md_blfirst': [(OLD, BL + DMG + MIN + FRC + MULD)],
    'md_minfirst': [(OLD, MIN + DMG + BL + FRC + MULD)],
}
