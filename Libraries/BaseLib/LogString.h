/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BaseLib

Codaphela BaseLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BaseLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BaseLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#ifndef __LOG_TO_STRING_H__
#define __LOG_TO_STRING_H__
#include "PrimitiveTypes.h"


#define __METHOD__ MethodToString(__FILE__, __LINE__, __ENGINE_PRETTY_FUNCTION__)
//Each thread has its own scratch pad (16KB).  A W65C816 program's threads have theirs in its bank 0, beside their stacks
//(HCP65's Kernal/ThreadsPlan.txt T6), where 16KB each leaves room for two: there it is 2KB.
#if defined(__LIBC65__) && defined(__HCP65_THREADS__)
#define LOG_TO_STRING_SCRATCH_PAD_SIZE	8
#define LOG_TO_STRING_MAX_LENGTH		256
#else
#define LOG_TO_STRING_SCRATCH_PAD_SIZE	32
#define LOG_TO_STRING_MAX_LENGTH		512
#endif


size IncrementLogToStringCount(void);

char* CharToString(char c);
char* CharToString(uint8 c);
char* CharToString(char16 c);
char* ByteToString(int8 i, uint16 iBase = 10);
char* ByteToString(uint8 i, uint16 iBase = 10);
char* ShortToString(int16 i, uint16 iBase = 10);
char* ShortToString(uint16 i, uint16 iBase = 10);
char* IntToString(int32 i, uint16 iBase = 10);
char* IntToString(uint32 i, uint16 iBase = 10);
#ifdef __W65C816__
//An int is 16 bits on the W65C816: ints match these exactly (the 32 bit ones would all need a conversion, so none
//would be chosen).
char* IntToString(int16 i, uint16 iBase = 10);
char* IntToString(uint16 i, uint16 iBase = 10);
#endif // __W65C816__
char* LongToString(int64 lli, uint16 iBase = 10);
char* LongToString(uint64 ulli, uint16 iBase = 10);
char* FloatToString(float f, uint16 iDecimals = -1);
char* DoubleToString(double d, uint16 iDecimals = -1);
char* SizeToString(size i, uint16 iBase = 10);
char* SIntToString(int i, uint16 iBase = 10);
char* SIntToString(uint i, uint16 iBase = 10);
char* PointerToString(void* pv);
char* MethodToString(const char* szFile, size iLine, const char* szFunction);
char* IntToFlags(uint32 iInt);
char* ShortToFlags(uint16 siShort);
char* StringToString(const char* sz);
const char* StringToString(const char* szStart, const char* szLastCharInclusive);
char* BoolToString(bool b);

//Each thread has its own scratch pad so one thread can't overwrite another thread's strings.
extern thread_local char	gaszLogToStringScratchPad[LOG_TO_STRING_SCRATCH_PAD_SIZE][LOG_TO_STRING_MAX_LENGTH];
extern thread_local size	giLogToStringCount;


#endif // __LOG_TO_STRING_H__

