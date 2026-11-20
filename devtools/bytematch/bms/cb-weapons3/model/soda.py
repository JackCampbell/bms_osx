B0 = '''		if ( !pOther )
			return false;

		bool bIsPlayer = pOther->IsPlayer();
		if ( !bIsPlayer )
			return false;

		float flHealth = MAX( prop_soda_health.GetFloat(), 0.0f );
		if ( pOther->TakeHealth( flHealth, DMG_GENERIC ) <= 0 )
			return false;
'''
EV = '''		EmitSound( "item.Soda" );

		IGameEvent *event = gameeventmanager->CreateEvent( "item_pickup" );
		if ( event )
		{
			CBasePlayer *pBasePlayer = ToBasePlayer( pOther );
			event->SetInt( "userid", pBasePlayer ? pBasePlayer->GetUserID() : 0 );
			event->SetInt( "itemid", 28 );
			event->SetInt( "ammoid", -1 );
			event->SetInt( "weaponid", -1 );
			event->SetInt( "count", 0 );
			gameeventmanager->FireEvent( event );
		}

		UTIL_Remove( this );
		return bIsPlayer;
'''
IND = lambda s, n: '\n'.join(('\t' * n + l if l else l) for l in s.split('\n'))
S1 = '''		if ( !pOther )
			return false;

		bool bIsPlayer = pOther->IsPlayer();
		if ( bIsPlayer )
		{
			float flHealth = MAX( prop_soda_health.GetFloat(), 0.0f );
			if ( pOther->TakeHealth( flHealth, DMG_GENERIC ) <= 0 )
				return false;

''' + IND(EV.replace('\t\treturn bIsPlayer;\n', ''), 1) + '''		}
		return bIsPlayer;
'''
S2 = '''		if ( !pOther )
			return false;

		bool bIsPlayer = pOther->IsPlayer();
		if ( bIsPlayer )
		{
			float flHealth = MAX( prop_soda_health.GetFloat(), 0.0f );
			if ( pOther->TakeHealth( flHealth, DMG_GENERIC ) <= 0 )
			{
				bIsPlayer = false;
			}
			else
			{
''' + IND(EV.replace('\t\treturn bIsPlayer;\n', ''), 2) + '''			}
		}
		return bIsPlayer;
'''
S3 = '''		bool bIsPlayer = false;
		if ( pOther )
		{
			bIsPlayer = pOther->IsPlayer();
			if ( bIsPlayer )
			{
				float flHealth = MAX( prop_soda_health.GetFloat(), 0.0f );
				if ( pOther->TakeHealth( flHealth, DMG_GENERIC ) <= 0 )
					return false;

''' + IND(EV.replace('\t\treturn bIsPlayer;\n', ''), 2) + '''			}
		}
		return bIsPlayer;
'''
VARIANTS = {'0': [], 'S1': [(B0 + '\n' + EV, S1)], 'S2': [(B0 + '\n' + EV, S2)], 'S3': [(B0 + '\n' + EV, S3)]}
S4 = S2.replace('''		if ( !pOther )
			return false;

		bool bIsPlayer = pOther->IsPlayer();
''', '''		bool bIsPlayer = pOther ? pOther->IsPlayer() : false;
''')
S5 = '''		if ( !pOther )
			return false;

		bool bIsPlayer = pOther->IsPlayer();
		if ( !bIsPlayer )
			return bIsPlayer;

		float flHealth = MAX( prop_soda_health.GetFloat(), 0.0f );
		if ( pOther->TakeHealth( flHealth, DMG_GENERIC ) <= 0 )
			return false;

''' + EV
S6 = S2.replace('\t\t\t\tbIsPlayer = false;\n', '\t\t\t\treturn false;\n')
VARIANTS = {'S2': [(B0 + '\n' + EV, S2)], 'S4': [(B0 + '\n' + EV, S4)], 'S5': [(B0 + '\n' + EV, S5)], 'S6': [(B0 + '\n' + EV, S6)]}
U0 = '''					CBasePlayer *pBasePlayer = ToBasePlayer( pOther );
					event->SetInt( "userid", pBasePlayer ? pBasePlayer->GetUserID() : 0 );
'''
S7 = S4.replace(U0, '''					CBasePlayer *pBasePlayer = ToBasePlayer( pOther );
					int nUserID = pBasePlayer ? pBasePlayer->GetUserID() : 0;
					event->SetInt( "userid", nUserID );
''')
S8 = S4.replace(U0, '''					CBasePlayer *pBasePlayer = ToBasePlayer( pOther );
					int nUserID = 0;
					if ( pBasePlayer )
						nUserID = pBasePlayer->GetUserID();
					event->SetInt( "userid", nUserID );
''')
S9 = S4.replace(U0, '''					event->SetInt( "userid", ToBasePlayer( pOther ) ? ToBasePlayer( pOther )->GetUserID() : 0 );
''')
VARIANTS = {'S4': [(B0 + '\n' + EV, S4)], 'S7': [(B0 + '\n' + EV, S7)], 'S8': [(B0 + '\n' + EV, S8)], 'S9': [(B0 + '\n' + EV, S9)]}
