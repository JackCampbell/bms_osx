//-----------------------------------------------------------------------------
// Purpose: Creates a font for a text layer
//-----------------------------------------------------------------------------
static vgui::HFont CreateLayerFont( KeyValues *pLayer, float flScale )
{
	const char *pszFont = pLayer->GetString( "font", "" );
	const char *pszFontFile = pLayer->GetString( "fontfile", "" );
	if ( pszFontFile[0] && !g_pMatSystemSurface->AddCustomFontFile( pszFont, pszFontFile ) )
	{
		Warning( "%s: could not add font file %s\n", STARTUP_SCREEN_FILE, pszFontFile );
	}

	int nTall = Max( 1, RoundFloatToInt( pLayer->GetFloat( "tall", 18.0f ) * flScale ) );
	vgui::HFont hFont = g_pMatSystemSurface->CreateFont();
	g_pMatSystemSurface->SetFontGlyphSet( hFont, pszFont, nTall, pLayer->GetInt( "weight", 0 ), 0, 0, vgui::ISurface::FONTFLAG_ANTIALIAS );
	return hFont;
}
