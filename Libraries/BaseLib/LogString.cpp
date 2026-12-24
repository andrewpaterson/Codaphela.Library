#include <stdio.h>
#include "Chars.h"
#include "FileUtil.h"
#include "StringHelper.h"
#include "FloatPrinter.h"
#include "LogString.h"


thread_local char gaszLogToStringScratchPad[LOG_TO_STRING_SCRATCH_PAD_SIZE][LOG_TO_STRING_MAX_LENGTH];
thread_local size giLogToStringCount = 0;


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size IncrementLogToStringCount(void)
{
	size	uiCount;

	uiCount = giLogToStringCount;
	giLogToStringCount++;
	if (giLogToStringCount >= LOG_TO_STRING_SCRATCH_PAD_SIZE)
	{
		giLogToStringCount = 0;
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* CharToString(uint8 c)
{
	size	uiCount;

	uiCount = IncrementLogToStringCount();
	return CharToString(gaszLogToStringScratchPad[uiCount], LOG_TO_STRING_MAX_LENGTH, c);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* CharToString(char c)
{
	size	uiCount;

	uiCount = IncrementLogToStringCount();
	return CharToString(gaszLogToStringScratchPad[uiCount], LOG_TO_STRING_MAX_LENGTH, c);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* CharToString(char16 c)
{
	size	uiCount;

	uiCount = IncrementLogToStringCount();
	return CharToString(gaszLogToStringScratchPad[uiCount], LOG_TO_STRING_MAX_LENGTH, c);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* BoolToString(bool b)
{
	size	uiCount;

	uiCount = IncrementLogToStringCount();
	return BoolToString(gaszLogToStringScratchPad[uiCount], LOG_TO_STRING_MAX_LENGTH, b);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* ByteToString(int8 i, uint16 uiBase)
{
	size	uiCount;

	uiCount = IncrementLogToStringCount();
	ByteToString(gaszLogToStringScratchPad[uiCount], LOG_TO_STRING_MAX_LENGTH, i, uiBase);
	return gaszLogToStringScratchPad[uiCount];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* ByteToString(uint8 ui, uint16 uiBase)
{
	size	uiCount;

	uiCount = IncrementLogToStringCount();
	ByteToString(gaszLogToStringScratchPad[uiCount], LOG_TO_STRING_MAX_LENGTH, ui, uiBase);
	return gaszLogToStringScratchPad[uiCount];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* ShortToString(int16 i, uint16 uiBase)
{
	size	uiCount;

	uiCount = IncrementLogToStringCount();
	ShortToString(gaszLogToStringScratchPad[uiCount], LOG_TO_STRING_MAX_LENGTH, i, uiBase);
	return gaszLogToStringScratchPad[uiCount];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* ShortToString(uint16 ui, uint16 uiBase)
{
	size	uiCount;

	uiCount = IncrementLogToStringCount();
	ShortToString(gaszLogToStringScratchPad[uiCount], LOG_TO_STRING_MAX_LENGTH, ui, uiBase);
	return gaszLogToStringScratchPad[uiCount];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* IntToString(int32 i, uint16 uiBase)
{
	size	uiCount;

	uiCount = IncrementLogToStringCount();
	IntToString(gaszLogToStringScratchPad[uiCount], LOG_TO_STRING_MAX_LENGTH, i, uiBase);
	return gaszLogToStringScratchPad[uiCount];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* IntToString(uint32 ui, uint16 uiBase)
{
	size	uiCount;

	uiCount = IncrementLogToStringCount();
	IntToString(gaszLogToStringScratchPad[uiCount], LOG_TO_STRING_MAX_LENGTH, ui, uiBase);
	return gaszLogToStringScratchPad[uiCount];
}


#ifdef __W65C816__
//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* IntToString(int16 i, uint16 iBase)
{
	return IntToString((int32)i, iBase);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* IntToString(uint16 ui, uint16 iBase)
{
	return IntToString((uint32)ui, iBase);
}
#endif // __W65C816__


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* LongToString(int64 lli, uint16 uiBase)
{
	size	uiCount;

	uiCount = IncrementLogToStringCount();
	LongToString(gaszLogToStringScratchPad[uiCount], LOG_TO_STRING_MAX_LENGTH, lli, uiBase);
	return gaszLogToStringScratchPad[uiCount];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* LongToString(uint64 ulli, uint16 uiBase)
{
	size	uiCount;

	uiCount = IncrementLogToStringCount();
	LongToString(gaszLogToStringScratchPad[uiCount], LOG_TO_STRING_MAX_LENGTH, ulli, uiBase);
	return gaszLogToStringScratchPad[uiCount];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* FloatToString(float f, uint16 uiDecimals)
{
	size	uiCount;

	uiCount = IncrementLogToStringCount();
	return FloatToString(gaszLogToStringScratchPad[uiCount], LOG_TO_STRING_MAX_LENGTH, f, uiDecimals);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* DoubleToString(double d, uint16 uiDecimals)
{
	size	uiCount;

	uiCount = IncrementLogToStringCount();
	return DoubleToString(gaszLogToStringScratchPad[uiCount], LOG_TO_STRING_MAX_LENGTH, d, uiDecimals);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* IntToFlags(uint32 uiInt)
{
	char*	sz;
	size	uiCount;

	uiCount = IncrementLogToStringCount();
	sz = gaszLogToStringScratchPad[uiCount];
	return FlagsToString(sz, LOG_TO_STRING_MAX_LENGTH, uiInt);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* ShortToFlags(uint16 uiShort)
{
	char*	sz;
	size	uiCount;

	uiCount = IncrementLogToStringCount();
	sz = gaszLogToStringScratchPad[uiCount];
	return FlagsToString(sz, LOG_TO_STRING_MAX_LENGTH, uiShort);
}


//////////////////////////////////////////////////////////////////////////
//
// NO_INLINE: only messages call it, and a copy would link this file to a
// program with its own (the HCP65's kernal).
//
//////////////////////////////////////////////////////////////////////////
NO_INLINE char* SizeToString(size i, uint16 uiBase)
{
	if (sizeof(size) == sizeof(uint16))
	{
		return ShortToString((uint16)i, uiBase);
	}
	else if (sizeof(size) == sizeof(uint32))
	{
		return IntToString((uint32)i, uiBase);
	}
	else if (sizeof(size) == sizeof(uint64))
	{
		return LongToString((uint64)i, uiBase);
	}
	else
	{
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* SIntToString(int i, uint16 uiBase)
{
	if (sizeof(size) == sizeof(int16))
	{
		return ShortToString((int16)i, uiBase);
	}
	else if (sizeof(size) == sizeof(int32))
	{
		return IntToString((int32)i, uiBase);
	}
	else if (sizeof(size) == sizeof(int64))
	{
		return LongToString((int64)i, uiBase);
	}
	else
	{
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* SIntToString(uint i, uint16 uiBase)
{
	if (sizeof(size) == sizeof(uint16))
	{
		return ShortToString((uint16)i, uiBase);
	}
	else if (sizeof(size) == sizeof(uint32))
	{
		return IntToString((uint32)i, uiBase);
	}
	else if (sizeof(size) == sizeof(uint64))
	{
		return LongToString((uint64)i, uiBase);
	}
	else
	{
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* PointerToString(void* pv)
{
	size	uiCount;
	CChars	sz;

	uiCount = IncrementLogToStringCount();
	sz.Init();
	sz.AppendHexHiLo(&pv, sizeof(void*));  //All of it: a size can be narrower than a pointer (the W65C816, a 16 bit size host build).
	StrCpySafe(gaszLogToStringScratchPad[uiCount], sz.Text(), LOG_TO_STRING_MAX_LENGTH);
	sz.Kill();
	return gaszLogToStringScratchPad[uiCount];
}


//////////////////////////////////////////////////////////////////////////
//
// NO_INLINE: only messages call it, and a copy would link this file to a
// program with its own (the HCP65's kernal).
//
//////////////////////////////////////////////////////////////////////////
NO_INLINE char* MethodToString(const char* szFile, size iLine, const char* szFunction)
{
	size		uiCount;
	char*		sz;
	CChars		szOutput;
	CFileUtil	cFileUtil;

	uiCount = IncrementLogToStringCount();
	sz = gaszLogToStringScratchPad[uiCount];

	szOutput.Init();
	szOutput.Append(szFile);
	cFileUtil.RemovePath(&szOutput);
	szOutput.Insert(0, '(');
	szOutput.Append(':');
	szOutput.Append(iLine);
	szOutput.Append(") ");
	szOutput.Append(szFunction);

	StrCpySafe(sz, szOutput.Text(), LOG_TO_STRING_MAX_LENGTH);
	szOutput.Kill();

	return sz;
}


//////////////////////////////////////////////////////////////////////////
//
// NO_INLINE: only messages call it, and a copy would link this file to a
// program with its own (the HCP65's kernal).
//
//////////////////////////////////////////////////////////////////////////
NO_INLINE char* StringToString(const char* szSource)
{
	size	uiCount;
	char*	sz;
	if (szSource != NULL)
	{

		uiCount = IncrementLogToStringCount();
		sz = gaszLogToStringScratchPad[uiCount];
		StrCpySafe(sz, szSource, LOG_TO_STRING_MAX_LENGTH);
		return sz;
	}
	else
	{
		return gszEmptyString;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* StringToString(const char* szStart, const char* szLastCharInclusive)
{
	size	uiCount;
	char*	sz;

	if (szStart != NULL)
	{
		if (szLastCharInclusive == NULL)
		{
			return szStart;
		}
		else
		{
			uiCount = IncrementLogToStringCount();
			sz = gaszLogToStringScratchPad[uiCount];
			//Should be StrCpySafe but a Safe version hasn't been written yet.
			StrCpy(sz, szStart, szLastCharInclusive);
		}
		return sz;
	}
	else
	{
		return gszEmptyString;
	}
}

