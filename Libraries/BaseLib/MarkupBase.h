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
#ifndef __MARKUP_BASE_H__
#define __MARKUP_BASE_H__
#include "Chars.h"


enum EMarkupType
{
	MUT_Unknown,
	MUT_Tag,
	MUT_Text,
	MUT_RefDoc,
	MUT_RefText,
	MUT_NamedRef,
};


class CMarkupTag;
class CMarkupDoc;
//A node of a markup tree: a tag, a text or a reference.
class CMarkupBase : public CKillable
{
public:
	EMarkupType		meType;
	CMarkupTag*		mpcParent;
	CMarkupDoc*		mpcDoc;

	lsize			miLine;
	lsize			miColumn;

public:
			void	Init(EMarkupType eType, CMarkupTag* pcParent);

			bool	IsTag(void) const;
			bool	IsText(void) const;
			bool	IsRefDoc(void) const;
			bool	IsRefText(void) const;
			bool	IsNamedRef(void) const;

			lsize	GetLine(void) const;
			lsize	GetColumn(void) const;
			void	SetLineAndColumn(lsize iLine, lsize iColumn);

			void	ReplaceIllegalChars(CChars* pszMutableSource);
			size	Print(CChars* pszDest, CChars* pszMutableSource, size iDepth, size iLine, bool bAllowSameLine);

	virtual size	Print(CChars* psz, size iDepth, size iLine) =0;
};


#endif // __MARKUP_BASE_H__

