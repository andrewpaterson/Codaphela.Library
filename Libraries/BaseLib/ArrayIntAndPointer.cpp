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
#include "ArrayIntAndPointer.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayIntAndPointer::Add(void* pvData, uint uiType)
{
	SIntAndPointer*	psPtr;

	psPtr = CArrayTemplate<SIntAndPointer>::Add();
	if (psPtr == NULL)
	{
		return false;
	}
	psPtr->uiType = uiType;
	psPtr->pvData = pvData;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayIntAndPointer::AddIfUnique(void* pvData, uint uiType)
{
	SIntAndPointer*		psPtr;
	size				i;

	for (i = 0; i < miUsedElements; i++)
	{
		psPtr = CArrayTemplate<SIntAndPointer>::Get(i);
		if ((psPtr->pvData == pvData) && (psPtr->uiType == uiType))
		{
			return true;
		}
	}

	return Add(pvData, uiType);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayIntAndPointer::Get(size uiIndex, void** ppvData, uint* puiType)
{
	SIntAndPointer*	psPtr;

	psPtr = CArrayTemplate<SIntAndPointer>::SafeGet(uiIndex);
	if (psPtr)
	{
		*ppvData = psPtr->pvData;
		*puiType = psPtr->uiType;
		return true;
	}
	else
	{
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void* CArrayIntAndPointer::GetPtr(size uiIndex)
{
	SIntAndPointer*	psPtr;

	psPtr = CArrayTemplate<SIntAndPointer>::Get(uiIndex);
	return psPtr->pvData;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void* CArrayIntAndPointer::SafeGetPtr(size uiIndex)
{
	if (uiIndex >= miUsedElements)
	{
		return NULL;
	}
	else
	{
		return GetPtr(uiIndex);
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
uint CArrayIntAndPointer::GetType(size uiIndex)
{
	SIntAndPointer*	psPtr;

	psPtr = CArrayTemplate<SIntAndPointer>::Get(uiIndex);
	return psPtr->uiType;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CArrayIntAndPointer::Set(size uiIndex, void* pvData, uint uiType)
{
	SIntAndPointer*	psTypedPointer;

	psTypedPointer = CArrayTemplate<SIntAndPointer>::Get(uiIndex);
	psTypedPointer->uiType = uiType;
	psTypedPointer->pvData = pvData;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CArrayIntAndPointer::Remove(void* pv)
{
	size			iIndex;
	SIntAndPointer	sTypedPointer;

	sTypedPointer.pvData = pv;
	iIndex = FindWithKey(&sTypedPointer, 0, sizeof(void*));
	if (iIndex != ARRAY_ELEMENT_NOT_FOUND)
	{
		RemoveAt(iIndex);
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void* CArrayIntAndPointer::InsertIntoSorted(DataCompare fCompare, void* pvElement, uint uiType)
{
	size			iPos;
	SIntAndPointer	sTypedPointer;
	bool			bExists;
	bool			bInserted;

	//This function never overwrites because it does not know how to free an existing object.

	bExists = FindInSorted(pvElement, fCompare, &iPos);

	sTypedPointer.uiType = uiType;
	sTypedPointer.pvData = pvElement;
	if (iPos < miUsedElements)
	{
		bInserted = InsertAt(&sTypedPointer, iPos) != NULL;
	}
	else
	{
		bInserted = CArrayTemplate<SIntAndPointer>::Add(&sTypedPointer) != NULL;
	}

	if (bExists)
	{
		//The one that was there is after the new one, if there is a new one.
		return GetPtr(bInserted ? iPos + 1 : iPos);
	}
	else
	{
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: it calls this class's BinarySearch, which compares the pointers held and not the elements as the base's does.
bool CArrayIntAndPointer::FindInSorted(void* pvElement, DataCompare fCompare, size* puiIndex)
{
	if (miUsedElements == 0)
	{
		*puiIndex = 0;
		return false;
	}
	return BinarySearch(pvElement, 0, miUsedElements - 1, fCompare, puiIndex);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CArrayIntAndPointer::BinarySearch(void* pvData, size iLeft, size iRight, DataCompare fCompare, size* puiIndex)
{
	size	iMiddle;
	int		iResultMiddle;
	void*	pvMiddle;

	iResultMiddle = 0;
	iMiddle = 0;
	while (iLeft <= iRight)
	{
		iMiddle = (iLeft + iRight) >> 1; //Divide by 2
		pvMiddle = GetPtr(iMiddle);
		iResultMiddle = fCompare(pvData, pvMiddle);
		if (iResultMiddle == 0)
		{
			*puiIndex = iMiddle;
			return true;
		}
		else if (iResultMiddle < 0)
		{
			if (iMiddle == 0)
			{
				break;
			}
			iRight = iMiddle - 1;
		}
		else
		{
			iLeft = iMiddle + 1;
		}
	}

	if (iResultMiddle > 0)
	{
		*puiIndex = (iMiddle + 1);
	}
	else
	{
		*puiIndex = iMiddle;
	}
	return false;
}

