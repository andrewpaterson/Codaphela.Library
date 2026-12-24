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
#include "CharsHelper.h"
#include "StdRandom.h"
#include "IntegerHelper.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCharsHelper::Intersect(CArrayChars* paszDest, CArrayChars* paszLeft, CArrayChars* paszRight)
{
	CArrayChars*	paszIterate;
	CArrayChars		aszSorted;
	size			i;
	size			iNumElements;
	CChars*			psz;
	size			iIndex;

	if (paszLeft->NumElements() > paszRight->NumElements())
	{
		aszSorted.Init(paszLeft);
		paszIterate = paszRight;
	}
	else
	{
		aszSorted.Init(paszRight);
		paszIterate = paszLeft;
	}
	aszSorted.QuickSort();

	iNumElements = paszIterate->NumElements();
	for (i = 0; i < iNumElements; i++)
	{
		psz = paszIterate->Get(i);
		iIndex = aszSorted.FindInSorted(psz);
		if (iIndex != ARRAY_ELEMENT_NOT_FOUND)
		{
			paszDest->InsertIntoSorted(psz);
		}
	}
	aszSorted.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCharsHelper::InverseIntersect(CArrayChars* paszDest, CArrayChars* paszLeft, CArrayChars* paszRight)
{
	CArrayChars	aszIntersection;
	size		i;
	CChars*		psz;
	size		iIndex;

	aszIntersection.Init();
	Intersect(&aszIntersection, paszLeft, paszRight);

	for (i = 0; i < paszLeft->NumElements(); i++)
	{
		psz = paszLeft->Get(i);
		iIndex = aszIntersection.FindInSorted(psz);
		if (iIndex == ARRAY_ELEMENT_NOT_FOUND)
		{
			paszDest->Add(psz);
		}
	}

	for (i = 0; i < paszRight->NumElements(); i++)
	{
		psz = paszRight->Get(i);
		iIndex = aszIntersection.FindInSorted(psz);
		if (iIndex == ARRAY_ELEMENT_NOT_FOUND)
		{
			paszDest->Add(psz);
		}
	}

	aszIntersection.Kill();
}

