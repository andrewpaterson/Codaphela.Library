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
#include "ArrayElementNotFound.h"
#include "MarkupBase.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection MemberNotInitialised: CMarkup sets mpcDoc as it allocates the node, before Init.
void CMarkupBase::Init(EMarkupType eType, CMarkupTag* pcParent)
{
	meType = eType;
	mpcParent = pcParent;
	miLine = ARRAY_LARGE_ELEMENT_NOT_FOUND;
	miColumn = ARRAY_LARGE_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMarkupBase::IsTag(void) const
{
	return meType == MUT_Tag;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMarkupBase::IsText(void) const
{
	return meType == MUT_Text;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMarkupBase::IsRefDoc(void) const
{
	return meType == MUT_RefDoc;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMarkupBase::IsRefText(void) const
{
	return meType == MUT_RefText;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMarkupBase::IsNamedRef(void) const
{
	return meType == MUT_NamedRef;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CMarkupBase::GetLine(void) const
{
	return miLine;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CMarkupBase::GetColumn(void) const
{
	return miColumn;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMarkupBase::SetLineAndColumn(lsize iLine, lsize iColumn)
{
	miLine = iLine;
	miColumn = iColumn;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CMarkupBase::Print(CChars* pszDest, CChars* pszMutableSource, size iDepth, size iLine, bool bAllowSameLine)
{
	size				iNewLines;
	CChars				szPadding;

	iNewLines = pszMutableSource->CountNewLines();
	if ((iNewLines == 0) && (bAllowSameLine))
	{
		iLine--;
		pszDest->RemoveLastCharacter();
		ReplaceIllegalChars(pszMutableSource);
		pszDest->Append(pszMutableSource->Text());
	}
	else
	{
		szPadding.Init();
		szPadding.Append(' ', iDepth*2);
		pszMutableSource->PassifyNewlines();
		pszMutableSource->StripWhitespace(true);
		iNewLines = pszMutableSource->CountNewLines();
		pszMutableSource->Insert(0, &szPadding);
		szPadding.Insert(0, '\n');
		pszMutableSource->Replace("\n", szPadding.Text());
		szPadding.Kill();
		ReplaceIllegalChars(pszMutableSource);
		iLine += iNewLines;
		iLine++;
		pszMutableSource->AppendNewLine();
		pszDest->Append(pszMutableSource->Text());
	}
	return iLine;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMarkupBase::ReplaceIllegalChars(CChars* pszMutableSource)
{
	pszMutableSource->Replace("&", "&amp;");
	pszMutableSource->Replace("<", "&lt;");
	pszMutableSource->Replace(">", "&gt;");
	pszMutableSource->Replace("\'", "&apos;");
	pszMutableSource->Replace("\"", "&quot;");
}

