//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: RGBA8888 image resize for the loading screen image generator
//			(init_0218): rows first into a temporary image, then columns.
//			Shrinking averages whole source pixels, growing interpolates.
//
//=============================================================================//

#include <string.h>
#include "tier0/platform.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

unsigned char *ResizeImageRGBA( int nDestWide, int nDestTall, int nSrcWide, int nSrcTall, unsigned char *pSrc )
{
	unsigned char *pDest = (unsigned char *)new uint32[ nDestWide * nDestTall ];
	unsigned char *pTemp = (unsigned char *)new uint32[ nSrcWide * nDestTall ];

	// rows: nSrcWide x nSrcTall -> nSrcWide x nDestTall
	if ( nDestTall > nSrcTall )
	{
		int y = 0;
		for ( ; y < nDestTall - 1; y++ )
		{
			float flSrc = y * ( (float)nSrcTall / (float)nDestTall );
			int nSrc = (int)flSrc;
			if ( nSrc == nSrcTall - 1 )
				break;

			float flFrac = flSrc - nSrc;
			float flInv = 1.0f - flFrac;
			unsigned char *pIn0 = pSrc + nSrc * nSrcWide * 4;
			unsigned char *pIn1 = pSrc + ( nSrc * nSrcWide + nSrcWide ) * 4;
			unsigned char *pOut = pTemp + y * nSrcWide * 4;
			for ( int x = 0; x < nSrcWide; x++ )
			{
				pOut[0] = (int)( pIn1[0] * flFrac + pIn0[0] * flInv );
				pOut[1] = (int)( pIn1[1] * flFrac + pIn0[1] * flInv );
				pOut[2] = (int)( pIn1[2] * flFrac + pIn0[2] * flInv );
				pOut[3] = (int)( pIn1[3] * flFrac + pIn0[3] * flInv );
				pOut += 4;
				pIn0 += 4;
				pIn1 += 4;
			}
		}

		// past the last source row: copy the nearest row
		for ( ; y < nDestTall; y++ )
		{
			unsigned char *pIn = pSrc + (int)( y * ( (float)nSrcTall / (float)nDestTall ) ) * nSrcWide * 4;
			unsigned char *pOut = pTemp + y * nSrcWide * 4;
			for ( int x = 0; x < nSrcWide; x++ )
			{
				pOut[0] = pIn[0];
				pOut[1] = pIn[1];
				pOut[2] = pIn[2];
				pOut[3] = pIn[3];
				pOut += 4;
				pIn += 4;
			}
		}
	}
	else if ( nDestTall < nSrcTall )
	{
		int nRatio = nSrcTall / nDestTall;
		for ( int y = 0; y < nDestTall; y++ )
		{
			unsigned char *pIn = pSrc + (int)( y * ( (float)nSrcTall / (float)nDestTall ) ) * nSrcWide * 4;
			unsigned char *pOut = pTemp + y * nSrcWide * 4;
			for ( int x = 0; x < nSrcWide; x++ )
			{
				int r = 0, g = 0, b = 0, a = 0;
				unsigned char *p = pIn;
				for ( int i = 0; i < nRatio; i++ )
				{
					r += p[0];
					g += p[1];
					b += p[2];
					a += p[3];
					p += nSrcWide * 4;
				}
				pOut[0] = r / nRatio;
				pOut[1] = g / nRatio;
				pOut[2] = b / nRatio;
				pOut[3] = a / nRatio;
				pOut += 4;
				pIn += 4;
			}
		}
	}
	else
	{
		memcpy( pTemp, pSrc, nSrcWide * nDestTall * 4 );
	}

	// columns: nSrcWide x nDestTall -> nDestWide x nDestTall
	if ( nDestWide > nSrcWide )
	{
		// the last column has no right neighbour
		for ( int y = 0; y < nDestTall; y++ )
		{
			unsigned char *pIn = pTemp + ( y * nSrcWide + nSrcWide - 1 ) * 4;
			unsigned char *pOut = pDest + ( y * nDestWide + nDestWide - 1 ) * 4;
			pOut[0] = pIn[0];
			pOut[1] = pIn[1];
			pOut[2] = pIn[2];
			pOut[3] = pIn[3];
		}

		for ( int x = nDestWide - 2; x >= 0; x-- )
		{
			float flSrc = x * ( (float)nSrcWide / (float)nDestWide );
			int nSrc = (int)flSrc;
			float flFrac = flSrc - nSrc;
			float flInv = 1.0f - flFrac;
			for ( int y = 0; y < nDestTall; y++ )
			{
				unsigned char *pIn = pTemp + ( y * nSrcWide + nSrc ) * 4;
				unsigned char *pOut = pDest + ( y * nDestWide + x ) * 4;
				pOut[0] = (int)( pIn[4] * flFrac + pIn[0] * flInv );
				pOut[1] = (int)( pIn[5] * flFrac + pIn[1] * flInv );
				pOut[2] = (int)( pIn[6] * flFrac + pIn[2] * flInv );
				pOut[3] = (int)( pIn[7] * flFrac + pIn[3] * flInv );
			}
		}
	}
	else if ( nDestWide < nSrcWide )
	{
		int nRatio = nSrcWide / nDestWide;
		for ( int x = 0; x < nDestWide; x++ )
		{
			unsigned char *pIn = pTemp + (int)( x * ( (float)nSrcWide / (float)nDestWide ) ) * 4;
			unsigned char *pOut = pDest + x * 4;
			for ( int y = 0; y < nDestTall; y++ )
			{
				int r = 0, g = 0, b = 0, a = 0;
				unsigned char *p = pIn;
				for ( int i = 0; i < nRatio; i++ )
				{
					r += p[0];
					g += p[1];
					b += p[2];
					a += p[3];
					p += 4;
				}
				pOut[0] = r / nRatio;
				pOut[1] = g / nRatio;
				pOut[2] = b / nRatio;
				pOut[3] = a / nRatio;
				pOut += nDestWide * 4;
				pIn += nSrcWide * 4;
			}
		}
	}
	else
	{
		memcpy( pDest, pTemp, nSrcWide * nDestTall * 4 );
	}

	delete [] pTemp;
	return pDest;
}
