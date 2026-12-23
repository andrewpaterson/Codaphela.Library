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
#ifndef __MARKUP_SUBSTITUTE_H__
#define __MARKUP_SUBSTITUTE_H__
#include "Chars.h"
#include "MarkupDoc.h"


enum EMarkupSubstituteType
{
	MST_Text,
	MST_Doc,
};


//What an entity's name stands for in a markup tree, counted by its users.
class CMarkupSubstitute : public CKillable
{
public:
	CCharsImmutable			mszName;
	EMarkupSubstituteType	meType;
	size					miReferences;

			void	Init(const char* szName, EMarkupSubstituteType eType);
			void	Kill(void) override;

			void	AddRef(void);
			bool	RemoveRef(void);
	virtual void	RemoveAndKill(void);  //Remove a reference and kill the MarkupSubText if the reference count goes to zero.

			bool	Is(const char* szName);
			bool	IsText(void) const;
			bool	IsDoc(void) const;
};


class CMarkup;
//A substitute that is text: an internal entity's value.
class CMarkupSubText : public CMarkupSubstitute
{
public:
	CChars		mszText;
	CMarkup*	mpcMarkup;

	void	Init(const char* szName, const char* szText);
	void	Kill(void) override;
};


//A substitute that is a document: an external entity's file, parsed.
class CMarkupSubDoc : public CMarkupSubstitute
{
public:
	CMarkupDoc*		mpcDoc;
	CMarkup*		mpcMarkup;

	void	Init(const char* szName, CMarkupDoc* pcDoc);
	void	Kill(void) override;
};


#endif // __MARKUP_SUBSTITUTE_H__

