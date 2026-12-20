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
#ifndef __XML_ENTITY_H__
#define __XML_ENTITY_H__
#include "Chars.h"


enum EXMLEntityType
{
	XET_Internal,
	XET_External,
	XET_ExternalFile,
};


//An entity an XML document's DOCTYPE declares: its name and what it stands for.
class CXMLEntity
{
public:
	CCharsImmutable		mszName;
	CChars				mszValue;
	EXMLEntityType		meType;

	void	Init(const char* szName, const char* szValue, EXMLEntityType eType);
	void	Kill(void);
};


typedef	CArrayTemplate<CXMLEntity>	CArrayXMLEntity;


#endif // __XML_ENTITY_H__

