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
#ifndef __TYPE_PARSER_H__
#define __TYPE_PARSER_H__
#include "DataTypes.h"
#include "IntVec2.h"


class SInt32Vec2;
class SInt32Vec3;
class SInt32Vec4;
class SFloat32Vec2;
class CChars;
class CNumber;
class CDate;
class CTextParser;
class SFloat32Vec3;
class SFloat32Vec4;


class CTypeParser
{
public:
	CTextParser*	mpcParser;
	bool			mbFreeParser;

	bool		Init(const char* szText, lsize iTextLen);
	bool		Init(const char* szText);
	bool		Init(CChars* szText);
	void		AllocateParser(void);
	void		Init(CTextParser* pcParser);
	void		Kill(void);

	ETristate	GetSmallIntegerValue(int64* plliValue, int64 lliMax, int64 lliMin);
	ETristate	GetCharAndFloat(char c, float* pf);
	ETristate	GetCharAndInt(char c, int32* pi);
#ifdef __W65C816__
	//An int is 16 bits on the W65C816: ints match these exactly (the 32 bit ones would all need a conversion, so none
	//would be chosen).
	ETristate	GetCharAndInt(char c, int16* pi);
#endif // __W65C816__

	ETristate	ParseInt(int32* pDest);
	ETristate	ParseChar(char* pDest);
	ETristate	ParseShort(int16* pDest);
	ETristate	ParseFloat(float* pDest);
	ETristate	ParseDouble(double* pDest);
	ETristate	ParseUInt(uint32* pDest);
	ETristate	ParseUShort(uint16* pDest);
	ETristate	ParseUChar(uint8* pDest);
	ETristate	ParseLong(int64* pDest);
	ETristate	ParseULong(uint64* pDest);
	ETristate	ParseFloat2(SFloat32Vec2* pDest, char cOpen = '\0', char cSplit = ',', char cClose = '\0');
	ETristate	ParseFloat3(SFloat32Vec3* pDest, char cOpen = '\0', char cSplit = ',', char cClose = '\0');
	ETristate	ParseFloat4(SFloat32Vec4* pDest, char cOpen = '\0', char cSplit = ',', char cClose = '\0');
	ETristate	ParseInt2(SInt32Vec2* pDest, char cOpen = '\0', char cSplit = ',', char cClose = '\0');
	ETristate	ParseInt3(SInt32Vec3* pDest, char cOpen = '\0', char cSplit = ',', char cClose = '\0');
	ETristate	ParseInt4(SInt32Vec4* pDest, char cOpen = '\0', char cSplit = ',', char cClose = '\0');
	ETristate	ParseBool(bool* pDest);

	ETristate	ParseString(CChars* pDest);
	ETristate	ParseString(CCharsImmutable* pDest);
	ETristate	ParseNumber(CNumber* pDest);
	ETristate	ParseDate(CDate* pDest);

	ETristate	Parse(EPrimitiveType eType, void* pvDest, size iDestLength, char cOpen = '\0', char cSplit = ',', char cClose = '\0');
};


#endif // __TYPE_PARSER_H__

