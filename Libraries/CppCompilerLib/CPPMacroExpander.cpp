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
#include <time.h>
#include "BaseLib/StringHelper.h"
#include "Punctuators.h"
#include "LiteralHelper.h"
#include "CPPNameCharacters.h"
#include "CPPPreprocessor.h"
#include "CPPMacroExpander.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPPMacroExpander::Init(CCPPPreprocessor* pcPreprocessor, CPPSourceStack* pcSources)
{
	mpcPreprocessor = pcPreprocessor;
	mpcSources = pcSources;
	muiPendingFlags = 0;
	mbInCondition = false;
	mbDefinedOperand = false;
	miLookAhead = 0;
	miCounter = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A directive failed and the unit goes on after it (CCPPPreprocessor::
// SetSkipFailedDirectives): what it was expanding is forgotten.
//
//////////////////////////////////////////////////////////////////////////
void CPPMacroExpander::Recover(void)
{
	mbInCondition = false;
	mbDefinedOperand = false;
}


//////////////////////////////////////////////////////////////////////////
//
// A #if's tokens are macro replaced: defined's operand is not, and the
// __has_ operators are left for CCPPPreprocessor::
// ReplaceConditionOperators.  [cpp.cond]
//
//////////////////////////////////////////////////////////////////////////
void CPPMacroExpander::ExpandCondition(CArrayPreprocessedTokens* pacSource, CArrayPreprocessedTokens* pacDest)
{
	mbInCondition = true;
	ExpandTokens(pacSource, pacDest);
	mbInCondition = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPPMacroExpander::IsInCondition(void) const
{
	return mbInCondition;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CPPMacroExpander::GetLookAhead(void) const
{
	return miLookAhead;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint8 CPPMacroExpander::GetPendingFlags(void) const
{
	return muiPendingFlags;
}


//////////////////////////////////////////////////////////////////////////
//
// The spacing a kept header ended with is given to the next token, as
// it was when the header was preprocessed (CCPPPreprocessor's
// ReplayHeader).
//
//////////////////////////////////////////////////////////////////////////
void CPPMacroExpander::SetPendingFlags(uint8 uiFlags)
{
	muiPendingFlags = uiFlags;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CPPMacroExpander::Next(SPreprocessedToken* psToken)
{
	CDefine*						pcDefine;
	CArrayPreprocessedTokenArrays	acArguments;
	bool							bResult;
	size							i;
	uint8							uiSpacing;

	//Returns the next token after macro replacement.  [cpp.replace]
	for (;;)
	{
		if (!mpcPreprocessor->NextRaw(psToken))
		{
			return false;
		}

		if (muiPendingFlags)
		{
			psToken->uiFlags |= muiPendingFlags;
			muiPendingFlags = 0;
		}

		if (mbInCondition)
		{
			//A defined made by a macro: its operand is not replaced, as g++ and MSVC do.  (Strictly this is undefined.)
			if (mbDefinedOperand)
			{
				if (psToken->IsPunctuator("("))
				{
					return true;
				}
				mbDefinedOperand = false;
				if (psToken->uiKind == PTK_Identifier)
				{
					psToken->uiFlags |= PTF_NO_EXPAND;
					return true;
				}
			}
			else if (psToken->Is("defined"))
			{
				mbDefinedOperand = true;
				return true;
			}
		}

		if ((psToken->uiKind != PTK_Identifier) || (psToken->uiFlags & PTF_NO_EXPAND))
		{
			return true;
		}

		pcDefine = mpcPreprocessor->GetDefine(psToken);
		if (!pcDefine)
		{
			if (!mbInCondition && psToken->Is("_Pragma"))
			{
				uiSpacing = psToken->uiFlags & (PTF_LEADING_SPACE | PTF_START_OF_LINE);
				miLookAhead++;
				bResult = SkipPragmaOperator();
				miLookAhead--;
				if (bResult)
				{
					muiPendingFlags |= uiSpacing;
					continue;
				}
			}
			return true;
		}

		if (mpcSources->IsDisabled(pcDefine->GetID()))
		{
			//A macro is not replaced inside its own replacement, now or ever.  [cpp.rescan]
			psToken->uiFlags |= PTF_NO_EXPAND;
			return true;
		}

		if (pcDefine->IsSpecial())
		{
			ExpandSpecial(pcDefine, psToken);
			return true;
		}

		acArguments.Init();
		if (pcDefine->IsBracketed())
		{
			//A function-like macro name not followed by ( is not an invocation.  Reading what follows it (and its
			//arguments) may read past the end of a header (miLookAhead).
			miLookAhead++;
			if (!PeekOpenParenthesis())
			{
				miLookAhead--;
				acArguments.Kill();
				return true;
			}

			bResult = CollectArguments(pcDefine, psToken, &acArguments);
			miLookAhead--;
		}
		else
		{
			bResult = true;
		}

		if (bResult)
		{
			bResult = ExpandMacro(pcDefine, psToken, &acArguments);
		}

		for (i = 0; i < acArguments.NumElements(); i++)
		{
			acArguments.Get(i)->Kill();
		}
		acArguments.Kill();

		if (!bResult)
		{
			mpcPreprocessor->SetError();
			return false;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CPPMacroExpander::PeekOpenParenthesis(void)
{
	SPreprocessedToken	sToken;

	if (!mpcPreprocessor->NextRaw(&sToken))
	{
		return false;
	}

	if (sToken.IsPunctuator("("))
	{
		return true;
	}

	mpcSources->PushBack(&sToken);
	return false;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CPPMacroExpander::CollectArguments(CDefine* pcDefine, SPreprocessedToken* psName, CArrayPreprocessedTokenArrays* pacArguments)
{
	SPreprocessedToken			sToken;
	CArrayPreprocessedTokens*	pacArgument;
	size						iNumParameters;
	size						iNumArguments;
	bool						bVariadic;
	int							iDepth;
	CChars						szError;

	//The opening ( has been read.  Arguments are read without expanding them and can cover many lines.
	iNumParameters = pcDefine->GetArguments()->NumElements();
	bVariadic = pcDefine->IsVariadic();

	pacArgument = pacArguments->Add();
	pacArgument->Init();
	iDepth = 1;
	for (;;)
	{
		if (!mpcPreprocessor->NextRaw(&sToken))
		{
			if (!mpcPreprocessor->IsError())
			{
				szError.Init("Unterminated argument list invoking macro ");
				szError.Append(pcDefine->GetName());
				mpcPreprocessor->Error(psName, szError.Text());
				szError.Kill();
			}
			return false;
		}

		if (sToken.uiFlags & PTF_START_OF_LINE)
		{
			//A new line in an argument is whitespace.
			sToken.uiFlags = (sToken.uiFlags & ~PTF_START_OF_LINE) | PTF_LEADING_SPACE;
		}

		if (sToken.uiKind == PTK_Punctuator)
		{
			if (sToken.IsPunctuator("("))
			{
				iDepth++;
			}
			else if (sToken.IsPunctuator(")"))
			{
				iDepth--;
				if (iDepth == 0)
				{
					break;
				}
			}
			else if ((iDepth == 1) && sToken.IsPunctuator(",") && !(bVariadic && (pacArguments->NumElements() >= iNumParameters)))
			{
				//The variadic argument includes its commas.
				pacArgument = pacArguments->Add();
				pacArgument->Init();
				continue;
			}
		}

		pacArgument = pacArguments->Tail();
		pacArgument->Add(&sToken);
	}

	iNumArguments = pacArguments->NumElements();
	if ((iNumParameters == 0) && (iNumArguments == 1) && (pacArguments->Get(0)->NumElements() == 0))
	{
		//F() calls a macro with no parameters.
		pacArguments->Get(0)->Kill();
		pacArguments->Pop();
		iNumArguments = 0;
	}

	if (bVariadic && (iNumArguments + 1 == iNumParameters))
	{
		//A call has an argument for ..., if only an empty one after a comma (C++20 lets it be left out).
		//[cpp.replace] 4
		szError.Init("Macro ");
		szError.Append(pcDefine->GetName());
		szError.Append(" needs an argument for its ...: put a comma after the last argument.");
		mpcPreprocessor->Error(psName, szError.Text());
		szError.Kill();
		return false;
	}

	if (iNumArguments != iNumParameters)
	{
		szError.Init("Macro ");
		szError.Append(pcDefine->GetName());
		szError.Append(" takes ");
		szError.Append((int)iNumParameters);
		szError.Append(" arguments but ");
		szError.Append((int)iNumArguments);
		szError.Append(" were given.");
		mpcPreprocessor->Error(psName, szError.Text());
		szError.Kill();
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CPPMacroExpander::ExpandMacro(CDefine* pcDefine, SPreprocessedToken* psName, CArrayPreprocessedTokenArrays* pacArguments)
{
	CArrayPreprocessedTokens	acResult;
	CArrayPreprocessedTokens	acFinal;
	SPreprocessedToken*			psToken;
	int							iExpansion;

	iExpansion = mpcPreprocessor->GetOutput()->AddExpansion(psName->szText, psName->uiLength, psName->pcFile, psName->iLine, psName->iColumn, psName->iExpansion);
	mpcPreprocessor->AddMacroPlace(MPK_Use, psName, pcDefine);

	acResult.Init();
	if (!SubstituteParameters(pcDefine, pacArguments, iExpansion, &acResult))
	{
		acResult.Kill();
		return false;
	}
	acFinal.Init();
	PasteTokens(&acResult, iExpansion, &acFinal);
	acResult.Kill();

	if (mbInCondition && (acFinal.NumElements() == 0) && !pcDefine->IsBracketed())
	{
		//An object-like macro with no replacement is 0 in #if.  (Strictly this is an error.)
		mpcPreprocessor->AddNumber(0, psName, &acFinal);
		acFinal.Tail()->iExpansion = iExpansion;
	}

	//The expansion is spaced like the macro name was.
	if (acFinal.NumElements() > 0)
	{
		psToken = acFinal.Get(0);
		psToken->uiFlags = (psToken->uiFlags & ~PTF_LEADING_SPACE) | (psName->uiFlags & (PTF_LEADING_SPACE | PTF_START_OF_LINE));
	}
	else
	{
		muiPendingFlags |= psName->uiFlags & (PTF_LEADING_SPACE | PTF_START_OF_LINE);
	}

	//Rescan.  [cpp.rescan]
	mpcSources->PushTokens(PPST_Macro, &acFinal, pcDefine->GetID());
	acFinal.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
// An argument's tokens appended, the first spaced as uiLeadingSpace	//
// says.																//
//																		//
//////////////////////////////////////////////////////////////////////////
static void AppendArgumentTokens(CArrayPreprocessedTokens* pacArgument, uint32 uiLeadingSpace, CArrayPreprocessedTokens* pacResult)
{
	SPreprocessedToken	sToken;
	size				i;

	for (i = 0; i < pacArgument->NumElements(); i++)
	{
		sToken = *pacArgument->Get(i);
		if (i == 0)
		{
			sToken.uiFlags = (sToken.uiFlags & ~(PTF_LEADING_SPACE | PTF_START_OF_LINE)) | uiLeadingSpace;
		}
		pacResult->Add(&sToken);
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
// The macro's body with its parameters replaced, in pacResult.  False	//
// if expanding an argument failed.  [cpp.subst]						//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CPPMacroExpander::SubstituteParameters(CDefine* pcDefine, CArrayPreprocessedTokenArrays* pacArguments, int iExpansion, CArrayPreprocessedTokens* pacResult)
{
	CArrayPreprocessedTokens*		pacBody;
	CArrayPreprocessedTokenArrays	acExpanded;
	CArrayPreprocessedTokens*		pacArgument;
	SPreprocessedToken*				psBody;
	SPreprocessedToken				sToken;
	size							i;
	size							iNumBody;
	size							iNumParameters;
	int								iParameter;
	bool							bFunctionLike;
	bool							bRaw;

	pacBody = GetBody(pcDefine);
	iNumBody = pacBody->NumElements();
	iNumParameters = pacArguments->NumElements();
	bFunctionLike = pcDefine->IsBracketed();

	//Arguments are macro replaced once, when first needed.
	acExpanded.Init();
	for (i = 0; i < iNumParameters; i++)
	{
		acExpanded.Add()->Init();
	}

	for (i = 0; i < iNumBody; i++)
	{
		psBody = pacBody->Get(i);
		if (bFunctionLike && (psBody->uiFlags & PTF_STRINGIFY) && (i + 1 < iNumBody) && (pacBody->Get(i + 1)->iParameter >= 0))
		{
			//#parameter.  [cpp.stringize]
			Stringify(pacArguments->Get(pacBody->Get(i + 1)->iParameter), &sToken);
			sToken.uiFlags = psBody->uiFlags & PTF_LEADING_SPACE;
			sToken.iExpansion = iExpansion;
			pacResult->Add(&sToken);
			i++;
			continue;
		}

		if ((psBody->uiFlags & PTF_PASTE) && pcDefine->IsVariadic() && (i > 0) && (i + 1 < iNumBody) && pacBody->Get(i - 1)->IsPunctuator(",") && (pacBody->Get(i - 1)->iParameter < 0) && (pacBody->Get(i + 1)->iParameter == (int)iNumParameters - 1))
		{
			//GNU and Microsoft: in ", ## __VA_ARGS__" the comma is removed when there are no variadic arguments.
			pacArgument = pacArguments->Get(iNumParameters - 1);
			if (pacArgument->NumElements() == 0)
			{
				pacResult->Pop();
			}
			else
			{
				AppendArgumentTokens(pacArgument, pacBody->Get(i + 1)->uiFlags & PTF_LEADING_SPACE, pacResult);
			}
			i++;
			continue;
		}

		if (psBody->iParameter >= 0)
		{
			iParameter = psBody->iParameter;

			//An argument next to ## is not macro replaced.  [cpp.concat]
			bRaw = ((i + 1 < iNumBody) && (pacBody->Get(i + 1)->uiFlags & PTF_PASTE)) || ((i > 0) && (pacBody->Get(i - 1)->uiFlags & PTF_PASTE));
			if (bRaw)
			{
				pacArgument = pacArguments->Get(iParameter);
			}
			else
			{
				pacArgument = acExpanded.Get(iParameter);
				if ((pacArgument->NumElements() == 0) && (pacArguments->Get(iParameter)->NumElements() > 0))
				{
					ExpandArgument(pacArguments->Get(iParameter), pacArgument);
					if (mpcPreprocessor->IsError())
					{
						break;
					}
				}
			}

			if (pacArgument->NumElements() == 0)
			{
				sToken.Init(PTK_Placemarker, "", 0, NULL, -1, -1);
				sToken.uiFlags = psBody->uiFlags & PTF_LEADING_SPACE;
				sToken.iExpansion = iExpansion;
				pacResult->Add(&sToken);
			}
			else
			{
				AppendArgumentTokens(pacArgument, psBody->uiFlags & PTF_LEADING_SPACE, pacResult);
			}
			continue;
		}

		sToken = *psBody;
		sToken.iExpansion = iExpansion;
		sToken.iParameter = -1;
		pacResult->Add(&sToken);
	}

	for (i = 0; i < acExpanded.NumElements(); i++)
	{
		acExpanded.Get(i)->Kill();
	}
	acExpanded.Kill();
	return !mpcPreprocessor->IsError();
}


//////////////////////////////////////////////////////////////////////////
//																		//
// The tokens with each ## done and the placemarkers gone, in pacFinal.	//
// ## is only an operator if it came from the body.  A token pasted is	//
// made by expansion iExpansion.  [cpp.concat]							//
//																		//
//////////////////////////////////////////////////////////////////////////
void CPPMacroExpander::PasteTokens(CArrayPreprocessedTokens* pacTokens, int iExpansion, CArrayPreprocessedTokens* pacFinal)
{
	CArrayPreprocessedTokens	acPasted;
	SPreprocessedToken*			psToken;
	SPreprocessedToken*			psLeft;
	SPreprocessedToken			sToken;
	size						i;
	CChars						szError;

	acPasted.Init();
	for (i = 0; i < pacTokens->NumElements(); i++)
	{
		psToken = pacTokens->Get(i);
		if (psToken->uiFlags & PTF_PASTE)
		{
			if ((acPasted.NumElements() > 0) && (i + 1 < pacTokens->NumElements()))
			{
				psLeft = acPasted.Tail();
				if (Paste(psLeft, pacTokens->Get(i + 1), iExpansion, &sToken))
				{
					*psLeft = sToken;
				}
				else
				{
					//What ## makes is one preprocessing token.  [cpp.concat] 3
					szError.Init("Pasting \"");
					psLeft->Append(&szError);
					szError.Append("\" and \"");
					pacTokens->Get(i + 1)->Append(&szError);
					szError.Append("\" doesn't make one token.");
					mpcPreprocessor->Error(psLeft, szError.Text());
					szError.Kill();
					acPasted.Add(pacTokens->Get(i + 1));
				}
				i++;
			}
			continue;
		}
		acPasted.Add(psToken);
	}

	for (i = 0; i < acPasted.NumElements(); i++)
	{
		psToken = acPasted.Get(i);
		if (psToken->uiKind != PTK_Placemarker)
		{
			sToken = *psToken;
			sToken.uiFlags &= ~(PTF_PASTE | PTF_STRINGIFY | PTF_START_OF_LINE);
			pacFinal->Add(&sToken);
		}
	}
	acPasted.Kill();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CPPMacroExpander::ExpandArgument(CArrayPreprocessedTokens* pacRaw, CArrayPreprocessedTokens* pacExpanded)
{
	CArrayPreprocessedTokens	acCopy;

	acCopy.Init();
	acCopy.Copy(pacRaw);
	ExpandTokens(&acCopy, pacExpanded);
	acCopy.Kill();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CPPMacroExpander::ExpandTokens(CArrayPreprocessedTokens* pacSource, CArrayPreprocessedTokens* pacDest)
{
	CArrayPreprocessedTokens	acPushedBack;
	SPreprocessedToken			sToken;
	size						iNumSources;
	uint8						uiPendingFlags;
	bool						bDefinedOperand;

	//Macro replaces the tokens on their own, "as if they formed the rest of the preprocessing file".  [cpp.subst]
	//pacSource is taken (left empty).
	mpcSources->SetAsidePushedBack(&acPushedBack);
	uiPendingFlags = muiPendingFlags;
	muiPendingFlags = 0;
	bDefinedOperand = mbDefinedOperand;
	mbDefinedOperand = false;

	iNumSources = mpcSources->NumSources();
	mpcSources->PushTokens(PPST_Argument, pacSource, -1);
	while (Next(&sToken))
	{
		pacDest->Add(&sToken);
	}

	while (mpcSources->NumSources() > iNumSources)
	{
		mpcPreprocessor->PopSource();
	}

	mpcSources->PutBackAside(&acPushedBack);
	muiPendingFlags = uiPendingFlags;
	mbDefinedOperand = bDefinedOperand;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CPPMacroExpander::Stringify(CArrayPreprocessedTokens* pacArgument, SPreprocessedToken* psResult)
{
	CChars				sz;
	size				i;
	size				j;
	SPreprocessedToken*	psToken;
	char				c;

	//Whitespace between tokens becomes one space.  " and \ in string and character literals are escaped, and a new line
	//in a raw string is \n, so that the result is a string.  [cpp.stringize]
	sz.Init("\"");
	for (i = 0; i < pacArgument->NumElements(); i++)
	{
		psToken = pacArgument->Get(i);
		if ((i > 0) && (psToken->uiFlags & (PTF_LEADING_SPACE | PTF_START_OF_LINE)))
		{
			sz.Append(' ');
		}

		if ((psToken->uiKind == PTK_String) || (psToken->uiKind == PTK_Character))
		{
			for (j = 0; j < psToken->uiLength; j++)
			{
				c = psToken->szText[j];
				if (c == '\n')
				{
					//A raw string's new line.
					sz.Append("\\n");
				}
				else if (c != '\r')
				{
					if ((c == '"') || (c == '\\'))
					{
						sz.Append('\\');
					}
					sz.Append(c);
				}
			}
		}
		else
		{
			psToken->Append(&sz);
		}
	}
	sz.Append('"');

	psResult->Init(PTK_String, mpcPreprocessor->GetOutput()->AddString(sz.Text(), sz.Length()), sz.Length(), NULL, -1, -1);
	psResult->uiFlags = PTF_OUTPUT_TEXT;
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The length of the identifier at sz, uiLength at most; 0 if there isn't
// one.
//
//////////////////////////////////////////////////////////////////////////
static size IdentifierLength(const char* sz, size uiLength)
{
	size	i;

	if ((uiLength == 0) || !IsIdentifierStart(sz[0]))
	{
		return 0;
	}
	for (i = 1; (i < uiLength) && IsIdentifierCharacter(sz[i]); i++)
	{
	}
	return i;
}


//////////////////////////////////////////////////////////////////////////
//
// The kind of the one preprocessing token sz spells, -1 if it is not
// exactly one token: what pasting two tokens must make.  [cpp.concat]
//
//////////////////////////////////////////////////////////////////////////
static int LexSingleToken(const char* sz, size uiLength)
{
	size	uiPrefix;
	size	uiQuoted;
	char	c;

	if (uiLength == 0)
	{
		return -1;
	}

	uiPrefix = IdentifierLength(sz, uiLength);
	if (uiPrefix == uiLength)
	{
		return PTK_Identifier;
	}

	c = sz[uiPrefix];
	if ((c == '"') || (c == '\''))
	{
		//A string or a character, after its prefix if it has one and before its user-defined suffix if it has one.
		if ((uiPrefix != 0) && !IsLiteralPrefix(sz, uiPrefix, c == '"'))
		{
			return -1;
		}
		uiQuoted = QuotedLiteralLength(sz, uiLength);
		if ((uiQuoted == 0) || ((uiQuoted != uiLength) && (uiQuoted + IdentifierLength(&sz[uiQuoted], uiLength - uiQuoted) != uiLength)))
		{
			return -1;
		}
		return (c == '"') ? PTK_String : PTK_Character;
	}
	if (uiPrefix != 0)
	{
		return -1;
	}

	if (((c >= '0') && (c <= '9')) || ((c == '.') && (uiLength > 1) && (sz[1] >= '0') && (sz[1] <= '9')))
	{
		return (PPNumberLength(sz, uiLength) == uiLength) ? PTK_Number : -1;
	}

	if (PunctuatorLength(sz, uiLength) == uiLength)
	{
		return PTK_Punctuator;
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CPPMacroExpander::Paste(SPreprocessedToken* psLeft, SPreprocessedToken* psRight, int iExpansion, SPreprocessedToken* psResult)
{
	CChars	sz;
	int		iKind;

	if (psLeft->uiKind == PTK_Placemarker)
	{
		*psResult = *psRight;
		psResult->uiFlags = (psRight->uiFlags & ~PTF_LEADING_SPACE) | (psLeft->uiFlags & PTF_LEADING_SPACE);
		return true;
	}

	if (psRight->uiKind == PTK_Placemarker)
	{
		*psResult = *psLeft;
		return true;
	}

	sz.Init();
	psLeft->Append(&sz);
	psRight->Append(&sz);
	iKind = LexSingleToken(sz.Text(), sz.Length());
	if (iKind < 0)
	{
		sz.Kill();
		return false;
	}

	//A pasted token is a new token; it may be a macro name.
	*psResult = *psLeft;
	psResult->szText = mpcPreprocessor->GetOutput()->AddString(sz.Text(), sz.Length());
	psResult->uiLength = (uint32)sz.Length();
	psResult->uiKind = (uint8)iKind;
	psResult->uiFlags = (psLeft->uiFlags & PTF_LEADING_SPACE) | PTF_OUTPUT_TEXT;
	psResult->iExpansion = iExpansion;
	sz.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CPPMacroExpander::ExpandSpecial(CDefine* pcDefine, SPreprocessedToken* psToken)
{
	SPPSource*		psSource;
	CChars			sz;
	const char*		szName;
	char*			szFileName;
	time_t			tNow;
	struct tm		sTime;
	struct tm*		psTime;
	char					szTime[64];
	size					i;
	static char*			aszMonths[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
	static char*			aszDays[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
	EPreprocessedTokenKind	eKind;
	SMacroExpansion*		psExpansion;
	int						iLine;

	//[cpp.predefined]  Macros the compiler would make, like __FUNCSIG__, are left as identifiers.
	szName = pcDefine->GetName();
	sz.Init();
	eKind = PTK_Number;
	if (StringCompare(szName, "__LINE__") == 0)
	{
		//The line of the outermost macro name written in the source, or of __LINE__ itself, as g++ does.
		iLine = psToken->iLine;
		psExpansion = mpcPreprocessor->GetOutput()->GetExpansion(psToken->iExpansion);
		while (psExpansion)
		{
			iLine = psExpansion->iLine;
			psExpansion = mpcPreprocessor->GetOutput()->GetExpansion(psExpansion->iParent);
		}
		psSource = mpcSources->GetCurrentFileSource();
		if (iLine < 0)
		{
			iLine = psSource ? psSource->iCurrentLine : 0;
		}
		sz.Append(iLine + 1 + (psSource ? psSource->iLineOffset : 0));
	}
	else if (StringCompare(szName, "__COUNTER__") == 0)
	{
		//A header that counts, or tells the time, is preprocessed every time.
		mpcPreprocessor->InvalidateRecordings();
		sz.Append(miCounter);
		miCounter++;
	}
	else if ((StringCompare(szName, "__FILE__") == 0) && mpcSources->GetCurrentFileSource() && !mpcSources->GetCurrentFileSource()->szLineFile.Empty())
	{
		//The name given by #line, as it was written.
		eKind = PTK_String;
		sz.Append(mpcSources->GetCurrentFileSource()->szLineFile);
	}
	else if (StringCompare(szName, "__FILE__") == 0)
	{
		eKind = PTK_String;
		szFileName = mpcSources->GetCurrentFile() ? mpcSources->GetCurrentFile()->FullName() : gszEmptyString;
		sz.Append('"');
		for (i = 0; szFileName[i] != '\0'; i++)
		{
			if ((szFileName[i] == '\\') || (szFileName[i] == '"'))
			{
				sz.Append('\\');
			}
			sz.Append(szFileName[i]);
		}
		sz.Append('"');
	}
	else if ((StringCompare(szName, "__DATE__") == 0) || (StringCompare(szName, "__TIME__") == 0) || (StringCompare(szName, "__TIMESTAMP__") == 0))
	{
		mpcPreprocessor->InvalidateRecordings();
		eKind = PTK_String;
		tNow = time(NULL);
		//The thread's own copy: units are preprocessed at the same time (CCPP65Builder::SetJobs), and localtime's is shared.
#ifdef _WIN32
		localtime_s(&sTime, &tNow);
#else
		localtime_r(&tNow, &sTime);
#endif
		psTime = &sTime;
		if (StringCompare(szName, "__DATE__") == 0)
		{
			snprintf(szTime, 64, "\"%s %2d %d\"", aszMonths[psTime->tm_mon], psTime->tm_mday, psTime->tm_year + 1900);
		}
		else if (StringCompare(szName, "__TIME__") == 0)
		{
			snprintf(szTime, 64, "\"%02d:%02d:%02d\"", psTime->tm_hour, psTime->tm_min, psTime->tm_sec);
		}
		else
		{
			snprintf(szTime, 64, "\"%s %s %2d %02d:%02d:%02d %d\"", aszDays[psTime->tm_wday], aszMonths[psTime->tm_mon], psTime->tm_mday, psTime->tm_hour, psTime->tm_min, psTime->tm_sec, psTime->tm_year + 1900);
		}
		sz.Append(szTime);
	}
	else
	{
		sz.Kill();
		psToken->uiFlags |= PTF_NO_EXPAND;
		return;
	}

	psToken->szText = mpcPreprocessor->GetOutput()->AddString(sz.Text(), sz.Length());
	psToken->uiLength = (uint32)sz.Length();
	psToken->uiKind = (uint8)eKind;
	psToken->uiFlags |= PTF_OUTPUT_TEXT;
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CPPMacroExpander::SkipPragmaOperator(void)
{
	SPreprocessedToken	sToken;
	int					iDepth;

	//_Pragma("...") is the operator form of #pragma.  [cpp.pragma.op]  The pragma is ignored.
	if (!PeekOpenParenthesis())
	{
		return false;
	}

	iDepth = 1;
	while (mpcPreprocessor->NextRaw(&sToken))
	{
		if (sToken.IsPunctuator("("))
		{
			iDepth++;
		}
		else if (sToken.IsPunctuator(")"))
		{
			iDepth--;
			if (iDepth == 0)
			{
				return true;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
CArrayPreprocessedTokens* CPPMacroExpander::GetBody(CDefine* pcDefine)
{
	if (!pcDefine->IsBodyParted())
	{
		PartBody(pcDefine);
		pcDefine->SetBodyParted();
	}
	return pcDefine->GetBody();
}


//////////////////////////////////////////////////////////////////////////
//
// The macros touching the ends of the replacement list's literals are
// parted from them, as on any other line (LiteralBeforeMacro), when the
// macro is first expanded: a macro defined after it counts.  The name
// is a token of its own, not a parameter.
//
//////////////////////////////////////////////////////////////////////////
void CPPMacroExpander::PartBody(CDefine* pcDefine)
{
	CArrayPreprocessedTokens*	pacBody;
	SPreprocessedToken*			psToken;
	SPreprocessedToken			sName;
	size						uiLiteral;
	size						i;

	pacBody = pcDefine->GetBody();
	for (i = 0; i < pacBody->NumElements(); i++)
	{
		psToken = pacBody->Get(i);
		if ((psToken->uiKind != PTK_String) && (psToken->uiKind != PTK_Character))
		{
			continue;
		}
		uiLiteral = mpcPreprocessor->LiteralBeforeMacro(psToken->szText, psToken->uiLength);
		if (uiLiteral != 0)
		{
			sName.Init(PTK_Identifier, psToken->szText + uiLiteral, psToken->uiLength - uiLiteral, psToken->pcFile, psToken->iLine, psToken->iColumn + (int)uiLiteral);
			psToken->uiLength = (uint32)uiLiteral;
			pacBody->InsertAt(&sName, i + 1);
			i++;
		}
	}
}
