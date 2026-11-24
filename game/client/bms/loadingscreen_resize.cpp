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

#ifdef _MSC_VER
__declspec(noinline)
#endif
static void ShrinkRows( int nDestWide, int nSrcWide, int nDestTall, int nSrcTall, RGBA *pSrc, RGBA *pTemp )
{
	int nRatio = nSrcTall / nDestTall;
	for ( int y = 0; y < nDestTall; y++ )
	{
		int nSrcY = (int)( ( (float)y / (float)nDestTall ) * nSrcTall );
		RGBA *pRow = &pSrc[ nSrcY * nSrcWide ];
		for ( int x = 0; x < nSrcWide; x++ )
		{
			int r = 0, g = 0, b = 0, a = 0;
			for ( int i = 0; i < nRatio; i++ )
			{
				r += pRow[ i * nSrcWide + x ].r;
				g += pRow[ i * nSrcWide + x ].g;
				b += pRow[ i * nSrcWide + x ].b;
				a += pRow[ i * nSrcWide + x ].a;
			}
			pTemp[ y * nSrcWide + x ].r = r / nRatio;
			pTemp[ y * nSrcWide + x ].g = g / nRatio;
			pTemp[ y * nSrcWide + x ].b = b / nRatio;
			pTemp[ y * nSrcWide + x ].a = a / nRatio;
		}
	}
}

#ifdef _MSC_VER
__declspec(noinline)
#endif
static void GrowRows( int nDestWide, int nSrcWide, int nDestTall, int nSrcTall, RGBA *pSrc, RGBA *pTemp )
{
	int y = 0;
	for ( ; y < nDestTall - 1; y++ )
	{
		float flSrc = ( (float)y / (float)nDestTall ) * nSrcTall;
		int nSrc = (int)flSrc;
		if ( nSrc == nSrcTall - 1 )
			break;

		float flFrac = flSrc - nSrc;
		float flInv = 1.0f - flFrac;
		RGBA *pIn0 = &pSrc[ nSrc * nSrcWide ];
		RGBA *pIn1 = pIn0 + nSrcWide;
		for ( int x = 0; x < nSrcWide; x++ )
		{
			pTemp[ y * nSrcWide + x ].r = (unsigned char)( pIn1[ x ].r * flFrac + pIn0->r * flInv );
			pTemp[ y * nSrcWide + x ].g = (unsigned char)( pIn1[ x ].g * flFrac + pIn0->g * flInv );
			pTemp[ y * nSrcWide + x ].b = (unsigned char)( pIn0->b * flInv + pIn1[ x ].b * flFrac );
			pTemp[ y * nSrcWide + x ].a = (unsigned char)( pIn1[ x ].a * flFrac + pIn0->a * flInv );
			pIn0++;
		}
	}

	// past the last source row: copy the nearest row
	for ( ; y < nDestTall; y++ )
	{
		int nSrc = (int)( ( (float)y / (float)nDestTall ) * nSrcTall );
		RGBA *pIn = &pSrc[ nSrc * nSrcWide ];
		for ( int x = 0; x < nSrcWide; x++ )
		{
			pTemp[ y * nSrcWide + x ].r = pIn->r;
			pTemp[ y * nSrcWide + x ].g = pIn->g;
			pTemp[ y * nSrcWide + x ].b = pIn->b;
			pTemp[ y * nSrcWide + x ].a = pIn->a;
			pIn++;
		}
	}
}

#ifdef _MSC_VER
__declspec(noinline)
#endif
static void ShrinkColumns( int nDestWide, int nSrcWide, int nDestTall, int nSrcTall, RGBA *pTemp, RGBA *pDest )
{
	int nRatio = nSrcWide / nDestWide;
	for ( int x = 0; x < nDestWide; x++ )
	{
		for ( int y = 0; y < nDestTall; y++ )
		{
			int nSrcX = (int)( ( (float)x / (float)nDestWide ) * nSrcWide );
			int r = 0, g = 0, b = 0, a = 0;
			for ( int i = 0; i < nRatio; i++ )
			{
				r += pTemp[ y * nSrcWide + nSrcX + i ].r;
				g += pTemp[ y * nSrcWide + nSrcX + i ].g;
				b += pTemp[ y * nSrcWide + nSrcX + i ].b;
				a += pTemp[ y * nSrcWide + nSrcX + i ].a;
			}
			pDest[ y * nDestWide + x ].r = r / nRatio;
			pDest[ y * nDestWide + x ].g = g / nRatio;
			pDest[ y * nDestWide + x ].b = b / nRatio;
			pDest[ y * nDestWide + x ].a = a / nRatio;
		}
	}
}

#ifdef _MSC_VER
__declspec(noinline)
#endif
static void GrowColumns( int nDestWide, int nSrcWide, int nDestTall, int nSrcTall, RGBA *pTemp, RGBA *pDest )
{
	// the last column has no right neighbour
	for ( int y = 0; y < nDestTall; y++ )
	{
		pDest[ y * nDestWide + nDestWide - 1 ].r = pTemp[ y * nSrcWide + nSrcWide - 1 ].r;
		pDest[ y * nDestWide + nDestWide - 1 ].g = pTemp[ y * nSrcWide + nSrcWide - 1 ].g;
		pDest[ y * nDestWide + nDestWide - 1 ].b = pTemp[ y * nSrcWide + nSrcWide - 1 ].b;
		pDest[ y * nDestWide + nDestWide - 1 ].a = pTemp[ y * nSrcWide + nSrcWide - 1 ].a;
	}

	for ( int x = nDestWide - 2; x >= 0; x-- )
	{
		float flSrc = ( (float)x / (float)nDestWide ) * nSrcWide;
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

unsigned char *ResizeImageRGBA( int nDestWide, int nDestTall, int nSrcWide, int nSrcTall, unsigned char *pSrcBytes )
{
	RGBA *pSrc = (RGBA *)pSrcBytes;
	RGBA *pDest = new RGBA[ nDestWide * nDestTall ];
	RGBA *pTemp = new RGBA[ nSrcWide * nDestTall ];

	// rows: nSrcWide x nSrcTall -> nSrcWide x nDestTall
	if ( nDestTall == nSrcTall )
	{
		memcpy( pTemp, pSrc, nSrcWide * nSrcTall * sizeof( RGBA ) );
	}
	else if ( nDestTall < nSrcTall )
	{
		ShrinkRows( nDestWide, nSrcWide, nDestTall, nSrcTall, pSrc, pTemp );
	}
	else
	{
		GrowRows( nDestWide, nSrcWide, nDestTall, nSrcTall, pSrc, pTemp );
	}

	// columns: nSrcWide x nDestTall -> nDestWide x nDestTall
	if ( nDestWide == nSrcWide )
	{
		memcpy( pDest, pTemp, nSrcWide * nDestTall * sizeof( RGBA ) );
	}
	else if ( nDestWide < nSrcWide )
	{
		ShrinkColumns( nDestWide, nSrcWide, nDestTall, nSrcTall, pTemp, pDest );
	}
	else
	{
		GrowColumns( nDestWide, nSrcWide, nDestTall, nSrcTall, pTemp, pDest );
	}

	delete [] pTemp;
	return (unsigned char *)pDest;
}
