extern ConVar mat_slopescaledepthbias_shadowmap;
extern ConVar mat_depthbias_shadowmap;

#if !( defined( __linux__ ) && defined( __i386__ ) && __GNUC__ == 4 && __GNUC_MINOR__ == 8 )
int CHardwareConfig::GetShadowFilterMode( bool bForceLowQualityShadows, bool bPS30 ) const
{
	return 0;
}
#endif

float CHardwareConfig::GetShadowDepthBias() const
{
	return mat_depthbias_shadowmap.GetFloat();
}

float CHardwareConfig::GetShadowSlopeScaleDepthBias() const
{
	return mat_slopescaledepthbias_shadowmap.GetFloat();
}
