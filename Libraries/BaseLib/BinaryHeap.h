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

** ------------------------------------------------------------------------ **/
#ifndef __BINARY_HEAP_H__
#define __BINARY_HEAP_H__
#include "ArrayTemplate.h"


//A min-heap kept in a CArrayTemplate: the least element (by fLess) is first.  The array is the heap's only state, so
//anything that keeps one can be one without another class.


//////////////////////////////////////////////////////////////////////////
//
// Adds *pv, moving it up past larger parents.  Returns false, and adds nothing,
// if the array can't grow.
//
//////////////////////////////////////////////////////////////////////////
template<class M>
bool BinaryHeapPush(CArrayTemplate<M>* pacHeap, M* pv, bool (*fLess)(M*, M*))
{
	M		sItem;
	size	uiChild;
	size	uiParent;
	M*		psParent;

	sItem = *pv;
	uiChild = pacHeap->NumElements();
	if (pacHeap->Add() == NULL)
	{
		return false;
	}
	while (uiChild > 0)
	{
		uiParent = (uiChild - 1) / 2;
		psParent = pacHeap->Get(uiParent);
		if (!fLess(&sItem, psParent))
		{
			break;
		}
		*pacHeap->Get(uiChild) = *psParent;
		uiChild = uiParent;
	}
	*pacHeap->Get(uiChild) = sItem;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Takes the least element out into *pvDest.  The heap must not be empty.
// The last element goes where it was and moves down past smaller children.
//
//////////////////////////////////////////////////////////////////////////
template<class M>
void BinaryHeapPop(CArrayTemplate<M>* pacHeap, M* pvDest, bool (*fLess)(M*, M*))
{
	M		sLast;
	size	uiNum;
	size	uiParent;
	size	uiChild;
	M*		psChild;

	*pvDest = *pacHeap->Get(0);
	pacHeap->Pop(&sLast);
	uiNum = pacHeap->NumElements();
	if (uiNum == 0)
	{
		return;
	}

	uiParent = 0;
	for (;;)
	{
		uiChild = uiParent * 2 + 1;
		if (uiChild >= uiNum)
		{
			break;
		}
		psChild = pacHeap->Get(uiChild);
		if ((uiChild + 1 < uiNum) && fLess(pacHeap->Get(uiChild + 1), psChild))
		{
			uiChild++;
			psChild = pacHeap->Get(uiChild);
		}
		if (!fLess(psChild, &sLast))
		{
			break;
		}
		*pacHeap->Get(uiParent) = *psChild;
		uiParent = uiChild;
	}
	*pacHeap->Get(uiParent) = sLast;
}


#endif // __BINARY_HEAP_H__
