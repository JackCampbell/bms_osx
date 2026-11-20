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

struct RGBA
{
	unsigned char r, g, b, a;
};

unsigned char *ResizeImageRGBA( int nDestWide, int nDestTall, int nSrcWide, int nSrcTall, unsigned char *pSrcBytes )
{
	RGBA *pSrc = (RGBA *)pSrcBytes;
	RGBA *pDest = new RGBA[ nDestWide * nDestTall ];
	RGBA *pTemp = new RGBA[ nSrcWide * nDestTall ];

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
			RGBA *pIn0 = &pSrc[ nSrc * nSrcWide ];
			RGBA *pIn1 = &pSrc[ ( nSrc + 1 ) * nSrcWide ];
			RGBA *pOut = &pTemp[ y * nSrcWide ];
			for ( int x = 0; x < nSrcWide; x++ )
			{
				pOut[x].r = (unsigned char)( pIn1[x].r * flFrac + pIn0[x].r * flInv );
				pOut[x].g = (unsigned char)( pIn1[x].g * flFrac + pIn0[x].g * flInv );
				pOut[x].b = (unsigned char)( pIn1[x].b * flFrac + pIn0[x].b * flInv );
				pOut[x].a = (unsigned char)( pIn1[x].a * flFrac + pIn0[x].a * flInv );
			}
		}

		// past the last source row: copy the nearest row
		for ( ; y < nDestTall; y++ )
		{
			RGBA *pIn = &pSrc[ (int)( y * ( (float)nSrcTall / (float)nDestTall ) ) * nSrcWide ];
			RGBA *pOut = &pTemp[ y * nSrcWide ];
			for ( int x = 0; x < nSrcWide; x++ )
			{
				pOut[x].r = pIn[x].r;
				pOut[x].g = pIn[x].g;
				pOut[x].b = pIn[x].b;
				pOut[x].a = pIn[x].a;
			}
		}
	}
	else if ( nDestTall < nSrcTall )
	{
		int nRatio = nSrcTall / nDestTall;
		for ( int y = 0; y < nDestTall; y++ )
		{
			int nSrcY = (int)( y * ( (float)nSrcTall / (float)nDestTall ) );
			RGBA *pOut = &pTemp[ y * nSrcWide ];
			for ( int x = 0; x < nSrcWide; x++ )
			{
				int r = 0, g = 0, b = 0, a = 0;
				RGBA *p = &pSrc[ nSrcY * nSrcWide + x ];
				for ( int i = 0; i < nRatio; i++ )
				{
					r += p->r;
					g += p->g;
					b += p->b;
					a += p->a;
					p += nSrcWide;
				}
				pOut[x].r = r / nRatio;
				pOut[x].g = g / nRatio;
				pOut[x].b = b / nRatio;
				pOut[x].a = a / nRatio;
			}
		}
	}
	else
	{
		memcpy( pTemp, pSrc, nSrcWide * nDestTall * sizeof( RGBA ) );
	}

	// columns: nSrcWide x nDestTall -> nDestWide x nDestTall
	if ( nDestWide > nSrcWide )
	{
		// the last column has no right neighbour
		for ( int y = 0; y < nDestTall; y++ )
		{
			RGBA *pIn = &pTemp[ y * nSrcWide + nSrcWide - 1 ];
			RGBA *pOut = &pDest[ y * nDestWide + nDestWide - 1 ];
			pOut->r = pIn->r;
			pOut->g = pIn->g;
			pOut->b = pIn->b;
			pOut->a = pIn->a;
		}

		for ( int x = nDestWide - 2; x >= 0; x-- )
		{
			float flSrc = x * ( (float)nSrcWide / (float)nDestWide );
			int nSrc = (int)flSrc;
			float flFrac = flSrc - nSrc;
			float flInv = 1.0f - flFrac;
			for ( int y = 0; y < nDestTall; y++ )
			{
				RGBA *pIn0 = &pTemp[ y * nSrcWide + nSrc ];
				RGBA *pIn1 = &pTemp[ y * nSrcWide + nSrc + 1 ];
				RGBA *pOut = &pDest[ y * nDestWide + x ];
				pOut->r = (unsigned char)( pIn1->r * flFrac + pIn0->r * flInv );
				pOut->g = (unsigned char)( pIn1->g * flFrac + pIn0->g * flInv );
				pOut->b = (unsigned char)( pIn1->b * flFrac + pIn0->b * flInv );
				pOut->a = (unsigned char)( pIn1->a * flFrac + pIn0->a * flInv );
			}
		}
	}
	else if ( nDestWide < nSrcWide )
	{
		int nRatio = nSrcWide / nDestWide;
		for ( int x = 0; x < nDestWide; x++ )
		{
			int nSrcX = (int)( x * ( (float)nSrcWide / (float)nDestWide ) );
			for ( int y = 0; y < nDestTall; y++ )
			{
				int r = 0, g = 0, b = 0, a = 0;
				RGBA *p = &pTemp[ y * nSrcWide + nSrcX ];
				for ( int i = 0; i < nRatio; i++ )
				{
					r += p[i].r;
					g += p[i].g;
					b += p[i].b;
					a += p[i].a;
				}
				RGBA *pOut = &pDest[ y * nDestWide + x ];
				pOut->r = r / nRatio;
				pOut->g = g / nRatio;
				pOut->b = b / nRatio;
				pOut->a = a / nRatio;
			}
		}
	}
	else
	{
		memcpy( pDest, pTemp, nSrcWide * nDestTall * sizeof( RGBA ) );
	}

	delete [] pTemp;
	return (unsigned char *)pDest;
}
