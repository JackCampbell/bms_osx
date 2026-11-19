//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Arabic text support for close captions: contextual letter shaping (presentation
//			forms, lam-alef ligatures) and right-to-left reordering of words.
//
//			Retail's TU follows beamdraw.cpp in client.so (its own code is the three exported
//			functions below; CHudCloseCaption calls them).
//
//=============================================================================//

#include "cbase.h"
#include "utlvector.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

enum ArabicJoining_t
{
	ARABIC_JOIN_NONE = 0,
	ARABIC_JOIN_RIGHT,		// joins the previous letter only
	ARABIC_JOIN_DUAL,
};

struct ArabicLetter_t
{
	wchar_t	letter;
	wchar_t	isolated;
	wchar_t	final;
	wchar_t	initial;
	wchar_t	medial;
	int		joining;
};

struct ArabicLigature_t
{
	wchar_t	alef;
	wchar_t	isolated;
	wchar_t	final;
};

// lam + alef
static const ArabicLigature_t s_LamAlef[] =
{
	{ 0x0622, 0xFEF5, 0xFEF6 },
	{ 0x0623, 0xFEF7, 0xFEF8 },
	{ 0x0625, 0xFEF9, 0xFEFA },
	{ 0x0627, 0xFEFB, 0xFEFC },
};

static const ArabicLetter_t s_ArabicLetters[] =
{
	{ 0x0621, 0xFE80, 0, 0, 0, ARABIC_JOIN_NONE },
	{ 0x0622, 0xFE81, 0xFE82, 0, 0, ARABIC_JOIN_RIGHT },
	{ 0x0623, 0xFE83, 0xFE84, 0, 0, ARABIC_JOIN_RIGHT },
	{ 0x0624, 0xFE85, 0xFE86, 0, 0, ARABIC_JOIN_RIGHT },
	{ 0x0625, 0xFE87, 0xFE88, 0, 0, ARABIC_JOIN_RIGHT },
	{ 0x0626, 0xFE89, 0xFE8A, 0xFE8B, 0xFE8C, ARABIC_JOIN_DUAL },
	{ 0x0627, 0xFE8D, 0xFE8E, 0, 0, ARABIC_JOIN_RIGHT },
	{ 0x0628, 0xFE8F, 0xFE90, 0xFE91, 0xFE92, ARABIC_JOIN_DUAL },
	{ 0x0629, 0xFE93, 0xFE94, 0, 0, ARABIC_JOIN_RIGHT },
	{ 0x062A, 0xFE95, 0xFE96, 0xFE97, 0xFE98, ARABIC_JOIN_DUAL },
	{ 0x062B, 0xFE99, 0xFE9A, 0xFE9B, 0xFE9C, ARABIC_JOIN_DUAL },
	{ 0x062C, 0xFE9D, 0xFE9E, 0xFE9F, 0xFEA0, ARABIC_JOIN_DUAL },
	{ 0x062D, 0xFEA1, 0xFEA2, 0xFEA3, 0xFEA4, ARABIC_JOIN_DUAL },
	{ 0x062E, 0xFEA5, 0xFEA6, 0xFEA7, 0xFEA8, ARABIC_JOIN_DUAL },
	{ 0x062F, 0xFEA9, 0xFEAA, 0, 0, ARABIC_JOIN_RIGHT },
	{ 0x0630, 0xFEAB, 0xFEAC, 0, 0, ARABIC_JOIN_RIGHT },
	{ 0x0631, 0xFEAD, 0xFEAE, 0, 0, ARABIC_JOIN_RIGHT },
	{ 0x0632, 0xFEAF, 0xFEB0, 0, 0, ARABIC_JOIN_RIGHT },
	{ 0x0633, 0xFEB1, 0xFEB2, 0xFEB3, 0xFEB4, ARABIC_JOIN_DUAL },
	{ 0x0634, 0xFEB5, 0xFEB6, 0xFEB7, 0xFEB8, ARABIC_JOIN_DUAL },
	{ 0x0635, 0xFEB9, 0xFEBA, 0xFEBB, 0xFEBC, ARABIC_JOIN_DUAL },
	{ 0x0636, 0xFEBD, 0xFEBE, 0xFEBF, 0xFEC0, ARABIC_JOIN_DUAL },
	{ 0x0637, 0xFEC1, 0xFEC2, 0xFEC3, 0xFEC4, ARABIC_JOIN_DUAL },
	{ 0x0638, 0xFEC5, 0xFEC6, 0xFEC7, 0xFEC8, ARABIC_JOIN_DUAL },
	{ 0x0639, 0xFEC9, 0xFECA, 0xFECB, 0xFECC, ARABIC_JOIN_DUAL },
	{ 0x063A, 0xFECD, 0xFECE, 0xFECF, 0xFED0, ARABIC_JOIN_DUAL },
	{ 0x0640, 0x0640, 0x0640, 0x0640, 0x0640, ARABIC_JOIN_DUAL },
	{ 0x0641, 0xFED1, 0xFED2, 0xFED3, 0xFED4, ARABIC_JOIN_DUAL },
	{ 0x0642, 0xFED5, 0xFED6, 0xFED7, 0xFED8, ARABIC_JOIN_DUAL },
	{ 0x0643, 0xFED9, 0xFEDA, 0xFEDB, 0xFEDC, ARABIC_JOIN_DUAL },
	{ 0x0644, 0xFEDD, 0xFEDE, 0xFEDF, 0xFEE0, ARABIC_JOIN_DUAL },
	{ 0x0645, 0xFEE1, 0xFEE2, 0xFEE3, 0xFEE4, ARABIC_JOIN_DUAL },
	{ 0x0646, 0xFEE5, 0xFEE6, 0xFEE7, 0xFEE8, ARABIC_JOIN_DUAL },
	{ 0x0647, 0xFEE9, 0xFEEA, 0xFEEB, 0xFEEC, ARABIC_JOIN_DUAL },
	{ 0x0648, 0xFEED, 0xFEEE, 0, 0, ARABIC_JOIN_RIGHT },
	{ 0x0649, 0xFEEF, 0xFEF0, 0, 0, ARABIC_JOIN_RIGHT },
	{ 0x064A, 0xFEF1, 0xFEF2, 0xFEF3, 0xFEF4, ARABIC_JOIN_DUAL },
};

static inline bool IsArabicLetter( wchar_t c )
{
	return ( c >= 0x0621 && c <= 0x064A ) || ( c >= 0xFB50 && c <= 0xFDFF ) || ( c >= 0xFE70 && c <= 0xFEFF );
}

// Tashkeel (vowel marks) and the superscript alef: drawn over the previous letter.
static inline bool IsArabicDiacritic( wchar_t c )
{
	return ( c >= 0x064B && c <= 0x065F ) || c == 0x0670;
}

static inline bool IsArabicPunctuation( wchar_t c )
{
	return c == 0x060C || c == 0x061B || c == 0x061F;
}

static inline bool IsSentencePunctuation( wchar_t c )
{
	return IsArabicPunctuation( c ) || c == L'?' || c == L'!' || c == L',' || c == L'.';
}

static inline const ArabicLetter_t *FindArabicLetter( wchar_t c )
{
	if ( c < 0x0621 || c > 0x064A )
		return NULL;

	for ( int i = 0; i < ARRAYSIZE( s_ArabicLetters ); i++ )
	{
		if ( s_ArabicLetters[i].letter == c )
			return &s_ArabicLetters[i];
	}
	return NULL;
}

bool ContainsArabic( const wchar_t *pText )
{
	for ( ;; pText++ )
	{
		wchar_t c = *pText;
		if ( !c )
			return false;
		if ( ( c >= 0x0621 && c <= 0x065F ) || ( c >= 0xFB50 && c <= 0xFDFF ) || ( c >= 0xFE70 && c <= 0xFEFF ) || c == 0x0670 )
			return true;
		if ( c == 0x060C || ( c == 0x061B || c == 0x061F ) )
			return true;
	}
	return false;
}

void ShapeArabic( const wchar_t *pText, CUtlVector< wchar_t > &out )
{
	out.RemoveAll();

	if ( !pText )
	{
		out.AddToTail( 0 );
		return;
	}

	out.EnsureCapacity( wcslen( pText ) + 1 );

	bool bInWord = false;
	bool bPrevJoins = false;
	int i = 0;
	while ( pText[i] )
	{
		wchar_t c = pText[i];

		if ( bInWord && IsArabicDiacritic( c ) )
		{
			out.AddToTail( c );
			i++;
			continue;
		}

		const ArabicLetter_t *pLetter = FindArabicLetter( c );
		if ( !pLetter )
		{
			out.AddToTail( c );
			bInWord = false;
			bPrevJoins = false;
			i++;
			continue;
		}

		i++;

		int iNext = i;
		while ( pText[iNext] && IsArabicDiacritic( pText[iNext] ) )
		{
			iNext++;
		}

		const ArabicLetter_t *pNext = FindArabicLetter( pText[iNext] );

		wchar_t ligature = 0;
		if ( pNext && pLetter->letter == 0x0644 )
		{
			int iLigature;
			for ( iLigature = 0; iLigature < ARRAYSIZE( s_LamAlef ); iLigature++ )
			{
				if ( s_LamAlef[iLigature].alef == pNext->letter )
					break;
			}

			if ( iLigature < ARRAYSIZE( s_LamAlef ) )
			{
				ligature = bPrevJoins ? s_LamAlef[iLigature].final : s_LamAlef[iLigature].isolated;
				if ( ligature )
				{
					out.AddToTail( ligature );
					for ( ; i < iNext; i++ )
					{
						out.AddToTail( pText[i] );
					}
					i = iNext + 1;
					bInWord = true;
					bPrevJoins = false;
					continue;
				}
			}
		}

		bool bNextJoins = pNext && pNext->joining != ARABIC_JOIN_NONE;

		wchar_t form = pLetter->isolated;
		if ( pLetter->joining == ARABIC_JOIN_RIGHT )
		{
			if ( bPrevJoins )
				form = pLetter->final;
		}
		else if ( pLetter->joining == ARABIC_JOIN_DUAL )
		{
			if ( bNextJoins )
				form = bPrevJoins ? pLetter->medial : pLetter->initial;
			else if ( bPrevJoins )
				form = pLetter->final;
		}

		if ( !form )
			form = pLetter->letter;

		out.AddToTail( form );
		bInWord = true;
		bPrevJoins = pLetter->joining == ARABIC_JOIN_DUAL && bNextJoins;
	}

	out.AddToTail( 0 );
}

// Reverses the order of the Arabic words and punctuation of a shaped line; leading punctuation
// moves to the end.
void ReorderArabic( const wchar_t *pText, CUtlVector< wchar_t > &out )
{
	out.RemoveAll();

	int nLength = wcslen( pText );

	CUtlVector< wchar_t > rotated;
	int iFirst = 0;
	while ( iFirst < nLength && IsSentencePunctuation( pText[iFirst] ) )
	{
		iFirst++;
	}

	if ( iFirst > 0 && iFirst < nLength )
	{
		rotated.EnsureCapacity( nLength + 1 );
		for ( int j = iFirst; j < nLength; j++ )
		{
			rotated.AddToTail( pText[j] );
		}
		for ( int j = 0; j < iFirst; j++ )
		{
			rotated.AddToTail( pText[j] );
		}
		rotated.AddToTail( 0 );
		pText = rotated.Base();
	}

	CUtlVector< int > runStart;
	CUtlVector< int > runLength;
	int i = 0;
	while ( i < nLength )
	{
		wchar_t c = pText[i];
		int iEnd;
		if ( IsArabicLetter( c ) )
		{
			runStart.AddToTail( i );
			iEnd = i + 1;
			while ( iEnd < nLength && IsArabicDiacritic( pText[iEnd] ) )
			{
				iEnd++;
			}
			runLength.AddToTail( iEnd - i );
		}
		else if ( c == L' ' || c == L'\t' )
		{
			runStart.AddToTail( i );
			runLength.AddToTail( 1 );
			iEnd = i + 1;
		}
		else if ( IsSentencePunctuation( c ) )
		{
			runStart.AddToTail( i );
			runLength.AddToTail( 1 );
			iEnd = i + 1;
		}
		else
		{
			i++;
			continue;
		}
		i = iEnd;
	}

	out.EnsureCapacity( nLength + 1 );

	int nRuns = runStart.Count();
	int iRun = 0;
	int iReverse = nRuns - 1;
	for ( int iPos = 0; iPos < nLength; )
	{
		if ( iRun < nRuns && runStart[iRun] == iPos )
		{
			int iStart = runStart[iReverse];
			for ( int j = iStart; j < iStart + runLength[iReverse]; j++ )
			{
				out.AddToTail( pText[j] );
			}
			iPos += runLength[iRun];
			iReverse--;
			iRun++;
		}
		else
		{
			out.AddToTail( pText[iPos] );
			iPos++;
		}
	}

	out.AddToTail( 0 );
}
