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
#include "BaseLib/Numbers.h"
#include "BaseLib/FNVHash.h"
#include "CPPErrors.h"
#include "CPPNameCharacters.h"
#include "Punctuators.h"
#include "SourceFile.h"
#include "PreprocessedTokens.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void SPreprocessedToken::Init(EPreprocessedTokenKind eKind, const char* szText, size uiLength, CSourceFile* pcFile, int iLine, int iColumn)
{
	this->szText = szText;
	this->uiLength = (uint32)uiLength;
	uiKind = (uint8)eKind;
	uiFlags = 0;
	iParameter = -1;
	this->pcFile = pcFile;
	this->iLine = iLine;
	this->iColumn = iColumn;
	iExpansion = -1;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool SPreprocessedToken::Is(char* szText)
{
	size	uiLength;

	uiLength = strlen(szText);
	if (uiLength != this->uiLength)
	{
		return false;
	}
	return memcmp(this->szText, szText, uiLength) == 0;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool SPreprocessedToken::IsPunctuator(char* szText)
{
	if (uiKind != PTK_Punctuator)
	{
		return false;
	}
	return Is(szText);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool SPreprocessedToken::IsIdentifier(void) const
{
	return uiKind == PTK_Identifier;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool SPreprocessedToken::HasLeadingSpace(void) const
{
	return (uiFlags & PTF_LEADING_SPACE) != 0;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool SPreprocessedToken::IsStartOfLine(void) const
{
	return (uiFlags & PTF_START_OF_LINE) != 0;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void SPreprocessedToken::Append(CChars* psz)
{
	psz->Append(szText, uiLength);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CPreprocessedTokens::Init(void)
{
	mpsMallocators = NULL;
	mbFullPathErrors = false;
	InitArrays();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CPreprocessedTokens::Kill(void)
{
	KillArrays();
	mpsMallocators = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Empty, with the same allocators.
//
//////////////////////////////////////////////////////////////////////////
void CPreprocessedTokens::Clear(void)
{
	KillArrays();
	InitArrays();
}


//////////////////////////////////////////////////////////////////////////
//
// Empties the tokens, which are then allocated by psMallocators' (NULL for
// the system allocator).  The tokens' memory goes back to the allocators
// they were made by.
//
//////////////////////////////////////////////////////////////////////////
void CPreprocessedTokens::SetMallocators(SPreprocessedTokensMallocators* psMallocators)
{
	KillArrays();
	mpsMallocators = psMallocators;
	InitArrays();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPreprocessedTokens::InitArrays(void)
{
	if (mpsMallocators)
	{
		macTokens.Init(mpsMallocators->pcTokens);
		macExpansions.Init(mpsMallocators->pcExpansions);
		macInactiveRegions.Init(mpsMallocators->pcInactiveRegions);
		macDirectiveLines.Init(mpsMallocators->pcDirectiveLines);
	}
	else
	{
		macTokens.Init();
		macExpansions.Init();
		macInactiveRegions.Init();
		macDirectiveLines.Init();
	}
	macLineDirectives.Init();
	macMacroPlaces.Init();
	mcStrings.Init(4 KB);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPreprocessedTokens::KillArrays(void)
{
	mcStrings.Kill();
	macMacroPlaces.Kill();
	macLineDirectives.Kill();
	macDirectiveLines.Kill();
	macInactiveRegions.Kill();
	macExpansions.Kill();
	macTokens.Kill();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SPreprocessedToken* CPreprocessedTokens::Add(SPreprocessedToken* psToken)
{
	return macTokens.Add(psToken);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CPreprocessedTokens::NumTokens(void) const
{
	return macTokens.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SPreprocessedToken* CPreprocessedTokens::Get(size iIndex)
{
	return macTokens.Get(iIndex);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
int CPreprocessedTokens::AddExpansion(const char* szName, size uiNameLength, CSourceFile* pcFile, int iLine, int iColumn, int iParent)
{
	SMacroExpansion*	psExpansion;
	size				iIndex;

	psExpansion = macExpansions.AddGetIndex(&iIndex);
	psExpansion->szName = szName;
	psExpansion->uiNameLength = (uint32)uiNameLength;
	psExpansion->pcFile = pcFile;
	psExpansion->iLine = iLine;
	psExpansion->iColumn = iColumn;
	psExpansion->iParent = iParent;
	return (int)iIndex;
}


//////////////////////////////////////////////////////////////////////////
//
// A place a macro's name is written (SMacroPlace), copied.
//
//////////////////////////////////////////////////////////////////////////
void CPreprocessedTokens::AddMacroPlace(SMacroPlace* psPlace)
{
	macMacroPlaces.Add(psPlace);
}


size CPreprocessedTokens::NumMacroPlaces(void) const { return macMacroPlaces.NumElements(); }
SMacroPlace* CPreprocessedTokens::GetMacroPlace(size iIndex) { return macMacroPlaces.SafeGet(iIndex); }


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CPreprocessedTokens::NumExpansions(void) const
{
	return macExpansions.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SMacroExpansion* CPreprocessedTokens::GetExpansion(size iIndex)
{
	return macExpansions.SafeGet(iIndex);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CPreprocessedTokens::AddInactiveLine(CSourceFile* pcFile, int iLine)
{
	SInactiveRegion*	psRegion;

	//Consecutive skipped lines join into one region.
	psRegion = macInactiveRegions.Tail();
	if (psRegion && (psRegion->pcFile == pcFile) && (iLine >= psRegion->iStartLine) && (iLine <= psRegion->iEndLine + 1))
	{
		if (iLine > psRegion->iEndLine)
		{
			psRegion->iEndLine = iLine;
		}
		return;
	}

	psRegion = macInactiveRegions.Add();
	psRegion->pcFile = pcFile;
	psRegion->iStartLine = iLine;
	psRegion->iEndLine = iLine;
}


//////////////////////////////////////////////////////////////////////////
//
// As AddInactiveLine for each line from iStartLine to iEndLine.
//
//////////////////////////////////////////////////////////////////////////
void CPreprocessedTokens::AddInactiveLines(CSourceFile* pcFile, int iStartLine, int iEndLine)
{
	SInactiveRegion*	psRegion;

	AddInactiveLine(pcFile, iStartLine);
	psRegion = macInactiveRegions.Tail();
	if (iEndLine > psRegion->iEndLine)
	{
		psRegion->iEndLine = iEndLine;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CPreprocessedTokens::NumInactiveRegions(void) const
{
	return macInactiveRegions.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SInactiveRegion* CPreprocessedTokens::GetInactiveRegion(size iIndex)
{
	return macInactiveRegions.SafeGet(iIndex);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CPreprocessedTokens::AddDirectiveLine(CSourceFile* pcFile, int iLine, bool bActive)
{
	SDirectiveLine*	psLine;

	psLine = macDirectiveLines.Add();
	psLine->pcFile = pcFile;
	psLine->iLine = iLine;
	psLine->bActive = bActive;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CPreprocessedTokens::NumDirectiveLines(void) const
{
	return macDirectiveLines.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SDirectiveLine* CPreprocessedTokens::GetDirectiveLine(size iIndex)
{
	return macDirectiveLines.SafeGet(iIndex);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
char* CPreprocessedTokens::AddString(const char* szText, size uiLength)
{
	return mcStrings.AddString(szText, uiLength);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
char* CPreprocessedTokens::Print(CChars* psz)
{
	size				i;
	SPreprocessedToken*	psToken;
	SPreprocessedToken*	psPrevious;

	psPrevious = NULL;
	for (i = 0; i < macTokens.NumElements(); i++)
	{
		psToken = macTokens.Get(i);
		if (psPrevious)
		{
			if (psToken->IsStartOfLine())
			{
				psz->AppendNewLine();
			}
			else if (psToken->HasLeadingSpace() || PreprocessedTokensNeedSpace(psPrevious, psToken))
			{
				psz->Append(' ');
			}
		}
		psToken->Append(psz);
		psPrevious = psToken;
	}

	if (psPrevious)
	{
		psz->AppendNewLine();
	}
	return psz->Text();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CPreprocessedTokens::Dump(void)
{
	CChars	sz;

	sz.Init();
	Print(&sz);
	sz.DumpKill();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool PreprocessedTokensNeedSpace(SPreprocessedToken* psLeft, SPreprocessedToken* psRight)
{
	char	c;
	char	cLast;
	char	sz[8];

	//Printing two tokens next to each other must not make different tokens when the output is read back.
	c = psRight->szText[0];
	cLast = psLeft->szText[psLeft->uiLength - 1];
	if ((psLeft->uiKind == PTK_Identifier) || (psLeft->uiKind == PTK_Number))
	{
		if ((psRight->uiKind == PTK_Identifier) || (psRight->uiKind == PTK_Number) || (psRight->uiKind == PTK_Character) || (psRight->uiKind == PTK_String))
		{
			return true;
		}
		if (psLeft->uiKind == PTK_Number)
		{
			if (c == '.')
			{
				return true;
			}
			if (((c == '+') || (c == '-')) && IsPPNumberExponent(cLast))
			{
				return true;
			}
		}
		return false;
	}

	if (psLeft->uiKind == PTK_Punctuator)
	{
		if ((psRight->uiKind == PTK_Number) && (cLast == '.'))
		{
			return true;
		}

		if ((psRight->uiKind == PTK_Punctuator) || (psRight->uiKind == PTK_Other))
		{
			if (psLeft->uiLength >= 4)
			{
				return false;
			}
			memcpy(sz, psLeft->szText, psLeft->uiLength);
			sz[psLeft->uiLength] = c;
			if ((cLast == '/') && ((c == '/') || (c == '*')))
			{
				return true;
			}
			return IsPunctuatorPrefix(sz, psLeft->uiLength + 1);
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A #line whose next line is iLine: errors from there on are reported at
// their line plus iOffset, and in the file szQuotedName names as it was
// written (quotes and all; empty for the file's own).
//
//////////////////////////////////////////////////////////////////////////
void CPreprocessedTokens::AddLineDirective(CSourceFile* pcFile, int iLine, int iOffset, const char* szQuotedName)
{
	SLineDirective*	psDirective;
	size			uiLength;
	char*			szName;

	psDirective = macLineDirectives.Add();
	psDirective->pcFile = pcFile;
	psDirective->iLine = iLine;
	psDirective->iOffset = iOffset;
	psDirective->szName = NULL;
	uiLength = strlen(szQuotedName);
	if (uiLength >= 2)
	{
		szName = AddString(&szQuotedName[1], uiLength - 2);
		psDirective->szName = szName;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CPreprocessedTokens::NumLineDirectives(void) const
{
	return macLineDirectives.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SLineDirective* CPreprocessedTokens::GetLineDirective(size iIndex)
{
	return macLineDirectives.SafeGet(iIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// Every error at these tokens names its file by its full path, as the
// preprocessor's do with CCPPPreprocessor::SetFullPathErrors, which sets
// it: the parser's and the check's too, so a code model can tell apart
// files of the same name.
//
//////////////////////////////////////////////////////////////////////////
void CPreprocessedTokens::SetFullPathErrors(bool bFullPaths)
{
	mbFullPathErrors = bFullPaths;
}


//////////////////////////////////////////////////////////////////////////
//
// Where #line says line *piLine of pcFile is: the last #line above it in
// the file (a file included again has its directives after the last time's)
// changes *piLine and, if it named one, *pszFile.  Otherwise they are left.
//
//////////////////////////////////////////////////////////////////////////
void CPreprocessedTokens::ReportedPosition(CSourceFile* pcFile, const char** pszFile, int* piLine)
{
	SLineDirective*	psDirective;
	size			ui;

	for (ui = macLineDirectives.NumElements(); ui > 0; ui--)
	{
		psDirective = macLineDirectives.Get(ui - 1);
		if ((psDirective->pcFile == pcFile) && (psDirective->iLine <= *piLine))
		{
			*piLine += psDirective->iOffset;
			if (psDirective->szName)
			{
				*pszFile = psDirective->szName;
			}
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An error at psToken, where #line says that is.  iToken is what the error
// remembers as its token.  With bFullPath, or once the tokens were made
// so (SetFullPathErrors), its file is named by its full path, not its
// name (CCPPPreprocessor::SetFullPathErrors).
//
//////////////////////////////////////////////////////////////////////////
void CPreprocessedTokens::AddError(CCPPErrors* pcErrors, SPreprocessedToken* psToken, int iToken, const char* szMessage, const char* szDetail, bool bFullPath)
{
	const char*	szFile;
	int			iLine;

	if (!psToken->pcFile)
	{
		pcErrors->Add(NULL, psToken->iLine, psToken->iColumn, iToken, szMessage, szDetail);
		return;
	}
	szFile = (bFullPath || mbFullPathErrors) ? psToken->pcFile->FullName() : psToken->pcFile->ShortName();
	iLine = psToken->iLine;
	ReportedPosition(psToken->pcFile, &szFile, &iLine);
	pcErrors->Add(szFile, iLine, psToken->iColumn, iToken, szMessage, szDetail);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CPreprocessedTokenCursor::Init(CArrayPreprocessedTokens* pacTokens)
{
	mpacTokens = pacTokens;
	muiToken = 0;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SPreprocessedToken* CPreprocessedTokenCursor::Peek(void)
{
	return mpacTokens->SafeGet(muiToken);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CPreprocessedTokenCursor::Next(void)
{
	if (muiToken < mpacTokens->NumElements())
	{
		muiToken++;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CPreprocessedTokenCursor::GetPosition(void) const
{
	return muiToken;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CPreprocessedTokenCursor::SetPosition(size uiToken)
{
	muiToken = uiToken;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CPreprocessedTokenCursor::GetIdentifier(CExternalString* pcIdentifier)
{
	SPreprocessedToken*	psToken;

	psToken = Peek();
	if ((psToken == NULL) || !psToken->IsIdentifier())
	{
		return false;
	}
	pcIdentifier->Init(psToken->szText, psToken->uiLength);
	Next();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CPreprocessedTokenCursor::GetExactIdentifier(const char* szIdentifier)
{
	SPreprocessedToken*	psToken;

	psToken = Peek();
	if ((psToken == NULL) || !psToken->IsIdentifier() || (psToken->uiLength != StrLen(szIdentifier)) || (memcmp(psToken->szText, szIdentifier, psToken->uiLength) != 0))
	{
		return false;
	}
	Next();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The punctuator, after white space or not.
//
//////////////////////////////////////////////////////////////////////////
bool CPreprocessedTokenCursor::GetPunctuator(const char* szPunctuator)
{
	SPreprocessedToken*	psToken;

	psToken = Peek();
	if ((psToken == NULL) || !psToken->IsPunctuator((char*)szPunctuator))
	{
		return false;
	}
	Next();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The punctuator only if no white space comes before it: a macro is
// function-like when ( touches its name.  [cpp.replace] 10
//
//////////////////////////////////////////////////////////////////////////
bool CPreprocessedTokenCursor::GetTouchingPunctuator(const char* szPunctuator)
{
	SPreprocessedToken*	psToken;

	psToken = Peek();
	if ((psToken == NULL) || psToken->HasLeadingSpace())
	{
		return false;
	}
	return GetPunctuator(szPunctuator);
}


//////////////////////////////////////////////////////////////////////////
//
// A hash of a token's file and place, or a macro expansion's: the file by its
// name, hashed again only when it isn't the last one's (*ppcLast, and its
// hash *pulliFile).
//
//////////////////////////////////////////////////////////////////////////
static uint64 PreprocessedPlaceHash(uint64 ulliHash, CSourceFile* pcFile, int32 iLine, int32 iColumn, CSourceFile** ppcLast, uint64* pulliFile)
{
	if (pcFile != *ppcLast)
	{
		*ppcLast = pcFile;
		*pulliFile = pcFile ? FNVHash64(pcFile->FullName(), strlen(pcFile->FullName())) + (pcFile->IsSystemFile() ? 1 : 0) : 0;
	}
	ulliHash = FNVMix64(ulliHash, *pulliFile);
	return FNVMix64(ulliHash, ((uint64)(uint32)iLine << 32) | (uint32)iColumn);
}


//////////////////////////////////////////////////////////////////////////
//
// A hash of all a unit's tokens say to what is compiled from them: each one's
// text, kind and place, the macros it came from and the #lines.  Another
// version of a file the unit includes, or other defines, give another
// unless they make no difference to the unit.
//
//////////////////////////////////////////////////////////////////////////
uint64 CPreprocessedTokens::GetHash(void)
{
	SPreprocessedToken*	psToken;
	SMacroExpansion*	psExpansion;
	SLineDirective*		psLine;
	CSourceFile*		pcLast;
	uint64				ulliFile;
	uint64				ulliHash;
	size				i;

	pcLast = NULL;
	ulliFile = 0;
	ulliHash = FNVMix64(FNV_HASH64_START, macTokens.NumElements());
	for (i = 0; i < macTokens.NumElements(); i++)
	{
		psToken = macTokens.Get(i);
		ulliHash = FNVHash64(psToken->szText, psToken->uiLength, ulliHash);
		ulliHash = FNVMix64(ulliHash, ((uint64)psToken->uiLength << 32) | ((uint32)psToken->uiKind << 24) | ((uint32)psToken->uiFlags << 16) | (uint16)psToken->iParameter);
		ulliHash = FNVMix64(ulliHash, (uint32)psToken->iExpansion);
		ulliHash = PreprocessedPlaceHash(ulliHash, psToken->pcFile, psToken->iLine, psToken->iColumn, &pcLast, &ulliFile);
	}
	for (i = 0; i < macExpansions.NumElements(); i++)
	{
		psExpansion = macExpansions.Get(i);
		ulliHash = FNVHash64(psExpansion->szName, psExpansion->uiNameLength, ulliHash);
		ulliHash = FNVMix64(ulliHash, (uint32)psExpansion->iParent);
		ulliHash = PreprocessedPlaceHash(ulliHash, psExpansion->pcFile, psExpansion->iLine, psExpansion->iColumn, &pcLast, &ulliFile);
	}
	for (i = 0; i < macLineDirectives.NumElements(); i++)
	{
		psLine = macLineDirectives.Get(i);
		ulliHash = FNVHash64(psLine->szName, psLine->szName ? strlen(psLine->szName) : 0, ulliHash);
		ulliHash = PreprocessedPlaceHash(ulliHash, psLine->pcFile, psLine->iLine, psLine->iOffset, &pcLast, &ulliFile);
	}
	return ulliHash;
}
