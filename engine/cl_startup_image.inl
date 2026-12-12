#line 2282
void CL_GetStartupImage( char *pOutBuffer, int nOutBufferSize )
{
	float flAspectRatio = GetScreenAspect();
	const char *pszSuffix = "";
	if ( flAspectRatio > 1.7f && flAspectRatio < 1.8f )
	{
		pszSuffix = "_widescreen";
	}
	else if ( flAspectRatio == 1.6f )
	{
		pszSuffix = "_widescreen_16_10";
	}
	Q_snprintf( pOutBuffer, nOutBufferSize, "console/startup%s", pszSuffix );
}
