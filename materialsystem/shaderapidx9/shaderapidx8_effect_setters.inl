void CShaderAPIDx8::SetXogState( const GPU_XogState_t &state )
{
	m_XogState = state;
}

void CShaderAPIDx8::SetXogGradientTex( ITexture *pTexture )
{
	m_pXogGradientTex = pTexture;
}

void CShaderAPIDx8::SetNihiShieldState( const GPU_NIHI_SHIELD_DATA_t &state )
{
	m_NihiShieldState = state;
}

void CShaderAPIDx8::SetNextGenBloomState( const GPU_NEXTGEN_BLOOM_t &state )
{
	m_NextGenBloomState = state;
}
