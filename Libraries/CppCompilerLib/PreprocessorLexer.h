/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2022 Andrew Paterson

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
#ifndef __PREPROCESSOR_LEXER_H__
#define __PREPROCESSOR_LEXER_H__
#include "BaseLib/Define.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ExternalString.h"
#include "SourceFile.h"
#include "DirectiveMap.h"
#include "PPDirective.h"
#include "PPToken.h"
#include "PPLine.h"
#include "PPText.h"
#include "PPTokenMemory.h"
#include "PPComment.h"


#define TOKENS_CHUNK_SIZE_TOKENISER	32


class CPPConditional;


//Reads a file's text into its lines and directives (TokeniseIntoBlockSets), or a macro's replacement text
//(TokeniseDefine), and each line into the tokeniser's tokens (TokeniseLine): one lexer, with its place in the text
//(line, column, the comments it has passed) and the token it is reading.
//Design page: Docs/compiler/design/front-end.md
class CPreprocessorLexer
{
protected:
	//The text and the place in it.
	const char*				mszStartOfText;
	const char*				mszParserPos;
	const char*				mszEndOfText;
	bool					mbEndOfFile;
	int						miLine;
	int						miColumn;
	char*					mszFileName;
	CArrayPPComments*		mpacComments;		//Where a file's comments go (SetComments)...
	CArrayPPComments*		mpacCollecting;		//...while it is read; NULL for a macro's text.

	//The file's directives.
	CDirectiveMap			mcDirectives;
	CPPConditional*			mpcPrev;

	//The line being read.
	CPPTokenList*			mpcTokenHolder;
	const char*				mszWhitespaceStart;
	const char*				mszIdentifierStart;
	const char*				mszDecorationStart;
	const char*				mszDoubleQuoteStart;
	const char*				mszSingleQuoteStart;
	const char*				mszHashStart;
	size					muiHashes;			//# and %: in the hashes from mszHashStart.
	const char*				mszNumberStart;
	bool					mbOnlyWhitespace;
	CPPTokenMemory*			mpcTokens;
	bool					mbContainsLineContinuers;
	bool					mbContainsUniversalNames;	//The token being read has \u or \U names in it, outside a literal.
	int						miStartLine;
	int						miStartColumn;

public:
	void					Init(char* szFileName);
	void					SetComments(CArrayPPComments* pacComments);
	void					Kill(void);

	bool					TokeniseIntoBlockSets(CPPBlockSetArray* pacBlockSets, CPPTokenMemory* pcTokenMemory, const char* szPos, int iLength);
	void					TokeniseDefine(CPPTokenList* pcHolder, char* sz, CPPTokenMemory* pcTokens);

protected:
	//Lines and directives.
	EPreprocessorDirective	GetDirective(void);
	CPPDirective*			TokeniseDirective(CPPTokenMemory* pcTokens, EPreprocessorDirective eDirective, int iBlock, int iIndex);
	CPPLine*				Line(CPPTokenMemory* pcTokens);
	CPPDirective*			TokeniseHashInclude(CPPTokenMemory* pcTokens);
	CPPDirective*			TokeniseHashConditional(CPPTokenMemory* pcTokens, EPreprocessorDirective eDirective, int iBlock, int iIndex);
	CPPDirective*			TokeniseHashPlain(CPPTokenMemory* pcTokens, EPreprocessorDirective eDirective);
	void					NextConditional(CPPConditional* pcCurrent);

	//A line's tokens.
	void					TokeniseLine(CPPTokenList* pcLinesTokens, CPPTokenMemory* pcTokens);
	void					BeginLine(CPPTokenList* pcLinesTokens, CPPTokenMemory* pcTokens);
	void					ReadLine(void);
	bool					PossibleComment(void);
	void					Quote(const char** pszStart, bool bInOther);
	void					EndQuoted(const char** pszStart, bool bString);
	void					IdentifierCharacter(void);
	bool					IsDigitSeparator(void) const;
	bool					IsPPNumberContinuation(void) const;
	bool					IsPPNumberStart(void) const;
	void					AddRelevantToken(void);
	CPPText*				AddText(EPreprocessorText eType, const char* szStart, const char* szEndExclusive);
	void					NullAll(void);
	bool					IsDigraphHash(void);
	void					MarkStart(void);
	void					Respell(CChars* psz, const char* szStart, const char* szEnd);

	//The place in the text.
	void					StartText(const char* szStart, const char* szEnd);
	void					AddComment(const char* szStart);
	void					StepRight(void);
	void					StepRight(int iDist);
	void					StepLeft(void);
	void					SkipWhitespace(void);
	void					TestEnd(void);
	bool					IsWhitespace(void) const;
	void					SkipCStyleComment(void);
	void					SkipCPPStyleComment(void);
	bool					IsFirstIdentifier(void) const;
	bool					IsDigit(void) const;
	void					SkipNewLine(void);
	int						CalculateColumn(void);
	void					BackupNewLine(void);
	bool					IsNewLine(void) const;
	const char*				GetPos(void) const;
	const char*				GetEnd(void) const;

public:
	void					Dump(void);
};


#endif // !__PREPROCESSOR_LEXER_H__

