D0 = '\t\tVector vecDir = pEntity->GetAbsOrigin() - GetAbsOrigin();\n\t\tfloat flDist = VectorNormalize( vecDir );\n'
VARIANTS = {
    '0': [],
    'SUB': [(D0, '\t\tVector vecDir;\n\t\tVectorSubtract( pEntity->GetAbsOrigin(), GetAbsOrigin(), vecDir );\n\t\tfloat flDist = VectorNormalize( vecDir );\n')],
    'NIP': [(D0, '\t\tVector vecDir = pEntity->GetAbsOrigin() - GetAbsOrigin();\n\t\tfloat flDist = vecDir.NormalizeInPlace();\n')],
    'ASG': [(D0, '\t\tVector vecDir;\n\t\tvecDir = pEntity->GetAbsOrigin() - GetAbsOrigin();\n\t\tfloat flDist = VectorNormalize( vecDir );\n')],
    'REF': [(D0, '\t\tconst Vector &vecOrigin = GetAbsOrigin();\n\t\tVector vecDir = pEntity->GetAbsOrigin() - vecOrigin;\n\t\tfloat flDist = VectorNormalize( vecDir );\n')],
    'LEN': [(D0, '\t\tVector vecDir = pEntity->GetAbsOrigin() - GetAbsOrigin();\n\t\tfloat flDist = vecDir.Length();\n\t\tVectorNormalize( vecDir );\n')],
}
