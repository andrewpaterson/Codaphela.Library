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
#ifndef __MARKUP_DOC_H__
#define __MARKUP_DOC_H__
#include "FreeList.h"
#include "MarkupTag.h"
#include "ArrayTemplatePtr.h"
#include "ArrayChars.h"


class CMarkupReference;
typedef CArrayTemplatePtr<CMarkupReference>	CArrayMarkupReference;


class CMarkupSubstitute;
typedef CArrayTemplatePtr<CMarkupSubstitute>	CArrayMarkupSubstitute;


class CMarkup;
//A markup document: its root tag, its comments and its references.
class CMarkupDoc
{
public:
	CMarkupTag*				mpcRootTag;
	CArrayMarkupReference	macRefs;
	CArrayMarkupSubstitute	macSubstitutes;
	CMarkup*				mpcMarkup;
	bool					mbFixing;  //FixReferences is joining this document's references.
	CArrayChars				maszComments;  //Before the root element, without their <!-- and -->, so that a file written again can keep them.

	void			Init(CMarkup* pcMarkup);
	void			Kill(void);

	CMarkupTag*		GetRootTag(void) const;
	CMarkupTag*		SetRootTag(const char* szTagName);

	CMarkupTag*		AppendTag(CMarkupTag* pcCurrent, const char* szTagName, lsize iLine, lsize iColumn);

	bool			Is(const char* szName);
	void			AddReference(CMarkupReference* pcRef);
	bool			FixReferences(void);

	void			AddSubstitute(CMarkupSubstitute* pcSubstitute);
	CMarkupSubstitute*	GetSubstitute(char* szName);

	CMarkup*		GetMarkup(void) const;

	void			AddComment(const char* szText, lsize uiLength);
	size			NumComments(void) const;
	char*			GetComment(size uiIndex);

	size			Print(CChars* psz);
	size			Print(CChars* psz, size iDepth, size iLine);
	void			Dump(void);
};


#endif // __MARKUP_DOC_H__


