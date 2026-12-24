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
#ifndef __TEXT_PARSER_H__
#define __TEXT_PARSER_H__
#include "ErrorTypes.h"
#include "Number.h"
#include "TextParserConfig.h"
#include "TextParserParameters.h"


//Design page: Docs/libraries/baselib/parsers-and-markup.md
//The saved positions (PushPosition) are few and pushed and popped all the time: room for this many is kept, so
//that neither allocates (an array's own chunks start at one and are given back as it shrinks).
#define TEXT_PARSER_POSITIONS_CHUNK	16


//Walks a text in memory, reading what a parser asks for and keeping its place.
//Facility: Text
class CTextParser
{
public:
	const char*			mszStartOfText;
	lsize				miTextLen;
	const char*			mszParserPos;
	const char*			mszEndOfText;  //Is inclusive (ie: mszEndOfText == the last character in the parser).
	bool				mbCaseSensitive;
	bool				mbOutsideText;
	CArrayTextPosition	masPositions;
	lsize				miLine;
	lsize				miColumn;
	bool				mbAnnotated;
	ETextParseError		meError;
	STextParserConfig	msConfig;

	bool			Init(const char* szText, lsize iTextLen);
	bool			Init(const char* szText);
	bool			Init(CChars* pszText);
	bool			Init(void);
	bool			Init(const char* szText, STextParserConfig* psConfig);
	bool			Init(const char* szText, lsize iTextLen, STextParserConfig* psConfig);
	void			Kill(void);
	bool			IsEmpty(void) const;

	void			SetStringParser(TextParserParseString fParseString);
	void			SetIdentifierParser(TextParserParseIdentifier fParseIdentifier);
	void			SetExactIdentifierParser(TextParserParseExactIdentifier fParseExactIdentifier);

	//These functions do not set errors...
	void			StepRight(void);
	void			StepLeft(void);
	void			TestEnd(void);
	void			SkipWhitespace(void);
	void			SkipNewLine(void);
	void			Restart(void);
	void			SaveState(SParseState* psTextPosition);
	void			LoadState(SParseState* psTextPosition);
	void			PushPosition(void);
	void			PopPosition(void);
	void			PassPosition(void);
	bool			IsWhitespace(char cCurrent);
	void			PassPositions(size iNum);
	void			PopPositions(size iNum);
	void			LastPosition(void);
	STextPosition*	GetPosition(STextPosition* psPosition);
	void			SetPosition(STextPosition* psPosition);

	lsize			Line(void);
	lsize			Column(void);
	lsize			Length(void) const;
	lsize			RemainingLength(void);
	lsize			UsedLength(void);
	lsize			SearchLength(void);

	ETristate		GetExactCharacter(char c, bool bSkipWhitespace = true);
	ETristate		GetExactCaseInsensitiveCharacter(char c, bool bSkipWhitespace = true);
	ETristate		GetEnumeratedCharacter(char* szCharacters, char* c, bool bSkipWhitespace = true);
	ETristate		GetCharacter(char* pc);
	ETristate		GetEscapeCode(char* c);

	ETristate		GetExactIdentifier(const char* szIdentifier, bool bSkipWhitespace = true);
	ETristate		GetIdentifier(char* szIdentifier, size uiSize, size* piLength = NULL, bool bSkipWhitespace = true);
	ETristate		GetString(char* szString, size uiSize, size* piLength = NULL, bool bSkipWhitespace = true);
	ETristate		GetExactCharacterSequence(const char* szSequence, bool bSkipWhitespace = true);
	ETristate		GetLongestIdentifier(const char* const* aszNames, size uiNumNames, size* puiIndex, bool bSkipWhitespace = true);
	ETristate		GetLongestCharacterSequence(const char* const* aszNames, size uiNumNames, size* puiIndex, bool bSkipWhitespace = true);
	ETristate		GetExactCaseInsensitiveCharacterSequence(const char* szSequence, bool bSkipWhitespace = true);

	ETristate		GetDigit(uint16* pi, uint16 uiBase = 10);
	ETristate		GetSign(int16* pi);
	ETristate		GetDigits(uint64* pulli, int16* piSign, uint16* puiNumDigits, bool bSkipWhitespace = true, bool bTestSign = true, uint16 uiBase = 10, uint16 uiAllowedSeparator = NUMBER_SEPARATOR_NONE);
	ETristate		GetInteger(uint64* pulli, int16* piSign, uint16* puiNumDigits = NULL, bool bSkipWhitespace = true);
	ETristate		GetInteger(int64* pi, uint16* puiNumDigits = NULL, bool bSkipWhitespace = true);
	ETristate		GetInteger(uint32* pui, int16* piSign, uint16* puiNumDigits = NULL, bool bSkipWhitespace = true);
	ETristate		GetInteger(int32* pi, uint16* puiNumDigits = NULL, bool bSkipWhitespace = true);
	ETristate		GetHexadecimal(uint64* pulli, uint16* puiNumDigits = NULL, bool bSkipWhitespace = true);
	ETristate		GetHexadecimalPart(uint64* pulli, uint16* puiNumDigits, uint16 uiMaxDigits = 16);
	ETristate		GetOctal(uint64* pulli, uint16* puiNumDigits = NULL, bool bSkipWhitespace = true);
	ETristate		GetFloat(float* pf, bool bSkipWhitespace = true);
	ETristate		GetFloat(double* pf, bool bSkipWhitespace = true);
	ETristate		GetFloatWithExponent(float* pf, bool bSkipWhitespace = true);
	ETristate		GetFloatWithExponent(double* pf, bool bSkipWhitespace = true);
	ETristate		GetNumber(CNumber* pcNumber, bool bSkipWhitespace = true);
	ETristate		GetNumber(CNumber* pcNumber, int16 iMaxWholeNumbers, int16 iMaxDecimals, bool bSkipWhitespace = true);
	ETristate		GetIntegerLiteral(uint64* pulli, uint16 uiAllowedPrefix, uint16* puiBase, uint16 uiAllowedSuffix, uint16* puiSuffix, uint16 uiAllowedSeparator, uint16* puiNumDigits, bool bSkipWhitespace);
	ETristate		GetCharacterLiteral(uint16* pc, bool bAllowUTF16, uint16* puiCharacterWidth, bool bSkipWhitespace);
	ETristate		GetStringLiteral(void* pvDest, size uiDestByteLength, bool bAllowUTF16, size* piCharacterCount, uint16* puiCharacterWidth, bool bSkipWhitespace);
	ETristate		GetFloatLiteral(float128* pldf, uint16 uiAllowedPrefix, uint16* puiBase, uint16 uiAllowedSuffix, uint16* puiSuffix, uint16 uiAllowedExponent, uint16* puiExponent, uint16 uiAllowedSeparator, uint16* puiNumWholeDigits, uint16* puiNumDecimalDigits, uint16* puiNumExponentDigits, bool bSkipWhitespace);

	//Non linear functions.
	ETristate		FindExactIdentifier(char* szIdentifier);
	ETristate		FindExactCharacterSequence(const char* szSequence);
	ETristate		FindStartOfLine(void);
	ETristate		FindEndOfLine(void);
	ETristate		FindWhitespace(void);

	//Helper Functions.
	ETristate		GetHFExactIdentifierAndInteger(char* szIdentifier, int64* piInt);
	ETristate		GetHFExactIdentifierAndString(char* szIdentifier, char* szString, size uiSize);
	ETristate		GetHFOpeningQuote(char* pcDestQuoteType);
	ETristate		GetHFClosingQuote(char cQuoteType);
	ETristate		ReadLine(CTextParser* pcLine);
	ETristate		GetDebugCharacterSequence(char* szSequence);
	ETristate		SkipUTF8BOM(void);

	void			SetErrorEndOfFile(void);
	void			SetErrorSyntaxError(void);
	void			AppendError(CChars* pszDest);
	const char*		Text(void);

	void			PrintPosition(CChars* pszDest);
	void			PrintPositionSingleLineParser(CChars* pszDest);
	void			PrintPositionMultilineParser(CChars* pszDest);

	bool			IsOutside(void) const;
	char			Current(void);
	char			Current(int iIndex);
	const char*		Start(void);
	const char*		End(void);
	const char*		Position(void);
	const char*		Position(int iIndex);

	void			Dump(void);


	//Error Functions.
	void			GetLineLocationMarkerString(CChars* pszDest);

protected:
	//noinspection LongParameterList: the public GetDigits with one more answer, which only GetFloat asks for.
	ETristate	GetDigits(uint64* pulli, int16* piSign, uint16* puiNumDigits, uint16* puiNumDropped, bool bSkipWhitespace, bool bTestSign, uint16 uiBase, uint16 uiAllowedSeparator);
	ETristate	ReadInto(TextParserParseString fParse, char* szDest, size uiSize, size* piLength, bool bSkipWhitespace);
	ETristate	GetLongest(const char* const* aszNames, size uiNumNames, size* puiIndex, bool bSkipWhitespace, bool bIdentifier);
	ETristate	GetSingleInteger(char cCurrent, uint64* pulli, uint16* puiBase, uint16* puiNumDigits);
	uint16		GetDigit(char cCurrent, uint16 uiBase);
	bool		IsDigit(char cCurrent, uint16 uiBase);
	ETristate	GetIntegerSuffix(uint16* puiSuffix, uint16 uiAllowedSuffix);
	ETristate	GetIntegerSeparator(uint16 uiAllowedSeparator);
	ETristate	GetDigitsUpTo(uint16* pui, uint16* puiNumDigits, uint16 uiMaxDigits, uint16 uiBase);
	ETristate	GetCharacterLiteral(uint16* pc, bool bAllowUTF16, uint16* puiCharacterWidth);
	uint16		ChangeWidth(uint16 uiWidth, uint16 uiOldWidth, void* pvDest, size uiDestByteLength, size iLength);
	ETristate	GetFloatSuffix(uint16* puiSuffix, uint16 uiAllowedSuffix);
	float128	MakeLongDouble(uint16 uiBase, uint64 ulliWholeNumber, uint16 uiNumDroppedDigits, uint64 ulliDecimalNumber, uint16 uiNumDecimalDigits, int64 lliExponentNumber);
};


ETristate ParseInteger(int64* pi, char* szText);
ETristate ParseFloat(double* pf, char* szText);


#endif // __TEXT_PARSER_H__

