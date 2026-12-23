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
#ifndef __MARKUP_REFERENCE_H__
#define __MARKUP_REFERENCE_H__
#include "MarkupSubstitute.h"
#include "MarkupBase.h"


//A place in a markup tree that stands for an entity's substitute.
class CMarkupReference : public CMarkupBase
{
public:
};


//A reference joined to a text substitute: it reads as that text.
class CMarkupRefText : public CMarkupReference
{
public:
	CMarkupSubText*	mpcRef;

	void	Init(CMarkupSubText* pcRef, CMarkupTag* pcParent);
	void	Kill(void) override;

	size	Print(CChars* psz, size iDepth, size iLine) override;
};


class CMarkupTag;
//A reference joined to a document substitute: it reads as that root tag.
class CMarkupRefDoc : public CMarkupReference
{
public:
	CMarkupSubDoc*	mpcRef;

	void			Init(CMarkupSubDoc* pcRef, CMarkupTag* pcParent);
	void			Kill(void) override;

	bool			Is(const char* szName);
	CMarkupTag*		GetRootTag(void) const;
	size			Print(CChars* psz, size iDepth, size iLine) override;
};


//A reference as the parser found it: an entity's name, not yet joined.
class CMarkupNamedRef : public CMarkupReference
{
public:
	CCharsImmutable		mszName;

	void		Init(const char* szName, CMarkupTag* pcParent);
	void		Kill(void) override;

	size		Print(CChars* psz, size iDepth, size iLine) override;
};


#endif // __MARKUP_REFERENCE_H__

