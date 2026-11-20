D0 = '''		bool bIncludeIncoming = true;
		bool bExcludeOutgoing = false;
'''
O0 = '''				bIncludeIncoming = false;
				bExcludeOutgoing = false;
'''
I0 = '''				bIncludeIncoming = true;
				bExcludeOutgoing = true;
'''
C0 = '''		int connections = INCLUDE_BLOCKED_AREAS;
		if ( bIncludeIncoming )
			connections |= INCLUDE_INCOMING_CONNECTIONS;
		if ( bExcludeOutgoing )
			connections |= EXCLUDE_OUTGOING_CONNECTIONS;
'''
BASE = [(D0, '\t\tint connections = INCLUDE_BLOCKED_AREAS | INCLUDE_INCOMING_CONNECTIONS;\n'),
        (O0, '\t\t\t\tconnections = INCLUDE_BLOCKED_AREAS;\n'),
        (I0, '\t\t\t\tconnections = INCLUDE_BLOCKED_AREAS | INCLUDE_INCOMING_CONNECTIONS | EXCLUDE_OUTGOING_CONNECTIONS;\n'),
        (C0, '')]
LATE = [(D0, ''), (O0, '\t\t\t\tconnections = INCLUDE_BLOCKED_AREAS;\n'),
        (I0, '\t\t\t\tconnections = INCLUDE_BLOCKED_AREAS | INCLUDE_INCOMING_CONNECTIONS | EXCLUDE_OUTGOING_CONNECTIONS;\n'),
        (C0, ''), ('\t\tunsigned int requiredAttributes = 0;\n', '\t\tint connections = INCLUDE_BLOCKED_AREAS | INCLUDE_INCOMING_CONNECTIONS;\n\t\tunsigned int requiredAttributes = 0;\n')]
LAST = [(D0, ''), (O0, '\t\t\t\tconnections = INCLUDE_BLOCKED_AREAS;\n'),
        (I0, '\t\t\t\tconnections = INCLUDE_BLOCKED_AREAS | INCLUDE_INCOMING_CONNECTIONS | EXCLUDE_OUTGOING_CONNECTIONS;\n'),
        (C0, ''), ('\t\tfloat maxRange = -1.0f;\n', '\t\tfloat maxRange = -1.0f;\n\t\tint connections = INCLUDE_BLOCKED_AREAS | INCLUDE_INCOMING_CONNECTIONS;\n')]
VARIANTS = {'0': [], 'BASE': BASE, 'LATE': LATE, 'LAST': LAST}
F0 = '\t\tfor ( int i = 1; i < args.ArgC(); )\n'
F1 = '\t\tfor ( int i = 1; i < args.ArgC(); ++i )\n'
INC = '\t\t\t\t++i;\n'
R0 = '\t\t\t\tmaxRange = atof( args[i + 1] );\n\t\t\t\ti += 2;\n'
E0 = '\t\t\telse\n\t\t\t{\n\t\t\t\t++i;\n\t\t\t}\n'


def loop1(base):
    return base + [(F0, F1), (E0, ''), (INC, ''), (R0, '\t\t\t\tmaxRange = atof( args[i + 1] );\n\t\t\t\t++i;\n')]


VARIANTS = {'BASE': BASE, 'BL1': loop1(BASE), 'L1': loop1([])}
B = loop1(BASE)
R1 = '\t\t\t\tmaxRange = atof( args[i + 1] );\n\t\t\t\t++i;\n'
VARIANTS = {
    'BL1': B,
    'PRE': B + [(R1, '\t\t\t\tmaxRange = atof( args[++i] );\n')],
    'POST': B + [(R1, '\t\t\t\tmaxRange = atof( args[i + 1] );\n\t\t\t\ti++;\n')],
    'NOSKIP': B + [(R1, '\t\t\t\tmaxRange = atof( args[i + 1] );\n')],
    'SKIP2': B + [(R1, '\t\t\t\tmaxRange = atof( args[i + 1] );\n\t\t\t\ti += 1;\n')],
}
