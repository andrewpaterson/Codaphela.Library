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
#include <math.h>
#include "Newline.h"
#include "Logger.h"
#include "SystemAllocator.h"
#include "PointerFunctions.h"
#include "StringHelper.h"
#include "FloatHelper.h"
#include "TextParser.h"
#include "EscapeCodes.h"
#include "CPPWhitespace.h"
#include "CPPString.h"
#include "Memory32.h"
#include "CPPIdentifier.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTextParser::Init(const char* szText)
{
	return Init(szText, (lsize)strlen32(szText));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTextParser::Init(CChars* pszText)
{
	return Init(pszText->Text(), pszText->Length());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTextParser::Init(void)
{
	return Init(NULL, (lsize)0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTextParser::Init(const char* szText, lsize iTextLen)
{
	STextParserConfig	sConfig;

	sConfig.Init(SkipCPPWhitespace, ParseCPPString, ParseCPPExactIdentifier, ParseCPPIdentifier);

	return Init(szText, iTextLen, &sConfig);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTextParser::Init(const char* szText, STextParserConfig* psConfig)
{
	return Init(szText, (lsize)strlen32(szText), psConfig);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTextParser::Init(const char* szText, lsize iTextLen, STextParserConfig* psConfig)
{
	//This assumes that szText has already been passified.

	msConfig = *psConfig;

	if (szText == NULL)
	{
		meError = TPE_NotSet;
		miLine = 0;
		miColumn = 0;
		mszStartOfText = NULL;
		mszParserPos = NULL;
		mszEndOfText = NULL;
		miTextLen = 0;
		mbCaseSensitive = true;
		mbAnnotated = false;
		mbOutsideText = true;
		masPositions.Init(&gcSystemAllocator, TEXT_PARSER_POSITIONS_CHUNK);
		return true;
	}
	else if (CountCarriageReturns(szText, iTextLen) == 0)
	{
		meError = TPE_NotSet;
		miLine = 0;
		miColumn = 0;
		mszStartOfText = szText;
		mszParserPos = szText;
		mszEndOfText = &mszStartOfText[iTextLen] - 1;  //Before the start when the text is empty.
		miTextLen = iTextLen;
		mbCaseSensitive = true;
		mbAnnotated = false;
		TestEnd();
		masPositions.Init(&gcSystemAllocator, TEXT_PARSER_POSITIONS_CHUNK);
		PushPosition();
		return true;
	}
	else
	{
		meError = TPE_NotSet;
		miLine = 0;
		miColumn = 0;
		mszStartOfText = NULL;
		mszParserPos = NULL;
		mszEndOfText = NULL;
		miTextLen = 0;
		mbCaseSensitive = true;
		mbAnnotated = false;
		mbOutsideText = true;  //There is no text to read.
		masPositions.Init(&gcSystemAllocator, TEXT_PARSER_POSITIONS_CHUNK);

		gcLogger.Error2(__METHOD__, " Parsed text contains carriage returns.", NULL);
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextParser::Kill(void)
{
	mszParserPos = NULL;
	mszStartOfText = NULL;
	miTextLen = 0;
	mszEndOfText = NULL;
	masPositions.Pop();
	masPositions.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTextParser::IsEmpty(void) const
{
	return miTextLen <= 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SParseState::Init(void)
{
	sCurrent.Init();
	asPrev.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SParseState::Kill(void)
{
	sCurrent.Init();
	asPrev.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextParser::SetStringParser(TextParserParseString fParseString)
{
	msConfig.fParseString = fParseString;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextParser::SetIdentifierParser(TextParserParseIdentifier fParseIdentifier)
{
	msConfig.fParseIdentifier = fParseIdentifier;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextParser::SetExactIdentifierParser(TextParserParseExactIdentifier fParseExactIdentifier)
{
	msConfig.fParseExactIdentifier = fParseExactIdentifier;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextParser::StepRight(void)
{
	//Can only move right if we are not sitting to the right of the last character.
	if (mszParserPos <= mszEndOfText)
	{
		if (*mszParserPos == '\n')
		{
			miLine++;
			miColumn = 0;
		}
		else
		{
			miColumn++;
		}
		mszParserPos = &mszParserPos[1];
	}
	TestEnd();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextParser::StepLeft(void)
{
	const char* szLineStart;

	//Can only move left if we are not sitting to the left of the first character.
	if (mszParserPos >= mszStartOfText)
	{
		mszParserPos = &mszParserPos[-1];
		if ((mszParserPos >= mszStartOfText) && (*mszParserPos == '\n'))
		{
			miLine--;

			szLineStart = mszParserPos;
			while ((szLineStart > mszStartOfText) && (szLineStart[-1] != '\n'))
			{
				szLineStart--;
			}
			miColumn = mszParserPos - szLineStart;
		}
		else
		{
			miColumn--;
		}
	}
	TestEnd();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextParser::TestEnd(void)
{
	if ((mszParserPos >= mszStartOfText) && (mszParserPos <= mszEndOfText))
	{
		mbOutsideText = false;
		return;
	}
	mbOutsideText = true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTextParser::IsWhitespace(char cCurrent)
{
	return ((cCurrent == ' ') || (cCurrent == '\n') || (cCurrent == '\t'));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextParser::SkipWhitespace(void)
{
	msConfig.fSkipWhitespace(this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextParser::SkipNewLine(void)
{
	char	cCurrent;

	if (mbOutsideText)
	{
		return;
	}

	cCurrent = mszParserPos[0];

	//Nice clean white space...
	if (cCurrent == '\n')
	{
		StepRight();
	}
	else if (mszParserPos == mszEndOfText)
	{
		StepRight();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetExactCharacter(char c, bool bSkipWhitespace)
{
	if (bSkipWhitespace)
	{
		SkipWhitespace();
	}

	if (!mbOutsideText)
	{
		if (*mszParserPos == c)
		{
			StepRight();
			return TRITRUE;
		}
		return TRIFALSE;
	}
	else
	{
		SetErrorEndOfFile();
		return TRIERROR;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetExactCaseInsensitiveCharacter(char c, bool bSkipWhitespace)
{
	char	c1;
	char	c2;

	if (bSkipWhitespace)
	{
		SkipWhitespace();
	}

	if (!mbOutsideText)
	{
		c1 = ToUpper(mszParserPos[0]);
		c2 = ToUpper(c);
		if (c1 == c2)
		{
			StepRight();
			return TRITRUE;
		}
		return TRIFALSE;
	}
	else
	{
		SetErrorEndOfFile();
		return TRIERROR;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetEnumeratedCharacter(char* szCharacters, char* c, bool bSkipWhitespace)
{
	size		iNumCharacters;
	char		cCurrent;
	ETristate	tResult;
	size		i;

	if (bSkipWhitespace)
	{
		SkipWhitespace();
	}

	iNumCharacters = StrLen(szCharacters);
	for (i = 0; i < iNumCharacters; i++)
	{
		cCurrent = szCharacters[i];
		tResult = GetExactCharacter(cCurrent, false);
		ReturnOnError(tResult);
		if (tResult == TRITRUE)
		{
			SafeAssign(c, cCurrent);
			return TRITRUE;
		}
	}
	return TRIFALSE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetCharacter(char* pc)
{
	if (!mbOutsideText)
	{
		*pc = mszParserPos[0];
		StepRight();
		return TRITRUE;
	}
	else
	{
		SetErrorEndOfFile();
		return TRIERROR;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetExactCharacterSequence(const char* szSequence, bool bSkipWhitespace)
{
	char	cCurrent;
	size	iPos;

	iPos = 0;
	PushPosition();

	if (bSkipWhitespace)
	{
		SkipWhitespace();
	}

	//Make sure we're not off the end of the file.
	if (mbOutsideText)
	{
		PopPosition();
		SetErrorEndOfFile();
		return TRIERROR;
	}

	for (;;)
	{
		if (szSequence[iPos] == 0)
		{
			//Got all the way to the NULL character.
			PassPosition();
			return TRITRUE;
		}
		if (!mbOutsideText)
		{
			cCurrent = mszParserPos[0];
			if (cCurrent == szSequence[iPos])
			{
				StepRight();
				iPos++;
			}
			else
			{
				//Put the parser back where it was.
				PopPosition();
				return TRIFALSE;
			}
		}
		else
		{
			//Put the parser back where it was.
			PopPosition();
			return TRIFALSE;
		}
	}
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetLongestIdentifier(const char* const* aszNames, size uiNumNames, size* puiIndex, bool bSkipWhitespace)
{
	return GetLongest(aszNames, uiNumNames, puiIndex, bSkipWhitespace, true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetLongestCharacterSequence(const char* const* aszNames, size uiNumNames, size* puiIndex, bool bSkipWhitespace)
{
	return GetLongest(aszNames, uiNumNames, puiIndex, bSkipWhitespace, false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetLongest(const char* const* aszNames, size uiNumNames, size* puiIndex, bool bSkipWhitespace, bool bIdentifier)
{
	size			i;
	ETristate		tReturn;
	size			uiLongestLength;
	size			uiLength;
	bool			bFound;
	STextPosition	sStartPosition;
	STextPosition	sFoundPosition;

	GetPosition(&sStartPosition);
	if (bSkipWhitespace)
	{
		SkipWhitespace();
	}

	uiLongestLength = 0;
	bFound = false;
	for (i = 0; i < uiNumNames; i++)
	{
		if (bIdentifier)
		{
			tReturn = GetExactIdentifier(aszNames[i], false);
		}
		else
		{
			tReturn = GetExactCharacterSequence(aszNames[i], false);
		}

		if (tReturn == TRITRUE)
		{
			uiLength = StrLen(aszNames[i]);
			if (uiLength > uiLongestLength)
			{
				uiLongestLength = uiLength;
				*puiIndex = i;
				bFound = true;
				GetPosition(&sFoundPosition);
			}
			SetPosition(&sStartPosition);
		}
		else if (tReturn == TRIERROR)
		{
			return TRIERROR;
		}
	}

	if (bFound)
	{
		SetPosition(&sFoundPosition);
		return TRITRUE;
	}
	else
	{
		SetPosition(&sStartPosition);
		*puiIndex = ARRAY_ELEMENT_NOT_FOUND;
		return TRIFALSE;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetExactCaseInsensitiveCharacterSequence(const char* szSequence, bool bSkipWhitespace)
{
	size	iPos;
	char	c1;
	char	c2;

	PushPosition();

	if (bSkipWhitespace)
	{
		SkipWhitespace();
	}

	iPos = 0;

	//Make sure we're not off the end of the file.
	if (mbOutsideText)
	{
		PopPosition();
		SetErrorEndOfFile();
		return TRIERROR;
	}

	for (;;)
	{
		if (szSequence[iPos] == 0)
		{
			//Got all the way to the NULL character.
			PassPosition();
			return TRITRUE;
		}
		if (!mbOutsideText)
		{
			c1 = ToUpper(mszParserPos[0]);
			c2 = ToUpper(szSequence[iPos]);
			if (c1 == c2)
			{
				StepRight();
				iPos++;
			}
			else
			{
				//Put the parser back where it was.
				PopPosition();
				return TRIFALSE;
			}
		}
		else
		{
			//Put the parser back where it was.
			PopPosition();
			return TRIFALSE;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetDebugCharacterSequence(char* szSequence)
{
	ETristate	tResult;

	PushPosition();
	tResult = GetExactCharacterSequence(szSequence);
	PopPosition();
	return tResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The UTF-8 byte order mark, if the text starts with one.  Nothing is
// skipped before it (white space before it means it isn't one), it isn't
// in a column (the text after it starts at column 0) and text without one,
// empty text included, is TRIFALSE rather than an error.
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::SkipUTF8BOM(void)
{
	if (mbOutsideText || (mszParserPos != mszStartOfText) || (RemainingLength() < 3))
	{
		return TRIFALSE;
	}

	if ((mszParserPos[0] == '\xEF') && (mszParserPos[1] == '\xBB') && (mszParserPos[2] == '\xBF'))
	{
		mszParserPos = &mszParserPos[3];
		TestEnd();
		return TRITRUE;
	}
	return TRIFALSE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetExactIdentifier(const char* szIdentifier, bool bSkipWhitespace)
{
	ETristate	tResult;

	PushPosition();

	if (bSkipWhitespace)
	{
		SkipWhitespace();
	}

	tResult = msConfig.fParseExactIdentifier(this, szIdentifier);
	if ((tResult == TRIERROR) || (tResult == TRIFALSE))
	{
		PopPosition();
		return tResult;
	}
	else
	{
		PassPosition();
		return tResult;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Reads with one of the format's functions.  They aren't told how much szDest
// holds, so the text is measured before it is copied.
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::ReadInto(TextParserParseString fParse, char* szDest, size uiSize, size* piLength, bool bSkipWhitespace)
{
	ETristate		tResult;
	size			uiLength;
	STextPosition	sStart;

	if (szDest && (uiSize > 0))
	{
		szDest[0] = '\0';
	}

	PushPosition();
	if (bSkipWhitespace)
	{
		SkipWhitespace();
	}
	GetPosition(&sStart);

	uiLength = 0;
	tResult = fParse(this, NULL, &uiLength);
	if (tResult != TRITRUE)
	{
		PopPosition();
		return tResult;
	}
	SafeAssign(piLength, uiLength);

	if (szDest)
	{
		if (uiLength >= uiSize)
		{
			PopPosition();
			SetErrorSyntaxError();
			return TRIERROR;
		}
		SetPosition(&sStart);
		tResult = fParse(this, szDest, NULL);
	}
	PassPosition();
	return tResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetIdentifier(char* szIdentifier, size uiSize, size* piLength, bool bSkipWhitespace)
{
	return ReadInto(msConfig.fParseIdentifier, szIdentifier, uiSize, piLength, bSkipWhitespace);
}


//////////////////////////////////////////////////////////////////////////
//
//
/////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetString(char* szString, size uiSize, size* piLength, bool bSkipWhitespace)
{
	return ReadInto(msConfig.fParseString, szString, uiSize, piLength, bSkipWhitespace);
}


//////////////////////////////////////////////////////////////////////////
//
//
/////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetEscapeCode(char* c)
{
	char	cReturn;

	if (!mbOutsideText)
	{
		cReturn = ::GetEscapeCode(mszParserPos[0]);
		if (cReturn == '@')
		{
			SetErrorSyntaxError();
			return TRIERROR;
		}
		else
		{
			*c = cReturn;
		}

		StepRight();
		return TRITRUE;
	}
	else
	{
		SetErrorEndOfFile();
		return TRIERROR;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetDigit(uint16* pi, uint16 uiBase)
{
	char	cCurrent;
	uint16	iDigit;

	if (!mbOutsideText)
	{
		cCurrent = mszParserPos[0];
		iDigit = GetDigit(cCurrent, uiBase);
		if (iDigit != PARSER_NO_DIGIT)
		{
			*pi = iDigit;
			StepRight();
			return TRITRUE;
		}
		else
		{
			return TRIFALSE;
		}
	}
	else
	{
		SetErrorEndOfFile();
		return TRIERROR;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CTextParser::GetDigit(char cCurrent, uint16 uiBase)
{
	if (uiBase <= 10)
	{
		if ((cCurrent >= '0') && (cCurrent <= ('0' + uiBase - 1)))
		{
			return (uint16)(cCurrent - '0');
		}
		else
		{
			return PARSER_NO_DIGIT;
		}
	}
	else
	{
		cCurrent = ToUpper(cCurrent);

		if ((cCurrent >= '0') && (cCurrent <= '9'))
		{
			return (uint16)(cCurrent - '0');
		}
		else if ((cCurrent >= 'A') && (cCurrent <= ('A' + uiBase - 11)))
		{
			return (uint16)(cCurrent - 'A' + 10);
		}
		else
		{
			return PARSER_NO_DIGIT;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTextParser::IsDigit(char cCurrent, uint16 uiBase)
{
	if (uiBase <= 10)
	{
		if ((cCurrent >= '0') && (cCurrent <= ('0' + uiBase - 1)))
		{
			return true;
		}
		else
		{
			return false;
		}
	}
	else
	{
		cCurrent = ToUpper(cCurrent);

		if ((cCurrent >= '0') && (cCurrent <= '9'))
		{
			return true;
		}
		else if ((cCurrent >= 'A') && (cCurrent <= ('A' + uiBase - 11)))
		{
			return true;
		}
		else
		{
			return false;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetIntegerSuffix(uint16* puiSuffix, uint16 uiAllowedSuffix)
{
	char	cCurrent;
	bool	bU;
	bool	bL;

	if (!mbOutsideText)
	{
		bU = false;
		bL = false;

		PushPosition();

		cCurrent = mszParserPos[0];
		if ((uiAllowedSuffix & INTEGER_SUFFIX_ULL) || (uiAllowedSuffix & INTEGER_SUFFIX_UL) || (uiAllowedSuffix & INTEGER_SUFFIX_U))
		{
			if ((cCurrent == 'u') || (cCurrent == 'U'))
			{
				bU = true;
				StepRight();

				if (mbOutsideText)
				{
					*puiSuffix = INTEGER_SUFFIX_U;
					PassPosition();
					return TRITRUE;
				}
			}
			else if ((cCurrent == 'l') || (cCurrent == 'L'))
			{
			}
			else
			{
				PopPosition();
				return TRIFALSE;
			}
		}

		cCurrent = mszParserPos[0];
		if ((uiAllowedSuffix & INTEGER_SUFFIX_ULL) || (uiAllowedSuffix & INTEGER_SUFFIX_UL) || (uiAllowedSuffix & INTEGER_SUFFIX_LL) || (uiAllowedSuffix & INTEGER_SUFFIX_L))
		{
			if ((cCurrent == 'l') || (cCurrent == 'L'))
			{
				bL = true;
				StepRight();

				if (mbOutsideText)
				{
					if (bU)
					{
						*puiSuffix = INTEGER_SUFFIX_UL;
					}
					else
					{
						*puiSuffix = INTEGER_SUFFIX_L;
					}
					PassPosition();
					return TRITRUE;
				}
			}
			else
			{
				if (bU && bL)
				{
					*puiSuffix = INTEGER_SUFFIX_UL;
				}
				else if (bL && !bU)
				{
					*puiSuffix = INTEGER_SUFFIX_L;
				}
				else if (!bL && !bU)
				{
					*puiSuffix = INTEGER_SUFFIX_NONE;
				}
				PassPosition();
				return TRITRUE;
			}
		}

		cCurrent = mszParserPos[0];
		if ((uiAllowedSuffix & INTEGER_SUFFIX_ULL) || (uiAllowedSuffix & INTEGER_SUFFIX_LL))
		{
			if ((cCurrent == 'l') || (cCurrent == 'L'))
			{
				StepRight();

				if (bU && bL)
				{
					*puiSuffix = INTEGER_SUFFIX_ULL;
				}
				else if (!bU && bL)
				{
					*puiSuffix = INTEGER_SUFFIX_LL;
				}
				else
				{
					PopPosition();
					return TRIFALSE;
				}
				PassPosition();
				return TRITRUE;
			}
			else
			{
				if (bU && bL)
				{
					*puiSuffix = INTEGER_SUFFIX_UL;
				}
				else if (!bU && bL)
				{
					*puiSuffix = INTEGER_SUFFIX_L;
				}
				else
				{
					PopPosition();
					return TRIFALSE;
				}
				PassPosition();
				return TRITRUE;
			}
		}
		else
		{
			if (bU && bL)
			{
				*puiSuffix = INTEGER_SUFFIX_UL;
			}
			else if (!bU && bL)
			{
				*puiSuffix = INTEGER_SUFFIX_L;
			}
			else
			{
				PopPosition();
				return TRIFALSE;
			}
			PassPosition();
			return TRITRUE;
		}

		PopPosition();
		return TRIFALSE;
	}
	else
	{
		SetErrorEndOfFile();
		return TRIERROR;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetFloatSuffix(uint16* puiSuffix, uint16 uiAllowedSuffix)
{
	char	cCurrent;

	if (!mbOutsideText)
	{
		PushPosition();

		cCurrent = mszParserPos[0];
		if ((uiAllowedSuffix & FLOAT_SUFFIX_F) && ((cCurrent == 'f') || (cCurrent == 'F')))
		{
			StepRight();

			*puiSuffix = FLOAT_SUFFIX_F;
			PassPosition();
			return TRITRUE;
		}

		if ((uiAllowedSuffix & FLOAT_SUFFIX_D) && ((cCurrent == 'd') || (cCurrent == 'D')))
		{
			StepRight();

			*puiSuffix = FLOAT_SUFFIX_D;
			PassPosition();
			return TRITRUE;
		}

		if ((uiAllowedSuffix & FLOAT_SUFFIX_L) && ((cCurrent == 'l') || (cCurrent == 'L')))
		{
			StepRight();

			*puiSuffix = FLOAT_SUFFIX_L;
			PassPosition();
			return TRITRUE;
		}

		PopPosition();
		return TRIFALSE;
	}
	else
	{
		SetErrorEndOfFile();
		return TRIERROR;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetSign(int16* pi)
{
	char	cCurrent;

	if (!mbOutsideText)
	{
		*pi = 1;
		cCurrent = mszParserPos[0];
		if (cCurrent == '-')
		{
			*pi = -1;
			StepRight();
			return TRITRUE;
		}
		else if (cCurrent == '+')
		{
			StepRight();
			return TRITRUE;
		}
		else return TRIFALSE;
	}
	else
	{
		SetErrorEndOfFile();
		return TRIERROR;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetInteger(uint64* pulli, int16* piSign, uint16* puiNumDigits, bool bSkipWhitespace)
{
	ETristate	tResult;

	PushPosition();

	if (bSkipWhitespace)
	{
		SkipWhitespace();
	}

	//Make sure we're not off the end of the file.
	if (mbOutsideText)
	{
		PopPosition();
		SetErrorEndOfFile();
		return TRIERROR;
	}

	tResult = GetDigits(pulli, piSign, puiNumDigits, bSkipWhitespace);
	if (tResult == TRITRUE)
	{
		//Make sure there are no decimals.
		if (*mszParserPos == '.')
		{
			PopPosition();
			return TRIFALSE;
		}

		PassPosition();
		return TRITRUE;
	}
	PopPosition();
	return tResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetInteger(int64* pi, uint16* puiNumDigits, bool bSkipWhitespace)
{
	uint64		ulliTemp;
	ETristate	tReturn;
	int16		iSign;

	tReturn = GetInteger(&ulliTemp, &iSign, puiNumDigits, bSkipWhitespace);
	*pi = ulliTemp * iSign;
	return tReturn;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetInteger(uint32* pui, int16* piSign, uint16* puiNumDigits, bool bSkipWhitespace)
{
	uint64		ulliTemp;
	ETristate	tReturn;
	int16		iSign;

	tReturn = GetInteger(&ulliTemp, &iSign, puiNumDigits, bSkipWhitespace);
	*pui = (uint32)ulliTemp;
	if (tReturn == TRITRUE)
	{
		SafeAssign(piSign, iSign);
	}
	return tReturn;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetInteger(int32* pi, uint16* puiNumDigits, bool bSkipWhitespace)
{
	uint64		ulliTemp;
	ETristate	tReturn;
	int16		iSign;

	tReturn = GetInteger(&ulliTemp, &iSign, puiNumDigits, bSkipWhitespace);
	*pi = ((int32)ulliTemp) * iSign;
	return tReturn;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetIntegerLiteral(uint64* pulli, uint16 uiAllowedPrefix, uint16* puiBase, uint16 uiAllowedSuffix, uint16* puiSuffix, uint16 uiAllowedSeparator, uint16* puiNumDigits, bool bSkipWhitespace)
{
	char		cCurrent;
	char		cNext;
	bool		bFirstZero;
	uint16		uiBase;
	ETristate	tResult;
	uint16		iSuffix;
	bool		bSeparator;

	PushPosition();

	if (bSkipWhitespace)
	{
		SkipWhitespace();
	}

	uiBase = 10;

	if (!mbOutsideText)
	{
		cCurrent = mszParserPos[0];

		StepRight();

		if (mbOutsideText)
		{
			SafeAssign(puiSuffix, INTEGER_SUFFIX_NONE);
			return GetSingleInteger(cCurrent, pulli, puiBase, puiNumDigits);
		}
		else
		{
			bFirstZero = cCurrent == '0';

			cNext = mszParserPos[0];

			if (bFirstZero)
			{
				if ((cNext == 'x' || cNext == 'X') && (uiAllowedPrefix & NUMBER_PREFIX_HEXADECIMAL))
				{
					uiBase = 16;
				}
				else if ((cNext == 'b' || cNext == 'B') && (uiAllowedPrefix & NUMBER_PREFIX_BINARY))
				{
					uiBase = 2;
				}
			}

			bSeparator = (((cNext == '_') && (uiAllowedSeparator & NUMBER_SEPARATOR_UNDERSCORE)) ||
			 			((cNext == '\'') && (uiAllowedSeparator & NUMBER_SEPARATOR_APOSTROPHE)));

			if (!IsDigit(cNext, uiBase) && uiBase == 10 && !bSeparator)
			{
				iSuffix = INTEGER_SUFFIX_NONE;
				tResult = GetIntegerSuffix(&iSuffix, uiAllowedSuffix);
				if (tResult == TRITRUE || tResult == TRIFALSE)
				{
					SafeAssign(puiSuffix, iSuffix);
					return GetSingleInteger(cCurrent, pulli, puiBase, puiNumDigits);
				}
				else
				{
					PassPosition();
					return TRIFALSE;
				}
			}

			if (bFirstZero)
			{
				if (uiBase == 10)
				{
					if (cNext >= '0' && cNext <= '7')
					{
						uiBase = 8;
					}
				}
				else
				{
					StepRight();
				}
			}
			else
			{
				StepLeft();
			}

			tResult = GetDigits(pulli, NULL, puiNumDigits, false, false, uiBase, uiAllowedSeparator);
			if (tResult == TRITRUE)
			{
				iSuffix = INTEGER_SUFFIX_NONE;
				if (!mbOutsideText)
				{
					tResult = GetIntegerSuffix(&iSuffix, uiAllowedSuffix);
					if (tResult == TRIERROR)
					{
						PassPosition();
						return TRIERROR;
					}
				}

				PassPosition();
				SafeAssign(puiSuffix, iSuffix);
				SafeAssign(puiBase, uiBase);
				return TRITRUE;
			}
			else
			{
				PopPosition();
				return tResult;
			}
		}
	}
	else
	{
		PopPosition();
		SetErrorEndOfFile();
		return TRIERROR;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetFloatLiteral(float128* pldf, uint16 uiAllowedPrefix, uint16* puiBase, uint16 uiAllowedSuffix, uint16* puiSuffix, uint16 uiAllowedExponent, uint16* puiExponent, uint16 uiAllowedSeparator, uint16* puiNumWholeDigits, uint16* puiNumDecinalDigits, uint16* puiNumExponentDigits, bool bSkipWhitespace)
{
	char		cCurrent;
	char		cNext;
	bool		bFirstZero;
	uint16		uiBase;
	ETristate	tResult;
	uint16		iSuffix;
	uint16		iExponent;
	uint64		ulliWholeNumber;
	uint64		ulliDecimalNumber;
	int64		lliExponentNumber;
	float128	ldf;
	uint16		iNumWholeDigits;
	uint16		iNumDecimalDigits;
	uint16		iNumExponentDigits;
	uint16		uiWholeDropped;
	uint16		uiDecimalDropped;
	int16		iSign;

	PushPosition();

	if (bSkipWhitespace)
	{
		SkipWhitespace();
	}

	uiBase = 10;

	if (!mbOutsideText)
	{
		cCurrent = mszParserPos[0];

		StepRight();

		if (mbOutsideText)
		{
			PopPosition();
			return TRIFALSE;
		}
		else
		{
			bFirstZero = cCurrent == '0';

			cNext = mszParserPos[0];

			if (bFirstZero)
			{
				if ((cNext == 'x' || cNext == 'X') && (uiAllowedPrefix & NUMBER_PREFIX_HEXADECIMAL))
				{
					uiBase = 16;
					StepRight();
				}
			}

			if (uiBase != 16)
			{
				StepLeft();
			}

			tResult = GetDigits(&ulliWholeNumber, NULL, &iNumWholeDigits, &uiWholeDropped, false, false, uiBase, uiAllowedSeparator);
			if (tResult == TRITRUE)
			{
				cCurrent = mszParserPos[0];
				if (cCurrent == '.')
				{
					StepRight();

					if (mbOutsideText)
					{
						PassPosition();
						iExponent = 0;
						iNumDecimalDigits = 0;
						ulliDecimalNumber = 0;
						lliExponentNumber = 0;
						iNumExponentDigits = 0;
						iSuffix = FLOAT_SUFFIX_NONE;
						ldf = MakeLongDouble(uiBase, ulliWholeNumber, uiWholeDropped, ulliDecimalNumber, 0, lliExponentNumber);
						SafeAssign(pldf, ldf);
						SafeAssign(puiExponent, iExponent);
						SafeAssign(puiNumWholeDigits, iNumWholeDigits);
						SafeAssign(puiNumDecinalDigits, iNumDecimalDigits);
						SafeAssign(puiNumExponentDigits, iNumExponentDigits);
						SafeAssign(puiSuffix, iSuffix);
						SafeAssign(puiBase, uiBase);
						return TRITRUE;
					}

					iNumDecimalDigits = 0;
					ulliDecimalNumber = 0;
					uiDecimalDropped = 0;
					tResult = GetDigits(&ulliDecimalNumber, NULL, &iNumDecimalDigits, &uiDecimalDropped, false, false, uiBase, uiAllowedSeparator);
					if (tResult == TRIERROR)
					{
						PassPosition();
						return TRIERROR;
					}

					iExponent = FLOAT_EXPONENT_DEFAULT;
					if (uiBase == 10)
					{
						cCurrent = mszParserPos[0];
						if (cCurrent == 'E' || cCurrent == 'e')
						{
							iExponent = FLOAT_EXPONENT_DECIMAL;
							StepRight();

							if (!mbOutsideText)
							{
								//An exponent with no digits is an error, as one the text ends on is: GetDigits sets nothing then.
								tResult = GetDigits((uint64*)&lliExponentNumber, &iSign, &iNumExponentDigits, false, true, uiBase, uiAllowedSeparator);
								if (tResult != TRITRUE)
								{
									PassPosition();
									return TRIERROR;
								}
								lliExponentNumber *= iSign;
							}
							else
							{
								PassPosition();
								return TRIERROR;
							}
						}
						else
						{
							lliExponentNumber = 0;
							iNumExponentDigits = 0;
						}
					}
					else if (uiBase == 16)
					{
						cCurrent = mszParserPos[0];
						if (cCurrent == 'P' || cCurrent == 'p')
						{
							iExponent = FLOAT_EXPONENT_BINARY;
							StepRight();

							if (!mbOutsideText)
							{
								tResult = GetDigits((uint64*) &lliExponentNumber, &iSign, &iNumExponentDigits, false, true, 10, uiAllowedSeparator);
								if (tResult != TRITRUE)
								{
									PassPosition();
									return TRIERROR;
								}
								lliExponentNumber *= iSign;
							}
							else
							{
								PassPosition();
								return TRIERROR;
							}
						}
						else
						{
							lliExponentNumber = 0;
							iNumExponentDigits = 0;
							PassPosition();
							return TRIERROR;
						}
					}

					iSuffix = FLOAT_SUFFIX_NONE;
					if (!mbOutsideText)
					{
						tResult = GetFloatSuffix(&iSuffix, uiAllowedSuffix);
						if (tResult == TRIERROR)
						{
							PassPosition();
							return TRIERROR;
						}
					}

					PassPosition();
					ldf = MakeLongDouble(uiBase, ulliWholeNumber, uiWholeDropped, ulliDecimalNumber, iNumDecimalDigits - uiDecimalDropped, lliExponentNumber);
					SafeAssign(pldf, ldf);
					SafeAssign(puiExponent, iExponent);
					SafeAssign(puiNumWholeDigits, iNumWholeDigits);
					SafeAssign(puiNumDecinalDigits, iNumDecimalDigits);
					SafeAssign(puiNumExponentDigits, iNumExponentDigits);
					SafeAssign(puiSuffix, iSuffix);
					SafeAssign(puiBase, uiBase);
					return TRITRUE;
				}
				else
				{
					PopPosition();
					return TRIFALSE;
				}
			}
			else
			{
				PopPosition();
				return tResult;
			}

		}
	}
	else
	{
		PopPosition();
		SetErrorEndOfFile();
		return TRIERROR;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// uiNumDroppedDigits of the whole number's digits were left out of
// ulliWholeNumber.  A base 16 number's exponent is a power of 2.
//
//////////////////////////////////////////////////////////////////////////
float128	CTextParser::MakeLongDouble(uint16 uiBase, uint64 ulliWholeNumber, uint16 uiNumDroppedDigits, uint64 ulliDecimalNumber, uint16 uiNumDecimalDigits, int64 lliExponentNumber)
{
	float128		ldf;

	if (uiNumDroppedDigits > 0)
	{
		//The fraction is past what the number holds.
		ulliDecimalNumber = 0;
	}

	if (uiBase == 10)
	{
		return ConvertDecimalFixedPointToLongDouble(ulliWholeNumber, ulliDecimalNumber, uiNumDecimalDigits, lliExponentNumber + uiNumDroppedDigits);
	}
	else if (uiBase == 16)
	{
		ldf = (float128)ulliWholeNumber;
		ldf += ulliDecimalNumber * powl(2, -4 * (float128)uiNumDecimalDigits);
		return ldf * powl(2, (float128)lliExponentNumber + 4 * (float128)uiNumDroppedDigits);
	}
	else
	{
		gcLogger.Error2(__METHOD__, " Cannot make double with base [", IntToString(uiBase), "].", NULL);
		return 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetSingleInteger(char cCurrent, uint64* pulli, uint16* puiBase, uint16* puiNumDigits)
{
	if (cCurrent >= '0' && cCurrent <= '9')
	{
		PassPosition();
		SafeAssign(pulli, cCurrent - '0');
		SafeAssign(puiBase, 10);
		SafeAssign(puiNumDigits, 1);
		return TRITRUE;
	}
	else
	{
		PopPosition();
		return TRIFALSE;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The number must fit 64 bits: TRIFALSE if it doesn't.
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetDigits(uint64* pulli, int16* piSign, uint16* puiNumDigits, bool bSkipWhitespace, bool bTestSign, uint16 uiBase, uint16 uiAllowedSeparator)
{
	return GetDigits(pulli, piSign, puiNumDigits, NULL, bSkipWhitespace, bTestSign, uiBase, uiAllowedSeparator);
}


//////////////////////////////////////////////////////////////////////////
//
// Digits past what 64 bits hold are read and left out of the number, and counted
// in puiNumDropped.  A NULL puiNumDropped allows none.
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetDigits(uint64* pulli, int16* piSign, uint16* puiNumDigits, uint16* puiNumDropped, bool bSkipWhitespace, bool bTestSign, uint16 uiBase, uint16 uiAllowedSeparator)
{
	uint64		ulliValue;
	int16		iSign;
	uint16		iTemp;
	ETristate	tReturn;
	bool		bFirstDigit;
	uint16		uiNumDigits;
	uint16		uiNumDropped;

	PushPosition();

	if (bSkipWhitespace)
	{
		SkipWhitespace();
	}

	*pulli = 0;
	uiNumDigits = 0;
	uiNumDropped = 0;
	if (!mbOutsideText)
	{
		ulliValue = 0;

		if (bTestSign)
		{
			GetSign(&iSign);
		}
		else
		{
			iSign = 1;
		}

		bFirstDigit = true;
		bool bSeparator = false;
		for (;;)
		{
			if (!mbOutsideText)
			{
				tReturn = GetDigit(&iTemp, uiBase);
				if (tReturn == TRITRUE)
				{
					uiNumDigits++;
					if ((uiNumDropped > 0) || (ulliValue > (MAX_UINT64 - iTemp) / uiBase))
					{
						uiNumDropped++;
					}
					else
					{
						ulliValue *= uiBase;
						ulliValue += iTemp;
					}
					bSeparator = false;
				}
				else if (tReturn == TRIFALSE)
				{
					if (!bSeparator)
					{
						tReturn = GetIntegerSeparator(uiAllowedSeparator);
						if ((tReturn == TRIFALSE) || (tReturn == TRIERROR))
						{
							break;
						}
						else
						{
							bSeparator = true;
						}
					}
					else
					{
						break;
					}
				}
				else if (tReturn == TRIERROR)
				{
					break;
				}
				bFirstDigit = false;
			}
			else
			{
				break;
			}
		}

		if (bSeparator)
		{
			PopPosition();
			return TRIFALSE;
		}

		if (bFirstDigit || ((uiNumDropped > 0) && (puiNumDropped == NULL)))
		{
			PopPosition();
			return TRIFALSE;
		}
		else
		{
			PassPosition();
			SafeAssign(piSign, iSign);
			SafeAssign(pulli, ulliValue);
			SafeAssign(puiNumDigits, uiNumDigits);
			SafeAssign(puiNumDropped, uiNumDropped);
			return TRITRUE;
		}
	}
	else
	{
		PopPosition();
		SetErrorEndOfFile();
		return TRIERROR;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetIntegerSeparator(uint16 uiAllowedSeparator)
{
	char	cCurrent;

	if (!mbOutsideText)
	{
		cCurrent = mszParserPos[0];
		if (((uiAllowedSeparator & NUMBER_SEPARATOR_APOSTROPHE) && (cCurrent == '\'')) ||
			((uiAllowedSeparator & NUMBER_SEPARATOR_UNDERSCORE) && (cCurrent == '_')))
		{
			StepRight();
			return TRITRUE;
		}
		return TRIFALSE;
	}
	else
	{
		SetErrorEndOfFile();
		return TRIERROR;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetHexadecimal(uint64* pulli, uint16* puiNumDigits, bool bSkipWhitespace)
{
	ETristate	tReturn;

	PushPosition();

	if (bSkipWhitespace)
	{
		SkipWhitespace();
	}

	tReturn = GetExactCharacter('0', false);
	if (tReturn != TRITRUE)
	{
		PopPosition();
		return tReturn;
	}

	tReturn = GetExactCaseInsensitiveCharacter('X', false);
	if (tReturn != TRITRUE)
	{
		PopPosition();
		return tReturn;
	}

	tReturn = GetHexadecimalPart(pulli, puiNumDigits);
	if (tReturn != TRITRUE)
	{
		PopPosition();
	}
	else
	{
		PassPosition();
	}
	return tReturn;
}


///////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetHexadecimalPart(uint64* pulli, uint16* puiNumDigits, uint16 uiMaxDigits)
{
	uint64		iNum;
	uint16		iTemp;
	ETristate	tReturn;
	uint16		uiNumDigits;

	*pulli = 0;
	if (!mbOutsideText)
	{
		iNum = 0;
		uiNumDigits = 0;
		for (;;)
		{
			if (!mbOutsideText)
			{
				tReturn = GetDigit(&iTemp, 16);
				if (tReturn == TRITRUE)
				{
					uiNumDigits++;
					iNum *= 16;
					iNum += iTemp;
					if (uiNumDigits == uiMaxDigits)
					{
						*pulli = iNum;
						SafeAssign(puiNumDigits, uiNumDigits);
						return TRITRUE;
					}
				}
				else if ((tReturn == TRIFALSE) || (tReturn == TRIERROR))
				{
					*pulli = iNum;
					SafeAssign(puiNumDigits, uiNumDigits);
					return TRITRUE;
				}
			}
			else
			{
				if (uiNumDigits != 0)
				{
					*pulli = iNum;
					SafeAssign(puiNumDigits, uiNumDigits);
					return TRITRUE;
				}

				SetErrorSyntaxError();
				return TRIERROR;
			}
		}
	}
	else
	{
		SetErrorEndOfFile();
		return TRIERROR;
	}
}


/////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetOctal(uint64* pulli, uint16* puiNumDigits, bool bSkipWhitespace)
{
	uint64		iNum;
	uint16		iTemp;
	ETristate	tReturn;
	uint16		uiNumDigits;

	PushPosition();

	if (bSkipWhitespace)
	{
		SkipWhitespace();
	}

	tReturn = GetExactCharacter('0', false);
	if (tReturn != TRITRUE)
	{
		PopPosition();
		return tReturn;
	}

	*pulli = 0;
	uiNumDigits = 0;
	if (!mbOutsideText)
	{
		iNum = 0;

		for (;;)
		{
			if (!mbOutsideText)
			{
				tReturn = GetDigit(&iTemp, 8);
				if (tReturn == TRITRUE)
				{
					uiNumDigits++;
					iNum *= 8;
					iNum += iTemp;
				}
				else if ((tReturn == TRIFALSE) || (tReturn == TRIERROR))
				{
					*pulli = iNum;
					SafeAssign(puiNumDigits, uiNumDigits);
					PassPosition();
					return TRITRUE;
				}
			}
			else
			{
				if (uiNumDigits != 0)
				{
					*pulli = iNum;
					SafeAssign(puiNumDigits, uiNumDigits);
					PassPosition();
					return TRITRUE;
				}

				PopPosition();
				SetErrorSyntaxError();
				return TRIERROR;
			}
		}
	}
	else
	{
		PopPosition();
		SetErrorEndOfFile();
		return TRIERROR;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetFloat(float* pf, bool bSkipWhitespace)
{
	double		d;
	ETristate	t;

	t = GetFloat(&d, bSkipWhitespace);
	if (t == TRITRUE)
	{
		*pf = (float)d;
	}
	return t;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetFloat(double* pf, bool bSkipWhitespace)
{
	uint64		ulliLeft;
	uint64		ulliRight;
	ETristate	tReturn;
	uint16		iNumDecimals;
	double		fLeft;
	double		fRight;
	double		fTemp;
	bool		bLeft;
	int16		iSign;
	int16		iLeftSign;
	uint16		uiNumDropped;

	PushPosition();

	if (bSkipWhitespace)
	{
		SkipWhitespace();
	}

	*pf = 0.0f;
	if (!mbOutsideText)
	{
		//Try and get the mantissa.
		tReturn = GetDigits(&ulliLeft, &iLeftSign, NULL, &uiNumDropped, true, true, 10, NUMBER_SEPARATOR_NONE);
		bLeft = true;

		//Just return on errors an non-numbers.
		if (tReturn == TRIFALSE)
		{
			//There may still be a decimal point...
			ulliLeft = 0;
			iLeftSign = 1;
			bLeft = false;
		}
		else if (tReturn == TRIERROR)
		{
			PopPosition();
			SetErrorSyntaxError();
			return TRIERROR;
		}

		fLeft = ((double)ulliLeft) * iLeftSign;
		if (bLeft && (uiNumDropped > 0))
		{
			fLeft *= (double)powl(10.0L, uiNumDropped);
		}
		if (!mbOutsideText)
		{
			tReturn = GetExactCharacter('.', false);
			if (tReturn == TRITRUE)
			{
				tReturn = GetDigits(&ulliRight, &iSign, &iNumDecimals, &uiNumDropped, true, true, 10, NUMBER_SEPARATOR_NONE);
				if (tReturn == TRITRUE)
				{
					if (iSign <= 0)
					{
						//Cant have: 34.-342 but -34.342 would be fine.
						PopPosition();
						SetErrorSyntaxError();
						return TRIERROR;
					}

					fRight = (double)ulliRight;
					fTemp = powl(10.0L, -(long double)(iNumDecimals - uiNumDropped));
					fRight *= fTemp;

					//Test the sign, not fLeft: "-0.5" has an fLeft of -0.0 which is >= 0.
					if (iLeftSign >= 0)
					{
						*pf = fLeft + fRight;
					}
					else
					{
						*pf = fLeft - fRight;
					}
					PassPosition();
					return TRITRUE;
				}
				else
				{
					//A decimal point must be followed by a number.
					PopPosition();
					SetErrorSyntaxError();
					return TRIERROR;
				}
			}
			else if (tReturn == TRIFALSE)
			{
				//No decimal point...
				if (!bLeft)
				{
					//No digits and no point...
					PopPosition();
					return TRIFALSE;
				}
				else
				{
					*pf = fLeft;
					PassPosition();
					return TRITRUE;
				}
			}
			else
			{
				PopPosition();
				return TRIERROR;
			}
		}
		else
		{
			//No decimal point...
			if (!bLeft)
			{
				//No digits and no point...
				PopPosition();
				return TRIFALSE;
			}
			else
			{
				*pf = fLeft;
				PassPosition();
				return TRITRUE;
			}
		}
	}
	else
	{
		PopPosition();
		SetErrorEndOfFile();
		return TRIERROR;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetFloatWithExponent(float* pf, bool bSkipWhitespace)
{
	double		d;
	ETristate	t;

	t = GetFloatWithExponent(&d, bSkipWhitespace);
	if (t == TRITRUE)
	{
		*pf = (float)d;
	}
	return t;
}


//////////////////////////////////////////////////////////////////////////
//
// A number as GetFloat reads it, optionally followed by e or E and a signed whole number.  An e that is not followed
// by digits is an error, as a decimal point that is not followed by digits is in GetFloat.
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetFloatWithExponent(double* pf, bool bSkipWhitespace)
{
	ETristate	tReturn;
	uint64		ulliExponent;
	int16		iSign;

	PushPosition();

	tReturn = GetFloat(pf, bSkipWhitespace);
	if (tReturn != TRITRUE)
	{
		PopPosition();
		return tReturn;
	}

	if ((!mbOutsideText) && ((mszParserPos[0] == 'e') || (mszParserPos[0] == 'E')))
	{
		StepRight();
		tReturn = TRIERROR;
		if (!mbOutsideText)
		{
			tReturn = GetDigits(&ulliExponent, &iSign, NULL, false, true);
		}
		if (tReturn != TRITRUE)
		{
			PopPosition();
			SetErrorSyntaxError();
			return TRIERROR;
		}
		*pf *= pow(10.0, ((double)ulliExponent) * iSign);
	}

	PassPosition();
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetNumber(CNumber* pcNumber, bool bSkipWhitespace)
{
	return GetNumber(pcNumber, DEFAULT_WHOLE_NUMBERS, DEFAULT_DECIMALS, bSkipWhitespace);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetNumber(CNumber* pcNumber, int16 iMaxWholeNumbers, int16 iMaxDecimals, bool bSkipWhitespace)
{
	//This should be a part of the STextParserConfig.

	const char*	szStart;
	double		fIgnored;
	ETristate	tResult;
	int16		iLength;
	CNumber*	pcResult;

	PushPosition();

	szStart = mszParserPos;
	tResult = GetFloat(&fIgnored, bSkipWhitespace);
	if (tResult == TRITRUE)
	{
		iLength = (int16)(mszParserPos - szStart);
		pcResult = pcNumber->Init(szStart, iMaxWholeNumbers, iMaxDecimals, iLength);
		if (pcResult->IsNAN())
		{
			PopPosition();
			return TRIFALSE;
		}
		PassPosition();
		return TRITRUE;
	}
	else
	{
		PopPosition();
		return tResult;
	}
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextParser::SaveState(SParseState* psParserState)
{
	psParserState->Init();
	psParserState->sCurrent.Init(mszParserPos, miLine, miColumn);

	psParserState->asPrev.Copy(&masPositions);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextParser::LoadState(SParseState* psParserState)
{
	mszParserPos = psParserState->sCurrent.szPos;
	miLine = psParserState->sCurrent.iLine;
	miColumn = psParserState->sCurrent.iColumn;
	masPositions.Copy(&psParserState->asPrev);
	TestEnd();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::FindExactIdentifier(char* szIdentifier)
{
	STextPosition	sPosition;
	ETristate		result;

	PushPosition();
	SkipWhitespace();

	for (;;)
	{
		GetPosition(&sPosition);
		result = GetExactIdentifier(szIdentifier);
		if (result == TRIERROR)
		{
			//We've reached the end of the file without finding the identifier.
			PopPosition();
			return TRIFALSE;
		}
		else if (result == TRIFALSE)
		{
			//Try the next actual character along.
			StepRight();
			SkipWhitespace();
		}
		else if (result == TRITRUE)
		{
			SetPosition(&sPosition);
			PassPosition();
			return TRITRUE;
		}
	}
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::FindExactCharacterSequence(const char* szSequence)
{
	STextPosition	sPosition;
	ETristate		result;

	PushPosition();
	for (;;)
	{
		GetPosition(&sPosition);
		result = GetExactCharacterSequence(szSequence, false);
		if (result == TRIERROR)
		{
			//We've reached the end of the file without finding the identifier.
			PopPosition();
			return TRIFALSE;
		}
		else if (result == TRIFALSE)
		{
			//Try the next actual character along.
			StepRight();
		}
		else if (result == TRITRUE)
		{
			SetPosition(&sPosition);
			PassPosition();
			return TRITRUE;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextParser::Restart(void)
{
	mszParserPos = mszStartOfText;
	miLine = 0;
	miColumn = 0;
	masPositions.Kill();
	masPositions.Init();
	PushPosition();
	TestEnd();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::FindStartOfLine(void)
{
	char	cCurrent;

	PushPosition();

	//If we're off the end of the file we can't return the beginning of the line.
	if (mbOutsideText)
	{
		PopPosition();
		SetErrorEndOfFile();
		return TRIERROR;
	}

	for (;;)
	{
		StepLeft();

		//If we have no more text then the start of the line is the start of the text.
		if (mbOutsideText)
		{
			mszParserPos = mszStartOfText;
			miColumn = 0;
			PassPosition();
			return TRITRUE;
		}

		//Get the current character.
		cCurrent = mszParserPos[0];

		//If we get find an end of line character we've gone to far, go right again.
		if (cCurrent == '\n')
		{
			StepRight();
			PassPosition();
			return TRITRUE;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::FindEndOfLine(void)
{
	char	cCurrent;

	PushPosition();

	//If we're off the end of the file we can't go to the end of the line.
	if (mbOutsideText)
	{
		PopPosition();
		SetErrorEndOfFile();
		return TRIERROR;
	}

	cCurrent = 0;
	for (;;)
	{
		//If we have no more text then ... blah, blah, blah
		if (mbOutsideText)
		{
			mszParserPos = mszEndOfText;
			miColumn--;  //This might work.
			PassPosition();
			return TRITRUE;
		}

		//If we get find an end of line character we've gone to far, go right again.
		cCurrent = mszParserPos[0];
		if (cCurrent == '\n')
		{
			PassPosition();
			return TRITRUE;
		}

		StepRight();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::FindWhitespace(void)
{
	char	cCurrent;
	bool	bStartOfComment;

	bStartOfComment = false;
	for (;;)
	{
		if (mbOutsideText)
		{
			return TRIFALSE;
		}

		cCurrent = mszParserPos[0];
		if (IsWhitespace(cCurrent))
		{
			return TRITRUE;
		}
		if (bStartOfComment)
		{
			if ((cCurrent == '/') || (cCurrent == '*'))
			{
				StepLeft();
				return TRITRUE;
			}
		}
		if (cCurrent == '/')
		{
			bStartOfComment = true;
		}
		else
		{
			bStartOfComment = false;
		}
		StepRight();
	}
}


// ----------------------- Helper Functions ------------------------------
//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetHFExactIdentifierAndInteger(char* szIdentifier, int64* piInt)
{
	ETristate	tReturn;

	PushPosition();

	tReturn = GetExactIdentifier(szIdentifier);
	if ((tReturn == TRIERROR) || (tReturn == TRIFALSE))
	{
		PopPosition();
		return tReturn;
	}
	tReturn = GetInteger(piInt);
	if ((tReturn == TRIERROR) || (tReturn == TRIFALSE))
	{
		PopPosition();
		return tReturn;
	}

	PassPosition();
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetHFExactIdentifierAndString(char* szIdentifier, char* szString, size uiSize)
{
	ETristate	tReturn;

	PushPosition();

	tReturn = GetExactIdentifier(szIdentifier);
	if ((tReturn == TRIERROR) || (tReturn == TRIFALSE))
	{
		PopPosition();
		return tReturn;
	}
	tReturn = GetString(szString, uiSize);
	if ((tReturn == TRIERROR) || (tReturn == TRIFALSE))
	{
		PopPosition();
		return tReturn;
	}

	PassPosition();
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetHFOpeningQuote(char* pcDestQuoteType)
{
	ETristate	tSingle;
	ETristate	tDouble;

	tDouble = TRIFALSE;
	tSingle = GetExactCharacter('\'');
	ReturnOnError(tSingle);
	if (tSingle == TRIFALSE)
	{
		tDouble = GetExactCharacter('"');
		ReturnErrorOnErrorAndFalse(tDouble);
		*pcDestQuoteType = '"';
		return TRITRUE;
	}
	else
	{
		*pcDestQuoteType = '\'';
		return TRITRUE;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetHFClosingQuote(char cQuoteType)
{
	ETristate	tResult;

	tResult = GetExactCharacter(cQuoteType);
	ReturnErrorOnErrorAndFalse(tResult);
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::ReadLine(CTextParser* pcLine)
{
	const char*	szStart;
	const char*	szEnd;

	pcLine->Init();
	ReturnErrorOnErrorAndFalse(FindStartOfLine());
	szStart = mszParserPos;
	ReturnErrorOnErrorAndFalse(FindEndOfLine());
	szEnd = mszParserPos;

	SkipNewLine();
	if (mbOutsideText)
	{
		szEnd++;
	}

	pcLine->Init(szStart, (size)(szEnd - szStart));
	pcLine->mbAnnotated = mbAnnotated;
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextParser::PushPosition(void)
{
	STextPosition*	psTextPosition;

	psTextPosition = masPositions.Push();
	psTextPosition->Init(mszParserPos, miLine, miColumn);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextParser::PopPosition(void)
{
	STextPosition	sTextPosition;

	masPositions.Pop(&sTextPosition);
	miLine = sTextPosition.iLine;
	miColumn = sTextPosition.iColumn;
	mszParserPos = sTextPosition.szPos;
	TestEnd();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextParser::PassPosition(void)
{
	masPositions.Pop();
	TestEnd();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextParser::PassPositions(size iNum)
{
	if (iNum == 0)
	{
		return;
	}
	masPositions.RemoveRange(masPositions.NumElements()-iNum, masPositions.NumElements());
	TestEnd();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextParser::PopPositions(size iNum)
{
	STextPosition*	psTextPosition;

	psTextPosition = masPositions.Get(masPositions.NumElements()-iNum - 0);
	miLine = psTextPosition->iLine;
	miColumn = psTextPosition->iColumn;
	mszParserPos = psTextPosition->szPos;
	TestEnd();

	masPositions.RemoveRange(masPositions.NumElements() - iNum, masPositions.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextParser::LastPosition(void)
{
	STextPosition* psTextPosition;

	psTextPosition = masPositions.Tail();
	miLine = psTextPosition->iLine;
	miColumn = psTextPosition->iColumn;
	mszParserPos = psTextPosition->szPos;
	TestEnd();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
STextPosition* CTextParser::GetPosition(STextPosition* psPosition)
{
	psPosition->Init(mszParserPos, miLine, miColumn);
	return psPosition;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextParser::SetPosition(STextPosition* psPosition)
{
	miLine = psPosition->iLine;
	miColumn = psPosition->iColumn;
	mszParserPos = psPosition->szPos;
	TestEnd();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CTextParser::Line(void)
{
	return miLine;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CTextParser::Column(void)
{
	return miColumn;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CTextParser::Length(void) const
{
	return (lsize)(mszEndOfText - mszStartOfText) + 1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CTextParser::RemainingLength(void)
{
	return (lsize)(mszEndOfText - mszParserPos) + 1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CTextParser::UsedLength(void)
{
	return (lsize)(mszParserPos - mszStartOfText);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CTextParser::SearchLength(void)
{
	//Line feeds are only looked for before the last character.
	return (Length() > 0) ? Length() - 1 : 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextParser::SetErrorEndOfFile(void)
{
	meError = TPE_EndOfFile;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextParser::SetErrorSyntaxError(void)
{
	meError = TPE_SyntaxError;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextParser::AppendError(CChars* pszDest)
{
	pszDest->Append("parser error [");
	if (meError == TPE_NotSet)
	{
		pszDest->Append("Not Set");
	}
	else if (meError == TPE_EndOfFile)
	{
		pszDest->Append("End of File");
	}
	else if (meError == TPE_SyntaxError)
	{
		pszDest->Append("Syntax Error");
	}
	pszDest->Append("]");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CTextParser::Text(void)
{
	return mszStartOfText;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextParser::PrintPosition(CChars* pszDest)
{
	lsize	iSearchLength;
	lsize	iPreviousLineEnd;
	lsize	iLineEnd;

	iSearchLength = SearchLength();
	iPreviousLineEnd = FindLineFeedBefore(mszStartOfText, iSearchLength, UsedLength());

	iLineEnd = FindLineFeedFrom(mszStartOfText, iSearchLength, UsedLength());

	if (iPreviousLineEnd == ARRAY_LARGE_ELEMENT_NOT_FOUND && iLineEnd == ARRAY_LARGE_ELEMENT_NOT_FOUND)
	{
		PrintPositionSingleLineParser(pszDest);
	}
	else
	{
		PrintPositionMultilineParser(pszDest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextParser::PrintPositionSingleLineParser(CChars* pszDest)
{
	lsize				iBefore;

	pszDest->Append(mszStartOfText, (size)Length());
	iBefore = UsedLength();
	pszDest->AppendNewLine();
	pszDest->Append(' ', (size)iBefore);
	pszDest->Append('^');
	pszDest->AppendNewLine();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextParser::PrintPositionMultilineParser(CChars* pszDest)
{
	CChars				szParserLine;
	lsize				iSearchLength;
	lsize				iPreviousLineEnd;
	lsize				iLineEnd;
	lsize				iParserPos;
	CChars				szLine;

	iSearchLength = SearchLength();
	iPreviousLineEnd = FindLineFeedBefore(mszStartOfText, iSearchLength, UsedLength());

	iLineEnd = FindLineFeedFrom(mszStartOfText, iSearchLength, UsedLength());

	if (iPreviousLineEnd == ARRAY_LARGE_ELEMENT_NOT_FOUND)
	{
		iPreviousLineEnd = 0;
	}
	if (iLineEnd == ARRAY_LARGE_ELEMENT_NOT_FOUND)
	{
		iLineEnd = Length();
	}

	iParserPos = UsedLength();

	szParserLine.Init(&mszStartOfText[iPreviousLineEnd], 0, (size)(iLineEnd + 1 - iPreviousLineEnd));
	szParserLine.Replace("\n", " ");
	szParserLine.Replace("\r", "");

	szLine.Init();
	szLine.Append('[');
	szLine.Append(miLine + 1);
	szLine.Append("]: ");

	pszDest->Append(szLine);
	pszDest->Append(szParserLine);
	pszDest->AppendNewLine();
	pszDest->Append(' ', szLine.Length());
	pszDest->Append(' ', (size)(iParserPos - iPreviousLineEnd));
	pszDest->Append('^');
	pszDest->AppendNewLine();

	szLine.Kill();
	szParserLine.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTextParser::IsOutside(void) const
{
	return mbOutsideText;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char CTextParser::Current(void)
{
	return mszParserPos[0];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char CTextParser::Current(int iIndex)
{
	return mszParserPos[iIndex];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CTextParser::Position(void)
{
	return mszParserPos;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CTextParser::Position(int iIndex)
{
	return &mszParserPos[iIndex];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CTextParser::Start(void)
{
	return mszStartOfText;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CTextParser::End(void)
{
	return mszEndOfText;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextParser::Dump(void)
{
	CChars	sz;

	sz.Init();
	PrintPosition(&sz);
	sz.DumpKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate ParseInteger(int64* pi, char* szText)
{
	CTextParser	cTextParser;
	ETristate	tResult;

	cTextParser.Init(szText);
	tResult = cTextParser.GetInteger(pi);
	cTextParser.Kill();

	return tResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate ParseFloat(double* pf, char* szText)
{
	CTextParser		cTextParser;
	ETristate		tResult;
	double			f;
	int64			iExponent;
	uint16			iTemp;
	double			fTen;

	cTextParser.Init(szText);
	tResult = cTextParser.GetFloat(&f);
	if (tResult == TRITRUE)
	{
		tResult = cTextParser.GetExactCaseInsensitiveCharacter('e', false);
		if (tResult == TRITRUE)
		{
			tResult = cTextParser.GetInteger(&iExponent, &iTemp, false);
			if (tResult == TRITRUE)
			{
				fTen = 10.0;
				*pf = pow(fTen, (double)iExponent) * f;
			}
			else
			{
				tResult = TRIFALSE;
			}
		}
		else
		{
			*pf = f;
			tResult = TRITRUE;
		}
	}
	else
	{
		tResult = TRIFALSE;
	}
	cTextParser.Kill();

	return tResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetCharacterLiteral(uint16* pc, bool bAllowUTF16, uint16* puiCharacterWidth, bool bSkipWhitespace)
{
	ETristate	tResult;
	uint16		iWidth;
	uint16		ui;

	PushPosition();

	if (bSkipWhitespace)
	{
		SkipWhitespace();
	}

	tResult = GetExactCharacter('\'', false);
	if (tResult == TRITRUE)
	{
		tResult = GetCharacterLiteral(&ui, bAllowUTF16, &iWidth);
		if (tResult == TRITRUE)
		{
			tResult = GetExactCharacter('\'', false);
			if (tResult == TRITRUE)
			{
				PassPosition();
				SafeAssign(puiCharacterWidth, iWidth);
				SafeAssign(pc, ui);
				return TRITRUE;
			}
			else if (tResult == TRIFALSE)
			{
				PopPosition();
				return TRIFALSE;
			}
			else
			{
				PassPosition();
				return TRIERROR;
			}
		}
		else if (tResult == TRIFALSE)
		{
			PopPosition();
			return TRIFALSE;
		}
		else
		{
			PassPosition();
			return TRIERROR;
		}
	}
	else if (tResult == TRIFALSE)
	{
		PopPosition();
		return TRIFALSE;
	}
	else
	{
		PassPosition();
		return TRIERROR;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Reads digits in uiBase up to uiMaxDigits of them, leaving any after that
// for whatever is read next.  Their number must fit 16 bits.
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetDigitsUpTo(uint16* pui, uint16* puiNumDigits, uint16 uiMaxDigits, uint16 uiBase)
{
	uint16		uiDigit;
	uint16		uiNumDigits;

	*pui = 0;
	for (uiNumDigits = 0; (uiNumDigits < uiMaxDigits) && !mbOutsideText; uiNumDigits++)
	{
		if (GetDigit(&uiDigit, uiBase) != TRITRUE)
		{
			break;
		}
		*pui = *pui * uiBase + uiDigit;
	}
	*puiNumDigits = uiNumDigits;
	return (uiNumDigits > 0) ? TRITRUE : TRIFALSE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetCharacterLiteral(uint16* pc, bool bAllowUTF16, uint16* puiCharacterWidth)
{
	ETristate	tResult;
	char		c;
	char		cEscape;
	uint16		iWidth;
	uint16		ui;
	uint64		ulli;
	uint16		iNumDigits;

	tResult = GetCharacter(&c);
	if (tResult == TRITRUE)
	{
		if (c == '\\')
		{
			tResult = GetCharacter(&c);
			if (tResult == TRITRUE)
			{
				cEscape = ::GetEscapeCode(c);
				if (cEscape != '@' && cEscape != 0)
				{
					ui = cEscape;
					iWidth = 1;
				}
				else if (IsDigit(c, 8))
				{
					StepLeft();
					tResult = GetDigitsUpTo(&ui, &iNumDigits, 3, 8);
					if (tResult == TRITRUE)
					{
						if (ui < 0x100)
						{
							iWidth = 1;
						}
						else
						{
							return TRIERROR;
						}
					}
					else
					{
						return TRIERROR;
					}
				}
				else if (c == 'x')
				{
					tResult = GetDigits(&ulli, NULL, &iNumDigits, false, false, 16, NUMBER_SEPARATOR_NONE);
					if (tResult == TRITRUE)
					{
						ui = (uint16)ulli;
						if (ulli < 0x100)
						{
							iWidth = 1;
						}
						else if (ulli < 0x10000)
						{
							iWidth = 2;
						}
						else
						{
							return TRIERROR;
						}
					}
					else if (tResult == TRIFALSE)
					{
						return TRIFALSE;
					}
					else
					{
						return TRIERROR;
					}
				}
				else if (c == 'u')
				{
					tResult = GetDigitsUpTo(&ui, &iNumDigits, 4, 16);
					if (tResult == TRITRUE)
					{
						if (iNumDigits == 4)
						{
							iWidth = 2;
						}
						else
						{
							return TRIERROR;
						}
					}
					else if (tResult == TRIFALSE)
					{
						return TRIFALSE;
					}
					else
					{
						return TRIERROR;
					}
				}
				else if ((cEscape == '@') && (c == '\n'))
				{
					return TRIGNORED;
				}
				else
				{
					return TRIERROR;
				}

				*puiCharacterWidth = iWidth;
				*pc = ui;
				return tResult;
			}
			else
			{
				return tResult;
			}
		}
		else
		{
			ui = c;
			iWidth = 1;
		}

		*puiCharacterWidth = iWidth;
		*pc = ui;
		return tResult;
	}
	else
	{
		return TRIERROR;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTextParser::GetStringLiteral(void* pvDest, size uiDestByteLength, bool bAllowUTF16, size* piCharacterCount, uint16* puiCharacterWidth, bool bSkipWhitespace)
{
	ETristate	tResult;
	uint16		iWidth;
	uint16		ui;
	size		iPosition;
	uint16		iOldWidth;

	PushPosition();

	if (bSkipWhitespace)
	{
		SkipWhitespace();
	}

	tResult = GetExactCharacter('"', false);
	iOldWidth = 0;
	if (tResult == TRITRUE)
	{
		iPosition = 0;
		for (;;)
		{
			tResult = GetExactCharacter('"', false);
			if (tResult == TRITRUE)
			{
				if ((iOldWidth == 1) || (iOldWidth == 0))
				{
					((char*)(pvDest))[iPosition] = '\0';
					iOldWidth = 1;
				}
				else if (iOldWidth == 2)
				{
					((uint16*)(pvDest))[iPosition] = 0;
				}
				SafeAssign(piCharacterCount, iPosition);
				SafeAssign(puiCharacterWidth, iOldWidth);

				PassPosition();
				return TRITRUE;
			}
			else if (tResult == TRIERROR)
			{
				PassPosition();
				return TRIERROR;
			}

			tResult = GetCharacterLiteral(&ui, bAllowUTF16, &iWidth);
			if (tResult == TRITRUE)
			{
				iOldWidth = ChangeWidth(iWidth, iOldWidth, pvDest, uiDestByteLength, iPosition);
				if ((iOldWidth == 0) || (iOldWidth == 0xffff) || (uiDestByteLength / iOldWidth < iPosition + 2))
				{
					//No room for the character and the zero after it.
					PopPosition();
					return TRIERROR;
				}

				if (iOldWidth == 1)
				{
					((char*)(pvDest))[iPosition] = (char)ui;
				}
				else if (iOldWidth == 2)
				{
					((uint16*)(pvDest))[iPosition] = ui;
				}

				iPosition++;
			}
			else if (tResult == TRIFALSE)
			{
				PopPosition();
				return TRIFALSE;
			}
			else
			{
				PassPosition();
				return TRIERROR;
			}
		}
	}
	else if (tResult == TRIFALSE)
	{
		PopPosition();
		return TRIFALSE;
	}
	else
	{
		PassPosition();
		return TRIERROR;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CTextParser::ChangeWidth(uint16 uiWidth, uint16 uiOldWidth, void* pvDest, size uiDestByteLength, size iLength)
{
	size	i;
	size	iByte;
	char	c;

	if (uiWidth == uiOldWidth)
	{
		return uiWidth;
	}

	if (iLength == 0)
	{
		return uiWidth;
	}

	if ((uiOldWidth == 1) && (uiWidth == 2))
	{
		if ((iLength * 2) > uiDestByteLength)
		{
			return 0;
		}

		if (iLength != 0)
		{
			i = iLength;
			do
			{
				i--;
				iByte = i * 2;
				c = ((char*)pvDest)[i];
				((char*)pvDest)[iByte + 1] = '\0';
				((char*)pvDest)[iByte] = c;
			}
			while (i != 0);
		}

		return uiWidth;
	}
	else if ((uiOldWidth == 2) && (uiWidth == 1))
	{
		return uiOldWidth;
	}
	else
	{
		gcLogger.Error2(__METHOD__, " Cannot convert string with character width [", IntToString(uiOldWidth), "] to new character width [", IntToString(uiWidth), "].", NULL);
		return 0xffff;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextParser::GetLineLocationMarkerString(CChars* pszDest)
{
	STextPosition		sState;
	ETristate			tResult;
	const char*			szStartOfLine;
	const char*			szEndOfLine;
	CChars				szMarker;

	GetPosition(&sState);

	tResult = FindStartOfLine();
	if (tResult != TRITRUE)
	{
		pszDest->Append("!! Could not find start of line at parser position [");
		pszDest->Append((ptrdiff)(sState.szPos - mszStartOfText));
		pszDest->Append("] !!");
		return;
	}
	szStartOfLine = mszParserPos;

	//A byte order mark isn't part of the first line (SkipUTF8BOM): leave it out, or the marker is three columns right.
	if ((szStartOfLine == mszStartOfText) && (sState.szPos >= &mszStartOfText[3]) && (szStartOfLine[0] == '\xEF') && (szStartOfLine[1] == '\xBB') && (szStartOfLine[2] == '\xBF'))
	{
		szStartOfLine = &szStartOfLine[3];
	}

	SetPosition(&sState);

	tResult = FindEndOfLine();
	if (tResult != TRITRUE)
	{
		pszDest->Append("!! Could not find end of line at parser position [");
		pszDest->Append((ptrdiff)(sState.szPos - mszStartOfText));
		pszDest->Append("] !!");
		return;
	}
	szEndOfLine = mszParserPos;

	SetPosition(&sState);

	pszDest->AppendSubString(szStartOfLine, szEndOfLine);
	pszDest->AppendNewLine();

	szMarker.Init();
	szMarker.AppendSubString(szStartOfLine, mszParserPos);
	szMarker.ReplaceNonTabsWithSpace();
	pszDest->Append(szMarker);
	szMarker.Kill();
	pszDest->Append('^');
}

