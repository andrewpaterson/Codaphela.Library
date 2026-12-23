/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela KicadLib

Codaphela KicadLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela KicadLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela KicadLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "KicadSchemSheet.h"
#include "KicadSchemSheetUse.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CKicadSchemSheetUse::Init(const char* szRootUuid)
{
	mszPath.Init("/");
	mszPath.Append(szRootUuid);
	mpcSheet = NULL;
	mpcDrawnIn = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CKicadSchemSheetUse::Init(CKicadSchemSheetUse* pcDrawnIn, CKicadSchemSheet* pcSheet)
{
	mszPath.Init(pcDrawnIn->GetPath());
	mszPath.Append('/');
	mszPath.Append(pcSheet->GetUuid());
	mpcSheet = pcSheet;
	mpcDrawnIn = pcDrawnIn;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CKicadSchemSheetUse::Kill(void)
{
	mpcDrawnIn = NULL;
	mpcSheet = NULL;
	mszPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CKicadSchemSheetUse::GetPath(void) const
{
	return mszPath.Text();
}


//////////////////////////////////////////////////////////////////////////
//
// The field of the sheet, or of the nearest sheet it's drawn in that has
// it.  NULL if none has: a root has no fields.
//
//////////////////////////////////////////////////////////////////////////
const char* CKicadSchemSheetUse::GetField(const char* szName)
{
	CKicadSchemSheetUse*	pcUse;
	const char*				szValue;

	for (pcUse = this; pcUse->mpcSheet != NULL; pcUse = pcUse->mpcDrawnIn)
	{
		szValue = pcUse->mpcSheet->GetProperties()->GetValue(szName);
		if (szValue != NULL)
		{
			return szValue;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Puts the values in for the variables (${Name}) in the fields of one of
// the schematic's symbols or sheets: another of its own fields or, as it
// has none of the name, the use's (GetField).  Any other is left as it is,
// a path variable's (see CKicadPathVariables) among them.
//
//////////////////////////////////////////////////////////////////////////
void CKicadSchemSheetUse::Expand(CKicadSchemProperties* pcProperties)
{
	size					i;
	CKicadSchemProperty*	pcProperty;
	CChars					szValue;

	for (i = 0; i < pcProperties->NumProperties(); i++)
	{
		pcProperty = pcProperties->GetProperty(i);
		szValue.Init();
		if (ExpandText(&szValue, pcProperties, pcProperty))
		{
			pcProperty->SetValue(szValue.Text());
		}
		szValue.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The property's value with its variables put in, appended to pszDest.
// False if it uses none that has a value.
//
//////////////////////////////////////////////////////////////////////////
bool CKicadSchemSheetUse::ExpandText(CChars* pszDest, CKicadSchemProperties* pcProperties, CKicadSchemProperty* pcProperty)
{
	const char*				sz;
	const char*				szStart;
	const char*				szEnd;
	const char*				szValue;
	CKicadSchemProperty*	pcOwn;
	CChars					szName;
	bool					bExpanded;

	bExpanded = false;
	sz = pcProperty->GetValue();
	szStart = strstr(sz, "${");
	while (szStart != NULL)
	{
		szEnd = strchr(szStart, '}');
		if (szEnd == NULL)
		{
			break;
		}
		szName.Init();
		szName.AppendSubString(szStart + 2, szEnd);
		pcOwn = pcProperties->Get(szName.Text());
		szValue = ((pcOwn != NULL) && (pcOwn != pcProperty)) ? pcOwn->GetValue() : GetField(szName.Text());
		szName.Kill();

		pszDest->AppendSubString(sz, szStart);
		if (szValue != NULL)
		{
			pszDest->Append(szValue);
			bExpanded = true;
		}
		else
		{
			pszDest->AppendSubString(szStart, szEnd + 1);
		}
		sz = szEnd + 1;
		szStart = strstr(sz, "${");
	}
	pszDest->Append(sz);
	return bExpanded;
}

