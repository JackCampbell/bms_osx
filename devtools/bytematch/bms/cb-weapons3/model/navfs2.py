C = '\t\tint connections = INCLUDE_BLOCKED_AREAS | INCLUDE_INCOMING_CONNECTIONS;\n'
RA = '\t\tunsigned int requiredAttributes = 0;\n'
EA = '\t\tunsigned int excludedAttributes = 0;\n'
MR = '\t\tfloat maxRange = -1.0f;\n'
VARIANTS = {
    '0': [],
    'AFTER_R': [(C, ''), (RA, RA + C)],
    'AFTER_E': [(C, ''), (EA, EA + C)],
    'AFTER_M': [(C, ''), (MR, MR + C)],
    'MFIRST': [(MR, ''), (C, MR + C)],
    'SPLIT': [(C, '\t\tint connections;\n'), (MR, MR + '\t\tconnections = INCLUDE_BLOCKED_AREAS | INCLUDE_INCOMING_CONNECTIONS;\n')],
}
