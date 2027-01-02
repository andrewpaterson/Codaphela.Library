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
#ifndef __PREPROCESSED_TOKENS_H__
#define __PREPROCESSED_TOKENS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/MemoryStackExtended.h"
#include "BaseLib/Chars.h"
#include "BaseLib/ExternalString.h"


enum EPreprocessedTokenKind
{
	PTK_Identifier,
	PTK_Number,
	PTK_Character,
	PTK_String,
	PTK_Punctuator,
	PTK_Other,

	//Only used while expanding macros.
	PTK_Placemarker,
};


//The token was preceded by whitespace.
#define PTF_LEADING_SPACE	0x01

//The token was the first on its source line.
#define PTF_START_OF_LINE	0x02

//The token names a macro that must never be expanded (it was found inside that macro's own expansion).
#define PTF_NO_EXPAND		0x04

//In a macro body: the '##' operator (as opposed to a '##' made by pasting).
#define PTF_PASTE			0x08

//In a macro body: the '#' operator.
#define PTF_STRINGIFY		0x10

//szText is in the CPreprocessedTokens' strings, not in a source file.
#define PTF_OUTPUT_TEXT		0x20


class CSourceFile;


//A preprocessing token after macro expansion.  The spelling location is where its characters are: in the source,
//in a #define, or NULL for tokens the preprocessor made (by pasting, stringifying or __LINE__).
struct SPreprocessedToken
{
	const char*		szText;
	uint32			uiLength;
	uint8			uiKind;
	uint8			uiFlags;
	int16			iParameter;		//In a macro body, the parameter this token names, otherwise -1.
	//noinspection LockConsistency: each unit's tokens are its own; a macro's are copied before they are changed.
	CSourceFile*	pcFile;
	//noinspection LockConsistency: as pcFile.
	int32			iLine;			//0 based.
	//noinspection LockConsistency: as pcFile.
	int32			iColumn;		//0 based.
	int32			iExpansion;		//Index of the macro expansion that made this token, -1 if it came from the source text.

	void	Init(EPreprocessedTokenKind eKind, const char* szText, size uiLength, CSourceFile* pcFile, int iLine, int iColumn);
	bool	Is(char* szText);
	bool	IsPunctuator(char* szText);
	bool	IsIdentifier(void) const;
	bool	HasLeadingSpace(void) const;
	bool	IsStartOfLine(void) const;
	void	Append(CChars* psz);
};


typedef CArrayTemplate<SPreprocessedToken>	CArrayPreprocessedTokens;


//One expansion of a macro.  The tokens it made refer to it by index.
struct SMacroExpansion
{
	const char*		szName;			//Not NULL terminated.
	uint32			uiNameLength;
	CSourceFile*	pcFile;			//Where the macro name was (its spelling location).
	int32			iLine;
	int32			iColumn;
	int32			iParent;		//The expansion the macro name came from, -1 if it was in the source text.
};


typedef CArrayTemplate<SMacroExpansion>	CArrayMacroExpansions;


//What a place a macro's name is written at is.
enum EMacroPlaceKind
{
	MPK_Definition,		//The name a #define defines.
	MPK_Undefinition,	//The name an #undef names.
	MPK_Test,			//The name an #ifdef, an #ifndef or a defined() tests.
	MPK_Use,			//A name expanded, or a name a #define's replacement list has that is a macro then.
};


//A place a macro's name is written: what CCPPIndex makes macros' symbols from.  The macro is known by where its
//#define's name is (pcDefineFile NULL for one the configuration or the compiler defines, for a test of a name that
//isn't defined, and for an #undef, whose macro depends on the includer as a kept header doesn't): unlike a CDefine's
//ID that is the same in every unit.  A name made by ## pasting isn't written anywhere: its place is that of the macro
//use, written in the file, whose expansion made it (bPasted), and with no such use it has none (pcFile NULL).  Places
//in skipped groups aren't seen.
struct SMacroPlace
{
	const char*		szName;			//Not NULL terminated.
	uint32			uiNameLength;
	CSourceFile*	pcFile;
	int32			iLine;			//0 based.
	int32			iColumn;		//0 based.
	uint32			uiPlaceLength;	//The length of the name written at the place: uiNameLength unless bPasted.
	uint8			uiKind;			//EMacroPlaceKind.
	bool			bPasted;
	bool			bBody;			//A use an expansion rescanned, at a macro's body's token: gathered though the body's file was indexed.
	CSourceFile*	pcDefineFile;
	int32			iDefineLine;
	int32			iDefineColumn;
};


typedef CArrayTemplate<SMacroPlace>	CArrayMacroPlaces;


//Lines skipped by conditional compilation.
struct SInactiveRegion
{
	CSourceFile*	pcFile;
	int32			iStartLine;		//0 based, inclusive.
	int32			iEndLine;		//0 based, inclusive.
};


typedef CArrayTemplate<SInactiveRegion>	CArrayInactiveRegions;


//A line with a preprocessing directive.
struct SDirectiveLine
{
	CSourceFile*	pcFile;
	int32			iLine;			//0 based.
	bool			bActive;		//False if a conditional skipped it.
};


typedef CArrayTemplate<SDirectiveLine>	CArrayDirectiveLines;


//A #line: from iLine on in pcFile, errors are reported at the line plus iOffset, in szName if it isn't NULL.
struct SLineDirective
{
	CSourceFile*	pcFile;
	int32			iLine;			//0 based.
	int32			iOffset;
	const char*		szName;
};


typedef CArrayTemplate<SLineDirective>	CArrayLineDirectives;


//Where a unit's preprocessed tokens are allocated (CPreprocessedTokens::SetMallocators): a builder compiling unit after
//unit on a thread gives it allocators that keep their memory for the next unit (CCPP65UnitWorkspace).
struct SPreprocessedTokensMallocators
{
	CMallocator*	pcTokens;
	CMallocator*	pcExpansions;
	CMallocator*	pcInactiveRegions;
	CMallocator*	pcDirectiveLines;
};


class CCPPErrors;


//The output of the preprocessor for one translation unit.
class CPreprocessedTokens
{
protected:
	CArrayPreprocessedTokens			macTokens;
	CArrayMacroExpansions				macExpansions;
	CArrayInactiveRegions				macInactiveRegions;
	CArrayDirectiveLines				macDirectiveLines;
	CArrayLineDirectives				macLineDirectives;
	CArrayMacroPlaces					macMacroPlaces;
	CMemoryStackExtended				mcStrings;		//Spellings of tokens the preprocessor made.
	SPreprocessedTokensMallocators*		mpsMallocators;	//NULL for the system allocator.
	bool								mbFullPathErrors;	//Errors at its tokens name files by their full paths (SetFullPathErrors).

public:
	void					Init(void);
	void					Kill(void);
	void					Clear(void);
	void					SetMallocators(SPreprocessedTokensMallocators* psMallocators);
	void					SetFullPathErrors(bool bFullPaths);

	SPreprocessedToken*		Add(SPreprocessedToken* psToken);
	size					NumTokens(void) const;
	SPreprocessedToken*		Get(size iIndex);

	int						AddExpansion(const char* szName, size uiNameLength, CSourceFile* pcFile, int iLine, int iColumn, int iParent);
	size					NumExpansions(void) const;
	SMacroExpansion*		GetExpansion(size iIndex);

	void					AddMacroPlace(SMacroPlace* psPlace);
	size					NumMacroPlaces(void) const;
	SMacroPlace*			GetMacroPlace(size iIndex);

	void					AddInactiveLine(CSourceFile* pcFile, int iLine);
	void					AddInactiveLines(CSourceFile* pcFile, int iStartLine, int iEndLine);
	size					NumInactiveRegions(void) const;
	SInactiveRegion*		GetInactiveRegion(size iIndex);

	void					AddDirectiveLine(CSourceFile* pcFile, int iLine, bool bActive);
	size					NumDirectiveLines(void) const;
	SDirectiveLine*			GetDirectiveLine(size iIndex);

	void					AddLineDirective(CSourceFile* pcFile, int iLine, int iOffset, const char* szQuotedName);
	size					NumLineDirectives(void) const;
	SLineDirective*			GetLineDirective(size iIndex);
	void					ReportedPosition(CSourceFile* pcFile, const char** pszFile, int* piLine);
	void					AddError(CCPPErrors* pcErrors, SPreprocessedToken* psToken, int iToken, const char* szMessage, const char* szDetail, bool bFullPath = false);

	char*					AddString(const char* szText, size uiLength);

	uint64					GetHash(void);

	char*					Print(CChars* psz);
	void					Dump(void);

protected:
	void					InitArrays(void);
	void					KillArrays(void);
};


bool PreprocessedTokensNeedSpace(SPreprocessedToken* psLeft, SPreprocessedToken* psRight);


//Reads a directive's tokens one at a time (CCPPPreprocessor's directive handlers).
class CPreprocessedTokenCursor
{
protected:
	CArrayPreprocessedTokens*	mpacTokens;
	size						muiToken;

public:
	void				Init(CArrayPreprocessedTokens* pacTokens);
	SPreprocessedToken*	Peek(void);
	void				Next(void);
	size				GetPosition(void) const;
	void				SetPosition(size uiToken);
	bool				GetIdentifier(CExternalString* pcIdentifier);
	bool				GetExactIdentifier(const char* szIdentifier);
	bool				GetPunctuator(const char* szPunctuator);
	bool				GetTouchingPunctuator(const char* szPunctuator);
};


#endif // __PREPROCESSED_TOKENS_H__

