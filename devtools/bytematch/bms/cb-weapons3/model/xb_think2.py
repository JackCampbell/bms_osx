exec(open('/Users/yashsingh/.t3/worktrees/source-engine/t3-40c2622c-f09b9714060df958/devtools/bytematch/bms/cb-weapons3/model/xb_think.py').read())
T0 = '''		if ( m_nIamDead == 0 && m_iHealth < sk_xen_barrel_hp_explosion_threshold.GetInt() )
		{
			if ( m_tMyState != XEN_BARREL_STATE_IDLE )
			{
				GoToIdle();
			}
			return;
		}

		if ( bDamaged && gpGlobals->curtime > m_flNextFlinchTime )
		{
			m_flNextFlinchTime = gpGlobals->curtime + RandomInt( sk_xen_barrel_flinch_delay_min.GetFloat(), sk_xen_barrel_flinch_delay_max.GetFloat() );
			if ( m_tMyState != XEN_BARREL_STATE_FLINCH )
			{
				PropSetSequence( m_nSeqFlinch );
				m_tMyState = XEN_BARREL_STATE_FLINCH;
			}
			return;
		}

		if ( m_nVariantType == XEN_BARREL_CACTUS_REGENERATOR && m_iHealth != m_iMaxHealth )
		{
			if ( m_tMyState != XEN_BARREL_STATE_REGENERATE )
			{
				m_flRegenAccum = 0;
				UpdateSwellPose();
				m_tMyState = XEN_BARREL_STATE_REGENERATE;
			}
			return;
		}

		if ( m_tMyState != XEN_BARREL_STATE_IDLE )
		{
			GoToIdle();
		}
	}'''
THRB = '''			if ( m_tMyState != XEN_BARREL_STATE_IDLE )
			{
				GoToIdle();
			}'''
FLB = '''			m_flNextFlinchTime = gpGlobals->curtime + RandomInt( sk_xen_barrel_flinch_delay_min.GetFloat(), sk_xen_barrel_flinch_delay_max.GetFloat() );
			if ( m_tMyState != XEN_BARREL_STATE_FLINCH )
			{
				PropSetSequence( m_nSeqFlinch );
				m_tMyState = XEN_BARREL_STATE_FLINCH;
			}'''
RGB = '''			if ( m_tMyState != XEN_BARREL_STATE_REGENERATE )
			{
				m_flRegenAccum = 0;
				UpdateSwellPose();
				m_tMyState = XEN_BARREL_STATE_REGENERATE;
			}'''
IDB = '''			if ( m_tMyState != XEN_BARREL_STATE_IDLE )
			{
				GoToIdle();
			}'''
# threshold handled last in source
LAST = f'''		if ( m_nIamDead != 0 || m_iHealth >= sk_xen_barrel_hp_explosion_threshold.GetInt() )
		{{
			if ( bDamaged && gpGlobals->curtime > m_flNextFlinchTime )
			{{
{FLB}
				return;
			}}
			if ( m_nVariantType == XEN_BARREL_CACTUS_REGENERATOR && m_iHealth != m_iMaxHealth )
			{{
{RGB}
				return;
			}}
{IDB}
			return;
		}}
{THRB}
	}}'''
# nested: health test wraps the rest
NEST = f'''		if ( m_nIamDead == 0 )
		{{
			if ( m_iHealth < sk_xen_barrel_hp_explosion_threshold.GetInt() )
			{{
{THRB}
				return;
			}}
		}}

		if ( bDamaged && gpGlobals->curtime > m_flNextFlinchTime )
		{{
{FLB}
			return;
		}}

		if ( m_nVariantType == XEN_BARREL_CACTUS_REGENERATOR && m_iHealth != m_iMaxHealth )
		{{
{RGB}
			return;
		}}

{IDB.replace(chr(9) + chr(9) + chr(9), chr(9) + chr(9))}
	}}'''
# whole tail as one if / else-if chain with the threshold arm empty-returning through the chain end
CHAIN = f'''		if ( m_nIamDead == 0 && m_iHealth < sk_xen_barrel_hp_explosion_threshold.GetInt() )
		{{
{THRB}
		}}
		else if ( bDamaged && gpGlobals->curtime > m_flNextFlinchTime )
		{{
{FLB}
		}}
		else if ( m_nVariantType == XEN_BARREL_CACTUS_REGENERATOR && m_iHealth != m_iMaxHealth )
		{{
{RGB}
		}}
		else
		{{
{IDB}
		}}
	}}'''
CHAIN_G = CHAIN.replace('if ( m_nIamDead == 0 && m_iHealth < sk_xen_barrel_hp_explosion_threshold.GetInt() )',
                        'if ( m_nIamDead == 0 && m_iHealth < sk_xen_barrel_hp_explosion_threshold.GetInt() )', 1)
GT = ('\t\tif ( m_nIamDead == 0 )\n\t\tif ( m_iHealth < sk_xen_barrel_hp_explosion_threshold.GetInt() )\n\t\t{\n\t\t\tif ( m_tMyState != XEN_BARREL_STATE_IDLE )\n\t\t\t{\n\t\t\t\tGoToIdle();\n\t\t\t}\n\t\t\treturn;',
      '\t\tif ( m_nIamDead == 0 )\n\t\tif ( m_iHealth < sk_xen_barrel_hp_explosion_threshold.GetInt() )\n\t\t{\n\t\t\tif ( m_tMyState == XEN_BARREL_STATE_IDLE )\n\t\t\t\treturn;\n\t\t\tGoToIdle();\n\t\t\treturn;')
GT2 = ('\t\tif ( m_nIamDead == 0 )\n\t\tif ( m_iHealth < sk_xen_barrel_hp_explosion_threshold.GetInt() )\n\t\t{\n\t\t\tif ( m_tMyState != XEN_BARREL_STATE_IDLE )\n\t\t\t{\n\t\t\t\tGoToIdle();\n\t\t\t}\n\t\t\treturn;',
       '\t\tif ( m_nIamDead == 0 )\n\t\tif ( m_iHealth < sk_xen_barrel_hp_explosion_threshold.GetInt() )\n\t\t{\n\t\t\tif ( m_tMyState != XEN_BARREL_STATE_IDLE )\n\t\t\t{\n\t\t\t\tGoToIdle();\n\t\t\t\treturn;\n\t\t\t}\n\t\t\treturn;')
GD = ('\t\tif ( m_nIamDead > 0 )\n\t\t{\n\t\t\tGoToExplode();\n\t\t\treturn;\n\t\t}\n\n\t\tif ( m_nIamDead == 0 )\n',
      '\t\tif ( m_nIamDead > 0 )\n\t\t{\n\t\t\tGoToExplode();\n\t\t\treturn;\n\t\t}\n\t\telse if ( m_nIamDead == 0 )\n')
VARIANTS = {
    'G': [DEAD_NEST],
    'LAST': [(T0, LAST)],
    'NEST': [(T0, NEST)],
    'CHAIN': [(T0, CHAIN)],
    'GT': [DEAD_NEST, GT],
    'GT2': [DEAD_NEST, GT2],
    'GD': [DEAD_NEST, GD],
    'GTHR': [DEAD_NEST, THR],
    'GALL': [DEAD_NEST, THR, FL, RG],
}
