//-----------------------------------------------------------------------------
// Purpose: Color of a layer
//-----------------------------------------------------------------------------
static Color GetLayerColor( KeyValues *pLayer )
{
	int r = 255, g = 255, b = 255, a = 255;
	sscanf( pLayer->GetString( "color", "255 255 255 255" ), "%d %d %d %d", &r, &g, &b, &a );
	return Color( r, g, b, a );
}
