/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela CppCompilerLib

Codaphela CppCompilerLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela CppCompilerLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela CppCompilerLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <math.h>
#include <string.h>
#include "CppTokeniser.h"
#include "CPPUnit.h"
#include "CPPBuiltins.h"
#include "CPPCompileOptions.h"


#define CPP65_BCD_ONLY	"__builtin_bcd_add and __builtin_bcd_subtract are the W65C816's decimal mode: use BaseLib's BCDAdd and BCDSubtract"


//The builtins the compiler does: the type checker and the IR front end both look them up here.
static const SCPPBuiltin gasCPP65Builtins[] =
{
	{ "unreachable",	CPPB_Unreachable,	0, CPPBO_None,				NULL },
	{ "trap",			CPPB_Unreachable,	0, CPPBO_None,				NULL },
	{ "ia32_pause",		CPPB_Pause,		0, CPPBO_None,				NULL },
	{ "expect",			CPPB_Expect,		2, CPPBO_None,				NULL },
	{ "memcpy",			CPPB_Memcpy,		3, CPPBO_None,				NULL },
	{ "alloca",			CPPB_Alloca,		1, CPPBO_None,				NULL },
	{ "bcd_add",		CPPB_BCDAdd,		4, CPPBO_None,				CPP65_BCD_ONLY },
	{ "bcd_subtract",	CPPB_BCDSubtract,	4, CPPBO_None,				CPP65_BCD_ONLY },
	{ "ctz",			CPPB_Ctz,			1, CPPBO_UnsignedInt,			NULL },
	{ "ctzl",			CPPB_Ctz,			1, CPPBO_UnsignedLong,		NULL },
	{ "ctzll",			CPPB_Ctz,			1, CPPBO_UnsignedLongLong,	NULL },
	{ "clz",			CPPB_Clz,			1, CPPBO_UnsignedInt,			NULL },
	{ "clzl",			CPPB_Clz,			1, CPPBO_UnsignedLong,		NULL },
	{ "clzll",			CPPB_Clz,			1, CPPBO_UnsignedLongLong,	NULL },
	{ "popcount",		CPPB_Popcount,	1, CPPBO_UnsignedInt,			NULL },
	{ "popcountl",		CPPB_Popcount,	1, CPPBO_UnsignedLong,		NULL },
	{ "popcountll",		CPPB_Popcount,	1, CPPBO_UnsignedLongLong,	NULL },
	{ NULL,				CPPB_Unreachable,	0, CPPBO_None,				NULL },
};


//////////////////////////////////////////////////////////////////////////
//
// GCC's floating point constant builtins (math.h's HUGE_VAL, INFINITY and NAN):
// __builtin_huge_val, __builtin_inf, __builtin_nan("") and __builtin_nans("")
// are double, and their f forms float.  NaNs are positive, quiet but for
// nans's (numeric_limits' signaling_NaN); a payload string is ignored.
//
//////////////////////////////////////////////////////////////////////////
static bool IsBuiltinNamed(const char* szName, int iLength, const char* szBuiltin)
{
	return ((size)iLength == strlen(szBuiltin)) && (memcmp(szName, szBuiltin, iLength) == 0);
}


enum EFloatBuiltinKind
{
	FBK_None,
	FBK_Infinity,
	FBK_QuietNaN,
	FBK_SignallingNaN,
};


//////////////////////////////////////////////////////////////////////////
//
// Which of the floating point constant builtins a name without "__builtin_"
// and without its float form's f is.
//
//////////////////////////////////////////////////////////////////////////
static EFloatBuiltinKind FloatBuiltinKind(const char* szName, int iLength)
{
	if (IsBuiltinNamed(szName, iLength, "huge_val") || IsBuiltinNamed(szName, iLength, "inf"))
	{
		return FBK_Infinity;
	}
	if (IsBuiltinNamed(szName, iLength, "nan"))
	{
		return FBK_QuietNaN;
	}
	if (IsBuiltinNamed(szName, iLength, "nans"))
	{
		return FBK_SignallingNaN;
	}
	return FBK_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPBuiltins::Init(CCPPUnit* pcUnit)
{
	mpcUnit = pcUnit;
	mpcTokeniser = pcUnit->GetTokeniser();
	mpcTypes = pcUnit->GetTypes();
	mpcFolder = pcUnit->GetFolder();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPBuiltins::Kill(void)
{
	mpcFolder = NULL;
	mpcTypes = NULL;
	mpcTokeniser = NULL;
	mpcUnit = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A name reserved for the compiler (__debugbreak): the host compiler's
// intrinsics, which no header declares.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBuiltins::IsIntrinsic(int64 lliName)
{
	char*	szName;
	int		iLength;

	if (lliName < 0)
	{
		return false;
	}
	szName = mpcTokeniser->GetIdentifier(lliName, &iLength);
	return szName && (iLength > 2) && (szName[0] == '_') && (szName[1] == '_');
}


//////////////////////////////////////////////////////////////////////////
//
// True for the names of GCC's builtin functions, which are not declared.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBuiltins::IsBuiltin(int64 lliName)
{
	char*	szName;
	int		iLength;

	if (lliName < 0)
	{
		return false;
	}
	szName = mpcTokeniser->GetIdentifier(lliName, &iLength);
	return szName && (iLength > CPP65_BUILTIN_PREFIX_LENGTH) && (memcmp(szName, CPP65_BUILTIN_PREFIX, CPP65_BUILTIN_PREFIX_LENGTH) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The builtin lliName names (__builtin_ and an entry of gasCPP65Builtins),
// NULL for one the compiler doesn't do (or a name that isn't a builtin's).
//
//////////////////////////////////////////////////////////////////////////
const SCPPBuiltin* CCPPBuiltins::FindBuiltin(int64 lliName)
{
	char*	szName;
	int		iLength;
	size	i;

	if (!IsBuiltin(lliName))
	{
		return NULL;
	}
	szName = BuiltinName(lliName, &iLength);
	for (i = 0; gasCPP65Builtins[i].szName; i++)
	{
		if ((StrLen(gasCPP65Builtins[i].szName) == (size)iLength) && (memcmp(gasCPP65Builtins[i].szName, szName, iLength) == 0))
		{
			return &gasCPP65Builtins[i];
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The type ctz, clz or popcount counts the bits of (NULL for the others).
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPBuiltins::BuiltinOperandType(const SCPPBuiltin* psBuiltin)
{
	switch (psBuiltin->eOperand)
	{
	case CPPBO_UnsignedInt:		return &mpcTypes->msUnsignedInt;
	case CPPBO_UnsignedLong:		return mpcTypes->Long(false);
	case CPPBO_UnsignedLongLong:	return &mpcTypes->msUnsignedLongLong;
	default:						return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A builtin's name without "__builtin_" (IsBuiltin) and its length.
//
//////////////////////////////////////////////////////////////////////////
char* CCPPBuiltins::BuiltinName(int64 lliName, int* piLength)
{
	char*	szName;

	szName = mpcTokeniser->GetIdentifier(lliName, piLength);
	*piLength -= CPP65_BUILTIN_PREFIX_LENGTH;
	return szName + CPP65_BUILTIN_PREFIX_LENGTH;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a call to lliName is memcpy (or __builtin_memcpy) with a constant count
// of 1 to CPP65_INLINE_MEMCPY bytes (CPP65_INLINE_MEMCPY_SIZE preferring size), which InlineMemcpy copies in
// place.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBuiltins::IsInlineMemcpy(int64 lliName, CArraySyntax* papcArguments)
{
	int64	lliBytes;

	if (((lliName != mpcTokeniser->mlliMemcpy) && (lliName != mpcTokeniser->mlliBuiltinMemcpy)) || (papcArguments->NumElements() != 3))
	{
		return false;
	}
	return mpcFolder->Constant(papcArguments->GetPtr(2), &lliBytes) && (lliBytes > 0) && (lliBytes <= (mpcUnit->GetOptions()->PrefersSize() ? CPP65_INLINE_MEMCPY_SIZE : CPP65_INLINE_MEMCPY));
}


//////////////////////////////////////////////////////////////////////////
//
// The value of a call of GCC's floating point constant builtins (math.h's
// HUGE_VAL, INFINITY and NAN) named lliName, with uiArguments: __builtin_
// huge_val and __builtin_inf are infinity, __builtin_nan("") a quiet
// positive NaN and __builtin_nans("") a signalling one (the payload string
// ignored), double, and *pbFloat for their f forms, float.  The NaNs are
// made from their bits: the signalling one has the quiet bit clear and the
// next set, as GCC's (CCPPConstantFolder::FloatBits keeps it signalling as
// a float), and the quiet one is positive (MSVC's NAN, INFINITY * 0, is
// x86's negative default NaN).  False for any other call.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBuiltins::FloatBuiltinValue(int64 lliName, size uiArguments, double* pdValue, bool* pbFloat)
{
	char*				szName;
	int					iLength;
	EFloatBuiltinKind	eKind;
	uint64				ulliBits;

	if (!IsBuiltin(lliName))
	{
		return false;
	}
	szName = BuiltinName(lliName, &iLength);
	//The double form first: __builtin_inf ends in an f of its own.
	*pbFloat = false;
	eKind = FloatBuiltinKind(szName, iLength);
	if ((eKind == FBK_None) && (iLength > 0) && (szName[iLength - 1] == 'f'))
	{
		*pbFloat = true;
		eKind = FloatBuiltinKind(szName, iLength - 1);
	}
	if ((eKind == FBK_None) || (uiArguments != ((eKind == FBK_Infinity) ? 0 : 1)))
	{
		return false;
	}
	if ((eKind == FBK_SignallingNaN) || (eKind == FBK_QuietNaN))
	{
		ulliBits = (eKind == FBK_SignallingNaN) ? 0x7FF4000000000000ULL : 0x7FF8000000000000ULL;
		memcpy(pdValue, &ulliBits, sizeof(double));
	}
	else
	{
		*pdValue = (double)INFINITY;
	}
	return true;
}

