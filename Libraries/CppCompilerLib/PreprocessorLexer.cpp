/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2025 Andrew Paterson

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
#include <string.h>
#include "PreprocessorLexer.h"
#include "BaseLib/ErrorHandler.h"
#include "BaseLib/ExternalString.h"
#include "BaseLib/Chars.h"
#include "CPPNameCharacters.h"
#include "GeneralToken.h"
#include "PPText.h"
#include "PPTextWithSource.h"
#include "PPWhiteSpace.h"
#include "PPHashes.h"
#include "LiteralHelper.h"
#include "PPLine.h"
#include "PPConditional.h"
#include "PPInclude.h"
#include "PPDirective.h"
#include "PPBlockSet.h"
#include "PPBlockSetArray.h"
#include "PPTokenMemory.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CPreprocessorLexer::Init(char* szFileName)
{
	mszFileName = szFileName;
	mpacComments = NULL;
	mpacCollecting = NULL;

	mcDirectives.Init();
	mcDirectives.AddDirective("ifdef", PPD_ifdef);
	mcDirectives.AddDirective("ifndef", PPD_ifndef);
	mcDirectives.AddDirective("endif", PPD_endif);
	mcDirectives.AddDirective("else", PPD_else);
	mcDirectives.AddDirective("if", PPD_if);
	mcDirectives.AddDirective("elif", PPD_elif);
	mcDirectives.AddDirective("define", PPD_define);
	mcDirectives.AddDirective("include", PPD_include);
	mcDirectives.AddDirective("undef", PPD_undef);
	mcDirectives.AddDirective("error", PPD_error);
	mcDirectives.AddDirective("pragma", PPD_pragma);
	mcDirectives.AddDirective("warning", PPD_warning);
	mcDirectives.AddDirective("include_next", PPD_include_next);
	mcDirectives.AddDirective("line", PPD_line);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CPreprocessorLexer::SetComments(CArrayPPComments* pacComments)
{
	//Comments found while tokenising are added to pacComments.
	mpacComments = pacComments;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CPreprocessorLexer::Kill(void)
{
	mcDirectives.Kill();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CPreprocessorLexer::TokeniseIntoBlockSets(CPPBlockSetArray* pacDestBlockSets, CPPTokenMemory* pcTokenMemory, const char* szPos, int iLength)
{
	const char*				szEnd;
	EPreprocessorDirective	eDirective;
	CPPBlockSet*			pcBlockSet;
	bool					bLastDirective;
	bool					bDirective;
	CPPLine*				pcLine;
	int						iBlock;
	CPPDirective*			pcDirective;
	CPPToken*				pcToken;
	int						iLine;
	int						iIndex;
	bool					bMustAdd;
	const char*				szHash;

	if (pacDestBlockSets->IsRawProcessed())
	{
		return true;
	}

	pacDestBlockSets->RawProcessed();

	pcBlockSet = NULL;
	mpcPrev = NULL;
	szEnd = szPos + iLength - 1;
	mpacCollecting = mpacComments;
	StartText(szPos, szEnd);
	if ((iLength >= 3) && (memcmp(szPos, "\xEF\xBB\xBF", 3) == 0))
	{
		//A UTF-8 byte order mark is not part of the text.  Columns stay offsets into the line.
		StepRight(3);
	}

	bLastDirective = false;
	iBlock = (int)pacDestBlockSets->NumElements();
	iIndex = 0;

	while (!mbEndOfFile)
	{
		iLine = miLine;
		SkipWhitespace();
		szHash = GetPos();
		if ((*szHash == '#') || ((*szHash == '%') && (szHash < GetEnd()) && (szHash[1] == ':')))
		{
			//A directive starts with # or its alternative token %:.  [cpp] 1, [lex.digraph]
			bDirective = true;
			StepRight();
			if (*szHash == '%')
			{
				StepRight();
			}
			eDirective = GetDirective();
			pcLine = NULL;
			pcDirective = TokeniseDirective(pcTokenMemory, eDirective, iBlock, iIndex);
			pcToken = pcDirective;
		}
		else
		{
			pcDirective = NULL;
			pcLine = Line(pcTokenMemory);
			pcToken = pcLine;
			if (pcLine)
			{
				bDirective = false;;
			}
			else
			{
				bDirective = bLastDirective;
			}
		}

		bMustAdd = false;
		if (pcBlockSet)
		{
			if ((bDirective && !bLastDirective) || (pcLine && bLastDirective))
			{
				bMustAdd = true;
			}
		}
		else if (pcToken)
		{
			bMustAdd = true;
		}

		if (bMustAdd)
		{
			pcBlockSet = pacDestBlockSets->Add(iLine, !bDirective);
			iBlock = pcBlockSet->Block();
		}

		if (pcToken)
		{
			pcBlockSet->GetUnprocssedTokens()->Add(pcToken);
			iIndex = (int)pcBlockSet->GetUnprocssedTokens()->NumTokens();
		}

		bLastDirective = bDirective;
	}

	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CPreprocessorLexer::TokeniseDefine(CPPTokenList* pcHolder, char* sz, CPPTokenMemory* pcTokens)
{
	mpacCollecting = NULL;
	StartText(sz, NULL);
	TokeniseLine(pcHolder, pcTokens);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
EPreprocessorDirective CPreprocessorLexer::GetDirective(void)
{
	CPreprocessorDirective*	pcDirective;
	CExternalString			cName;
	const char*				szName;
	const char*				szEnd;

	SkipWhitespace();
	if (mbEndOfFile)
	{
		return PPD_nomore;
	}

	//The directive name is the whole identifier; '#include_next' is not '#include'.
	szName = GetPos();
	szEnd = szName;
	while ((szEnd <= GetEnd()) && (((*szEnd >= 'a') && (*szEnd <= 'z')) || ((*szEnd >= 'A') && (*szEnd <= 'Z')) || ((*szEnd >= '0') && (*szEnd <= '9')) || (*szEnd == '_')))
	{
		szEnd++;
	}

	if (szEnd == szName)
	{
		if (IsNewLine())
		{
			return PPD_null;
		}
		return PPD_unknown;
	}

	cName.Init(szName, (int)(szEnd - szName));
	pcDirective = mcDirectives.Get(&cName);
	if (pcDirective == NULL)
	{
		//The name is left in the directive's tokens so it can be reported.
		return PPD_unknown;
	}
	StepRight(pcDirective->GetNameLength());
	return pcDirective->GetType();
}


//////////////////////////////////////////////////////////////////////////
//
// Tokenises the rest of a directive line whose name has been read.
// #define and #undef skip the whitespace after the name before their
// position is taken; the others take it straight after the name.
//
//////////////////////////////////////////////////////////////////////////
CPPDirective* CPreprocessorLexer::TokeniseDirective(CPPTokenMemory* pcTokens, EPreprocessorDirective eDirective, int iBlock, int iIndex)
{
	CPPDirective*	pcDirective;

	switch (eDirective)
	{
	case PPD_include:
		return TokeniseHashInclude(pcTokens);
	case PPD_include_next:
		pcDirective = TokeniseHashInclude(pcTokens);
		pcDirective->Set(PPD_include_next);
		return pcDirective;
	case PPD_define:
	case PPD_undef:
		SkipWhitespace();
		return TokeniseHashPlain(pcTokens, eDirective);
	case PPD_ifdef:
	case PPD_ifndef:
	case PPD_endif:
	case PPD_else:
	case PPD_if:
	case PPD_elif:
		return TokeniseHashConditional(pcTokens, eDirective, iBlock, iIndex);
	case PPD_error:
	case PPD_pragma:
	case PPD_warning:
	case PPD_line:
	case PPD_null:
	case PPD_unknown:
		return TokeniseHashPlain(pcTokens, eDirective);
	case PPD_nomore:
		break;
	}

	//The file ended after the #.  Every other directive is listed above, with no default so that a new one is noticed.
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Tokenises an #include (or #include_next) line.
//
//////////////////////////////////////////////////////////////////////////
CPPDirective* CPreprocessorLexer::TokeniseHashInclude(CPPTokenMemory* pcTokens)
{
	CPPInclude*			pcInclude;

	SkipWhitespace();

	pcInclude = pcTokens->AddToken<CPPInclude>();
	pcInclude->Init(miLine, miColumn, mszFileName);

	TokeniseLine(pcInclude->GetTokenList(), pcTokens);
	return pcInclude;
}


//////////////////////////////////////////////////////////////////////////
//
// Tokenises an #if, #ifdef, #ifndef, #elif, #else or #endif line and
// links it to the previous conditional.
//
//////////////////////////////////////////////////////////////////////////
CPPDirective* CPreprocessorLexer::TokeniseHashConditional(CPPTokenMemory* pcTokens, EPreprocessorDirective eDirective, int iBlock, int iIndex)
{
	CPPConditional*		pcConditional;

	pcConditional = pcTokens->AddToken<CPPConditional>();
	pcConditional->Init(eDirective, iBlock, iIndex, miLine, miColumn, mszFileName);

	TokeniseLine(pcConditional->GetTokenList(), pcTokens);
	NextConditional(pcConditional);
	return pcConditional;
}


//////////////////////////////////////////////////////////////////////////
//
// Tokenises any other directive line (#define, #undef, #error,
// #pragma, #warning, a lone # or an unknown directive) into a plain
// directive holding the line's tokens.
//
//////////////////////////////////////////////////////////////////////////
CPPDirective* CPreprocessorLexer::TokeniseHashPlain(CPPTokenMemory* pcTokens, EPreprocessorDirective eDirective)
{
	CPPDirective*		pcDirective;

	pcDirective = pcTokens->AddToken<CPPDirective>();
	pcDirective->Init(eDirective, miLine, miColumn, mszFileName);

	TokeniseLine(pcDirective->GetTokenList(), pcTokens);
	return pcDirective;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
CPPLine* CPreprocessorLexer::Line(CPPTokenMemory* pcTokens)
{
	CPPLine		cLine;
	CPPLine*	pcLine;

	cLine.Init(miLine, miColumn, mszFileName);
	TokeniseLine(cLine.GetTokenList(), pcTokens);
	if (cLine.IsEmpty())
	{
		cLine.Kill();
		return NULL;
	}
	else
	{
		pcLine = pcTokens->AddToken<CPPLine>();
		memcpy(pcLine, &cLine, sizeof(CPPLine));
		return pcLine;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CPreprocessorLexer::NextConditional(CPPConditional* pcCurrent)
{
	if (mpcPrev)
	{
		mpcPrev->Set(pcCurrent);
	}
	mpcPrev = pcCurrent;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPreprocessorLexer::TokeniseLine(CPPTokenList* pcLinesTokens, CPPTokenMemory* pcTokens)
{
	BeginLine(pcLinesTokens, pcTokens);
	ReadLine();
}
//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPreprocessorLexer::BeginLine(CPPTokenList* pcLinesTokens, CPPTokenMemory* pcTokens)
{
	mpcTokenHolder = pcLinesTokens;
	mpcTokens = pcTokens;
	mbOnlyWhitespace = true;
	miStartLine = miLine;
	miStartColumn = miColumn;
	NullAll();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPreprocessorLexer::ReadLine(void)
{
	size	uiLength;
	bool	bDigraph;

	//Remember that at this point the hash and directive have already been strippeed if they existed.
	//Any existing hashes are... something else.
	while (!mbEndOfFile)
	{
		if (IsNewLine())
		{
			//A string or character that hasn't ended is ended by the line: the C++ tokeniser reports it.
			AddRelevantToken();
			NullAll();
			SkipNewLine();
			break;
		}
		else if ((*GetPos()) == '\\')
		{
			StepRight();
			if (IsNewLine())
			{
				//Was a line continuer.
				SkipNewLine();
				mbContainsLineContinuers = true;
			}
			else if (!(mszSingleQuoteStart || mszDoubleQuoteStart))
			{
				StepLeft();
				uiLength = UniversalCharacterNameLength(GetPos(), GetEnd() + 1);
				if (uiLength != 0)
				{
					//A character of an identifier, spelled \u00E9: the token's text has the character itself.
					IdentifierCharacter();
					mbContainsUniversalNames = true;
					StepRight((int)uiLength - 1);
				}
				else
				{
					//A backslash outside a literal is a token of its own, as in the stringified str(: @\n).
					AddRelevantToken();
					NullAll();
					mszDecorationStart = GetPos();
					MarkStart();
					StepRight();
				}
			}
			else
			{
				//An escape sequence.  The escaped character can't end the literal.
				StepRight();
			}
		}
		else if ((*GetPos()) == '"')
		{
			Quote(&mszDoubleQuoteStart, mszSingleQuoteStart != NULL);
		}
		else if (((*GetPos()) == '\'') && IsDigitSeparator())
		{
			//C++14 digit separator as in 0x10'0000.
			StepRight();
		}
		else if ((*GetPos()) == '\'')
		{
			Quote(&mszSingleQuoteStart, mszDoubleQuoteStart != NULL);
		}
		else if (IsWhitespace())
		{
			//If we're in a quote then white space is parsed as normal text.
			if (!(mszSingleQuoteStart || mszDoubleQuoteStart))
			{
				if (!mszWhitespaceStart)
				{
					AddRelevantToken();
					NullAll();
					mszWhitespaceStart = GetPos();
					MarkStart();
				}
			}
			StepRight();
		}
		else if ((*GetPos()) == '/')
		{
			if (PossibleComment())
			{
				break;
			}
		}
		else if (((*GetPos()) == '#') || IsDigraphHash())
		{
			//# and its alternative token %:.  [lex.digraph]
			bDigraph = (*GetPos()) == '%';
			if (!(mszSingleQuoteStart || mszDoubleQuoteStart))
			{
				if (!mszHashStart)
				{
					AddRelevantToken();
					NullAll();
					mszHashStart = GetPos();
					MarkStart();
				}
				muiHashes++;
			}
			StepRight();
			if (bDigraph)
			{
				StepRight();
			}
		}
		else if (IsFirstIdentifier())
		{
			if (!(mszSingleQuoteStart || mszDoubleQuoteStart))
			{
				IdentifierCharacter();
			}
			else
			{
				StepRight();
			}
		}
		else if (IsDigit())
		{
			if ((!mszIdentifierStart) && (!(mszSingleQuoteStart || mszDoubleQuoteStart)))
			{
				if (!mszNumberStart)
				{
					AddRelevantToken();
					NullAll();
					mszNumberStart = GetPos();
					MarkStart();
				}
			}
			StepRight();
		}
		else if (IsPPNumberContinuation())
		{
			StepRight();
		}
		else if (IsPPNumberStart())
		{
			AddRelevantToken();
			NullAll();
			mszNumberStart = GetPos();
			MarkStart();
			StepRight();
		}
		else
		{
			if (!(mszSingleQuoteStart || mszDoubleQuoteStart))
			{
				AddRelevantToken();
				NullAll();
				mszDecorationStart = GetPos();
				MarkStart();
			}
			StepRight();
		}
	}

	//This handles the end of file without an newline case.
	AddRelevantToken();
}


//////////////////////////////////////////////////////////////////////////
//
// A character an identifier can start with, outside a literal: it starts
// one, or is the next of the one being read.  Letters after a digit are
// part of the pp-number, as in 0x7FFF or 201402L.
//
//////////////////////////////////////////////////////////////////////////
void CPreprocessorLexer::IdentifierCharacter(void)
{
	if ((!mszIdentifierStart) && (!mszNumberStart))
	{
		AddRelevantToken();
		NullAll();
		mszIdentifierStart = GetPos();
		MarkStart();
	}
	StepRight();
}


//////////////////////////////////////////////////////////////////////////
//
// A quote: the start of a string or character literal, its end, or a
// character of a literal of the other kind (bInOther).  *pszStart is where
// a literal of the quote's kind started, NULL when not in one.
//
// The literal starts at its encoding prefix, as the L of L"x" and the u8
// of u8'x', and ends after its user-defined suffix, as the _s of "x"_s:
// they are part of its token.  A raw string (an R ends its prefix) is
// read to its end at its opening quote.  [lex.ccon], [lex.string],
// [lex.ext]
//
//////////////////////////////////////////////////////////////////////////
void CPreprocessorLexer::Quote(const char** pszStart, bool bInOther)
{
	bool		bString;
	const char*	szPrefix;
	const char*	szRawEnd;
	size		uiRaw;

	if (bInOther)
	{
		StepRight();
		return;
	}

	bString = (*GetPos()) == '"';
	if (!*pszStart)
	{
		szPrefix = mszIdentifierStart;
		if (szPrefix && IsLiteralPrefix(szPrefix, GetPos() - szPrefix, bString))
		{
			//The identifier so far is the literal's start.
			mszIdentifierStart = NULL;
			*pszStart = szPrefix;
			if (GetPos()[-1] == 'R')
			{
				uiRaw = RawStringLength(GetPos(), GetEnd() + 1);
				if (uiRaw != 0)
				{
					//All of a raw string is read here: its lines are not lines of the source, and nothing in it is a
					//splice, a comment or a directive.  One that doesn't end is left to end with the line, as a string
					//does, so that it can't take the rest of the file with it.
					szRawEnd = GetPos() + uiRaw - 1;
					while (GetPos() < szRawEnd)
					{
						StepRight();
					}
					EndQuoted(pszStart, true);
					return;
				}
			}
		}
		else
		{
			AddRelevantToken();
			NullAll();
			*pszStart = GetPos();
			MarkStart();
		}
		StepRight();
	}
	else
	{
		EndQuoted(pszStart, bString);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The closing quote of the string or character literal that started at
// *pszStart: its token ends after its user-defined suffix, if it has one.
//
//////////////////////////////////////////////////////////////////////////
void CPreprocessorLexer::EndQuoted(const char** pszStart, bool bString)
{
	StepRight();
	while (!mbEndOfFile && IsCPPNameCharacter(*GetPos()))
	{
		StepRight();
	}
	AddText(bString ? PPT_DoubleQuoted : PPT_SingleQuoted, *pszStart, GetPos());
	NullAll();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPreprocessorLexer::IsDigitSeparator(void) const
{
	char	c;

	if ((!mszNumberStart) || mszSingleQuoteStart || mszDoubleQuoteStart)
	{
		return false;
	}

	if (GetPos() >= GetEnd())
	{
		return false;
	}

	c = GetPos()[1];
	return IsCPPNameCharacter(c);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CPreprocessorLexer::IsPPNumberContinuation(void) const
{
	char	c;
	char	cPrev;

	if ((!mszNumberStart) || mszSingleQuoteStart || mszDoubleQuoteStart)
	{
		return false;
	}

	//A pp-number continues with '.' and with a sign after an exponent, as in 1.5e+10 or 0x1p-3.
	c = *GetPos();
	if (c == '.')
	{
		return true;
	}

	if ((c == '+') || (c == '-'))
	{
		cPrev = GetPos()[-1];
		return (cPrev == 'e') || (cPrev == 'E') || (cPrev == 'p') || (cPrev == 'P');
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CPreprocessorLexer::IsPPNumberStart(void) const
{
	char	c;

	if (mszSingleQuoteStart || mszDoubleQuoteStart || mszIdentifierStart)
	{
		return false;
	}

	//A pp-number can start with a '.', as in .5f.
	if ((*GetPos()) != '.')
	{
		return false;
	}

	if (GetPos() >= GetEnd())
	{
		return false;
	}

	c = GetPos()[1];
	return (c >= '0') && (c <= '9');
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CPreprocessorLexer::PossibleComment(void)
{
	//If we're in a quote then comments are ignored.
	if (!(mszSingleQuoteStart || mszDoubleQuoteStart))
	{
		//If we haven't already begun white space then the comment is the beginning.
		if (!mszWhitespaceStart)
		{
			StepRight();
			if ((*GetPos()) == '/')
			{
				StepLeft();
				AddRelevantToken();
				NullAll();
				mszWhitespaceStart = GetPos();
				MarkStart();
				StepRight(2);

				SkipCPPStyleComment();
				SkipNewLine();
				return true;
			}
			else if ((*GetPos()) == '*')
			{
				StepLeft();
				AddRelevantToken();
				NullAll();
				mszWhitespaceStart = GetPos();
				MarkStart();
				StepRight(2);
				SkipCStyleComment();
				return false;
			}
			else
			{
				StepLeft();
				AddRelevantToken();
				NullAll();
				mszDecorationStart = GetPos();
				MarkStart();
				StepRight();
				return false;
			}
		}
		else
		{
			StepRight();
			if ((*GetPos()) == '/')
			{
				StepRight();

				SkipCPPStyleComment();
				SkipNewLine();
				return true;
			}
			else if ((*GetPos()) == '*')
			{
				StepRight();
				SkipCStyleComment();
				return false;
			}
			else
			{
				StepLeft();
				AddRelevantToken();
				NullAll();
				mszDecorationStart = GetPos();
				MarkStart();
				StepRight();
				return false;
			}
		}
	}
	else
	{
		StepRight();
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPreprocessorLexer::AddRelevantToken(void)
{
	CPPWhitespace*	pcWhitespace;
	CPPHashes*		pcHashes;

	if ((mszDecorationStart) && (mszDecorationStart <= GetEnd()))
	{
		//The length of a decorator must be 1!
		AddText(PPT_Decorator, mszDecorationStart, GetPos());
	}
	else if (mszDoubleQuoteStart)
	{
		AddText(PPT_DoubleQuoted, mszDoubleQuoteStart, GetPos());
	}
	else if (mszSingleQuoteStart)
	{
		AddText(PPT_SingleQuoted, mszSingleQuoteStart, GetPos());
	}
	else if ((mszIdentifierStart) && (mszIdentifierStart <= GetEnd()))
	{
		AddText(PPT_Identifier, mszIdentifierStart, GetPos());
	}
	else if ((mszNumberStart) && (mszNumberStart <= GetEnd()))
	{
		AddText(PPT_Number, mszNumberStart, GetPos());
	}
	else if ((mszWhitespaceStart) && (mszWhitespaceStart <= GetEnd()))
	{
		if (!mbOnlyWhitespace)
		{
			pcWhitespace = mpcTokens->AddToken<CPPWhitespace>();
			pcWhitespace->Init(miStartLine, miStartColumn, mszFileName);

			mpcTokenHolder->Add(pcWhitespace);
		}
	}
	else if ((mszHashStart) && (mszHashStart <= GetEnd()))
	{
		pcHashes = mpcTokens->AddToken<CPPHashes>();
		pcHashes->Init((int)muiHashes, miStartLine, miStartColumn, mszFileName);
		pcHashes->mbDigraph = *mszHashStart == '%';

		mpcTokenHolder->Add(pcHashes);
		mbOnlyWhitespace = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
CPPText* CPreprocessorLexer::AddText(EPreprocessorText eType, const char* szStart, const char* szEndExclusive)
{
	CPPText*			pcText;
	CChars				sz;
	CPPTextWithSource*	pcTextWithSource;

	mbOnlyWhitespace = false;
	if (!mbContainsLineContinuers && !mbContainsUniversalNames)
	{
		pcText = mpcTokens->AddToken<CPPText>();
		pcText->Init(eType, miStartLine, miStartColumn, mszFileName, szStart, szEndExclusive);

		mpcTokenHolder->Add(pcText);
		return pcText;
	}
	else
	{
		sz.Init();
		Respell(&sz, szStart, szEndExclusive);

		pcTextWithSource = mpcTokens->AddToken<CPPTextWithSource>();
		pcTextWithSource->Init(eType, miStartLine, miStartColumn, mszFileName, sz.Text(), (int)sz.Length());

		mpcTokenHolder->Add(pcTextWithSource);
		sz.Kill();
		return pcTextWithSource;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CPreprocessorLexer::MarkStart(void)
{
	//Tokens are positioned by where they start.
	miStartLine = miLine;
	miStartColumn = miColumn;
}


//																		//
//																		//
bool CPreprocessorLexer::IsDigraphHash(void)
{
	const char*	sz;

	//%: outside a literal, and not the : after <% (which is {).
	sz = GetPos();
	if ((*sz != '%') || (sz >= GetEnd()) || (sz[1] != ':') || mszSingleQuoteStart || mszDoubleQuoteStart)
	{
		return false;
	}
	return (sz == mszStartOfText) || (sz[-1] != '<');
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPreprocessorLexer::NullAll(void)
{
	mszWhitespaceStart = NULL;
	mszIdentifierStart = NULL;
	mszDecorationStart = NULL;
	mszDoubleQuoteStart = NULL;
	mszSingleQuoteStart = NULL;
	mszHashStart = NULL;
	muiHashes = 0;
	mszNumberStart = NULL;
	mbContainsLineContinuers = false;
	mbContainsUniversalNames = false;
}


//////////////////////////////////////////////////////////////////////////
//
// A token's text when it isn't what the source has from szStart to szEnd:
// line splices are taken out and, in an identifier or a number, universal
// character names are the characters they name, in UTF-8, so that a name
// is the same however it is spelled.  [lex.phases] 1 and 2
//
//////////////////////////////////////////////////////////////////////////
void CPreprocessorLexer::Respell(CChars* psz, const char* szStart, const char* szEnd)
{
	const char*	pc;
	const char*	szName;
	size		uiLength;
	uint32		uiCharacter;
	char		szUTF8[UTF8_MAX_BYTES];

	for (pc = szStart; pc < szEnd; pc++)
	{
		uiLength = mbContainsUniversalNames ? UniversalCharacterNameLength(pc, szEnd) : 0;
		if ((*pc == '\\') && (pc + 1 < szEnd) && ((pc[1] == '\n') || (pc[1] == '\r')))
		{
			//A line splice: the backslash and the new line are removed.
			pc++;
			if ((pc + 1 < szEnd) && ((pc[1] == '\n') || (pc[1] == '\r')) && (pc[1] != pc[0]))
			{
				pc++;
			}
		}
		else if (uiLength != 0)
		{
			szName = pc + 1;
			DecodeEscape(&szName, pc + uiLength, &uiCharacter);
			if ((uiCharacter < 0xA0) || !IsCharacterCodePoint(uiCharacter))
			{
				//A basic, control or surrogate character isn't named so outside a literal: the name is left spelled
				//with it, for the tokeniser's error (InvalidCPPNameCharacter).  [lex.charset] 2
				psz->Append(pc, (int)uiLength);
			}
			else
			{
				psz->Append(szUTF8, EncodeUTF8(uiCharacter, szUTF8));
			}
			pc += uiLength - 1;
		}
		else
		{
			psz->Append(*pc);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPreprocessorLexer::StartText(const char* szStart, const char* szEnd)
{
	int		iLen;

	mszParserPos = szStart;
	mszStartOfText = mszParserPos;
	if (!szEnd)
	{
		iLen = (int)strlen(szStart);
		mszEndOfText = szStart + iLen - 1;
	}
	else
	{
		mszEndOfText = szEnd;
	}
	TestEnd();
	miLine = 0;
	miColumn = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPreprocessorLexer::StepRight(void)
{
	if (IsNewLine())
	{
		SkipNewLine();
	}
	else
	{
		miColumn++;
		mszParserPos++;
	}
	TestEnd();
}




//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPreprocessorLexer::StepLeft(void)
{
	if (IsNewLine())
	{
		BackupNewLine();
	}
	else
	{
		miColumn--;
		mszParserPos--;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPreprocessorLexer::StepRight(int iDist)
{
	int  i;

	for (i = 0; i < iDist; i++)
	{
		StepRight();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPreprocessorLexer::SkipWhitespace(void)
{
	char	cCurrent;

	for (;;)
	{
		if (mbEndOfFile)
		{
			return;
		}

		cCurrent = mszParserPos[0];

		//Nice clean white space...
		if (IsWhitespace())
		{
			StepRight();
		}

		//Possibly nasty comments...
		else if (cCurrent == '/')
		{
			StepRight();

			if (!mbEndOfFile)
			{
				cCurrent = mszParserPos[0];
				if (cCurrent == '*')
				{
					StepRight();
					SkipCStyleComment();
				}
				else if (cCurrent == '/')
				{
					StepRight();
					SkipCPPStyleComment();
				}
				else
				{
					mszParserPos--;
					break;
				}
			}
		}
		else
		{
			//Was not white-space at all.
			break;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPreprocessorLexer::SkipCStyleComment(void)
{
	char		cCurrent;
	const char*	szStart;

	//It's assumed that the initial /* has already been consumed.  Comments do not nest.
	szStart = mszParserPos - 2;
	for (;;)
	{
		if (mbEndOfFile)
		{
			break;
		}

		cCurrent = mszParserPos[0];
		if (cCurrent == '*')
		{
			StepRight();
			TestEnd();
			if ((!mbEndOfFile) && (mszParserPos[0] == '/'))
			{
				StepRight();
				break;
			}
		}
		else
		{
			StepRight();
		}
	}
	AddComment(szStart);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPreprocessorLexer::AddComment(const char* szStart)
{
	SPPComment*		psComment;

	if (mpacCollecting)
	{
		psComment = mpacCollecting->Add();
		psComment->iStart = (int32)(szStart - mszStartOfText);
		psComment->iLength = (int32)(mszParserPos - szStart);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPreprocessorLexer::SkipCPPStyleComment(void)
{
	char	cCurrent;
	int		iCharNum;

	const char*	szStart;

	//It's assumed that the initial // has already been consumed.
	szStart = mszParserPos - 2;
	if (mbEndOfFile)
	{
		AddComment(szStart);
		return;
	}

	cCurrent = mszParserPos[0];
	iCharNum = 0;
	while (!mbEndOfFile)
	{
		cCurrent = mszParserPos[0];

		if ((cCurrent == '\n') || (cCurrent == '\r'))
		{
			if ((iCharNum > 0) && (mszParserPos[-1] == '\\'))
			{
				//A line splice continues the comment onto the next line.
				SkipNewLine();
				TestEnd();
				continue;
			}

			//Don't consume the newline.
			break;
		}

		StepRight();
		iCharNum++;
	}
	AddComment(szStart);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPreprocessorLexer::TestEnd(void)
{
	if (mszParserPos <= mszEndOfText)
	{
		mbEndOfFile = false;
	}
	else
	{
		mbEndOfFile = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CPreprocessorLexer::IsWhitespace(void) const
{
	char c;
	c = *mszParserPos;
	return (c == ' ') || (c >= 1 && c <= 9) || (c == 11) || (c == 12);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CPreprocessorLexer::IsFirstIdentifier(void) const
{
	return IsCPPNameStart(*mszParserPos);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CPreprocessorLexer::IsDigit(void) const
{
	if (((*mszParserPos) >= '0') && ((*mszParserPos) <= '9'))
	{
		return true;
	}

	return false;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CPreprocessorLexer::SkipNewLine(void)
{
	if (!mbEndOfFile)
	{
		if ((*mszParserPos) == '\n')
		{
			mszParserPos++;
			if ((*mszParserPos) == '\r')
			{
				mszParserPos++;
			}
			miLine++;
			miColumn = 0;
		}
		else if ((*mszParserPos) == '\r')
		{
			mszParserPos++;
			if ((*mszParserPos) == '\n')
			{
				mszParserPos++;
			}
			miLine++;
			miColumn = 0;
		}
	}
}



//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
int CPreprocessorLexer::CalculateColumn(void)
{
	const char*	sz;
	int			iCount;
	bool		bAny;

	iCount = 0;
	sz = mszParserPos;
	bAny = false;
	while ((*sz != '\r') && (*sz != '\n') && (sz != mszStartOfText))
	{
		sz--;
		iCount++;
		bAny = true;
	}

	if (bAny)
	{
		iCount--;
	}
	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CPreprocessorLexer::BackupNewLine(void)
{
	if ((*mszParserPos) == '\n')
	{
		mszParserPos--;
		if ((*mszParserPos) == '\r')
		{
			mszParserPos--;
		}
		miLine--;
		miColumn = CalculateColumn();
	}
	else if ((*mszParserPos) == '\r')
	{
		mszParserPos--;
		if ((*mszParserPos) == '\n')
		{
			mszParserPos--;
		}
		miLine--;
		miColumn = CalculateColumn();
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CPreprocessorLexer::IsNewLine(void) const
{
	if (((*mszParserPos) == '\n') || ((*mszParserPos) == '\r'))
	{
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CPreprocessorLexer::GetPos(void) const
{
	return mszParserPos;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CPreprocessorLexer::GetEnd(void) const
{
	return mszEndOfText;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPreprocessorLexer::Dump(void)
{
	CChars				sz;
	CExternalString		pac;
	int					iBefore;

	pac.Init(mszStartOfText, mszEndOfText);
	sz.Init(&pac);

	iBefore = (int)(mszParserPos - mszStartOfText);
	sz.AppendNewLine();
	sz.Append(' ', iBefore);
	sz.Append('^');
	sz.AppendNewLine();

	sz.DumpKill();
}
