G = '\tif ( !g_pGameRules->IsMultiplayer() || !bm_heatmap_enabled.GetBool() || !event )\n\t\treturn;\n'
S = '\tif ( !strcmp( event->GetName(), "player_death" ) )\n'
VARIANTS = {
    '0': [],
    'SPLIT': [(G, '\tif ( !g_pGameRules->IsMultiplayer() || !bm_heatmap_enabled.GetBool() )\n\t\treturn;\n\tif ( !event )\n\t\treturn;\n')],
    'NAME': [(S, '\tconst char *pszName = event->GetName();\n\tif ( !strcmp( pszName, "player_death" ) )\n')],
    'EQ0': [(S, '\tif ( strcmp( event->GetName(), "player_death" ) == 0 )\n')],
    'NULL': [(G, '\tif ( !g_pGameRules->IsMultiplayer() || !bm_heatmap_enabled.GetBool() || event == NULL )\n\t\treturn;\n')],
    'NEST': [(G, '\tif ( g_pGameRules->IsMultiplayer() && bm_heatmap_enabled.GetBool() && event )\n\t{\n'), (S + '\t{\n\t\tLogDeath( event );\n\t}\n', '\tif ( !strcmp( event->GetName(), "player_death" ) )\n\t{\n\t\tLogDeath( event );\n\t}\n\t}\n')],
}
