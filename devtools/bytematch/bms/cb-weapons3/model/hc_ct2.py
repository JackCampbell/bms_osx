exec(open(__file__.rsplit("/", 1)[0] + "/hc_ct.py").read()) if "__file__" in dir() else exec(open("/Users/yashsingh/.t3/worktrees/source-engine/t3-40c2622c-f09b9714060df958/devtools/bytematch/bms/cb-weapons3/model/hc_ct.py").read())
V = VARIANTS['V'][0]
P0 = '\t\t\t\tm_bPlayerInRange = bInRange;\n\n\t\t\t\tCBlackMesaPlayer *pPlayer = ToBlackMesaPlayer( pLocalPlayer );\n'
VARIANTS = {
    'V': [V],
    'VPB': [V, (P0, '\t\t\t\tCBlackMesaPlayer *pPlayer = ToBlackMesaPlayer( pLocalPlayer );\n\t\t\t\tm_bPlayerInRange = bInRange;\n\n')],
    'VPD': [V, (P0, '\t\t\t\tm_bPlayerInRange = bInRange;\n\n\t\t\t\tCBlackMesaPlayer *pPlayer;\n\t\t\t\tpPlayer = ToBlackMesaPlayer( pLocalPlayer );\n')],
    'VPS': [V, (P0, '\t\t\t\tm_bPlayerInRange = bInRange;\n\n\t\t\t\tCBlackMesaPlayer *pPlayer = static_cast< CBlackMesaPlayer * >( pLocalPlayer );\n')],
    'VPU': [V, (P0, '\t\t\t\tm_bPlayerInRange = bInRange;\n\n\t\t\t\tCBlackMesaPlayer *pPlayer = ToBlackMesaPlayer( UTIL_GetLocalPlayer() );\n')],
    'VA2': [(L0, '\t\t\tVector vecPlayer = UTIL_GetLocalPlayer()->GetAbsOrigin();\n\t\t\tbool bInRange = ( vecPlayer - GetAbsOrigin() ).Length() < m_flChargerRange;\n'),
            ('\t\tCBasePlayer *pLocalPlayer = UTIL_GetLocalPlayer();\n\t\tif ( pLocalPlayer && pLocalPlayer->IsAlive() )\n',
             '\t\tCBasePlayer *pLocalPlayer = UTIL_GetLocalPlayer();\n\t\tif ( pLocalPlayer )\n\t\tif ( pLocalPlayer->IsAlive() )\n')],
}
