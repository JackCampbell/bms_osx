uint32 CShaderAPIDx8::CompareExchangeShareableTextureLock( ShaderAPITextureHandle_t textureHandle, uint32 nValue, uint32 nComperand )
{
	uint32 nPrevious = 0;
	if ( textureHandle != INVALID_SHADERAPI_TEXTURE_HANDLE )
	{
		Texture_t &tex = GetTexture( textureHandle );
		if ( tex.m_Flags & Texture_t::IS_ALLOCATED )
		{
			nPrevious = nComperand;
			__atomic_compare_exchange_n( &tex.m_nShareableLock, &nPrevious, nValue, false, nValue ? __ATOMIC_ACQUIRE : __ATOMIC_RELEASE, nValue ? __ATOMIC_ACQUIRE : __ATOMIC_RELAXED );
		}
	}
	return nPrevious;
}
