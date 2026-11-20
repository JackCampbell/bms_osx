PASTE = '''			if ( m_tMyState != XEN_BARREL_STATE_EXPLODE )
			{
				PropSetSequence( m_nSeqExplode );
				SetCycle( 0 );
				ResetSequenceInfo();
				m_tMyState = XEN_BARREL_STATE_EXPLODE;
			}
'''
VARIANTS = {
    '0': [],
    'CALL': [(PASTE, '\t\t\tGoToExplode();\n')],
    'CYC0F': [('SetCycle( 0 );', 'SetCycle( 0.0f );')],
    'HP': [('\t\t\tSetHealth( info.GetDamage() );\n', '\t\t\tm_iHealth = info.GetDamage();\n')],
    'ORD': [('\t\t\tSetHealth( info.GetDamage() );\n\t\t\tm_nIamDead = 1;\n', '\t\t\tm_nIamDead = 1;\n\t\t\tSetHealth( info.GetDamage() );\n')],
}
