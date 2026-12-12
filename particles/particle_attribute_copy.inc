//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Copy particle attributes between slots
//
//===========================================================================//

void CParticleAttributeAddressTable::CopyParticleAttributes( int nSrcIndex, int nDestIndex ) const
{
	for( int p = 0; p < ARRAYSIZE( m_pAttributes ); p++ )
	{
		switch( m_nFloatStrides[p] )
		{
			case 4:										// move a float
				m_pAttributes[p][nDestIndex] = m_pAttributes[p][nSrcIndex];
				break;

			case 12:										// move a vec3
			{
				// sse weirdness
				int oldidxsse = 12 * ( nDestIndex >> 2 );
				int oldofs = oldidxsse + ( nDestIndex & 3 );
				int lastidxsse = 12 * ( nSrcIndex >> 2 );
				int lastofs = lastidxsse + ( nSrcIndex & 3 );

				m_pAttributes[p][oldofs] = m_pAttributes[p][lastofs];
				m_pAttributes[p][4 + oldofs] = m_pAttributes[p][4 + lastofs];
				m_pAttributes[p][8 + oldofs] = m_pAttributes[p][8 + lastofs];
				break;
			}
		}
	}
}
