/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela ProceduralLib

Codaphela ProceduralLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela ProceduralLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela ProceduralLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BehaviourLists.h"


//////////////////////////////////////////////////////////////////////////
//
// uiNumbers: how many there are from the start, all of them free.  Those that are loaded are put in their lists from the last to the first,
// so that each goes at the start of its own.
//
//////////////////////////////////////////////////////////////////////////
void CNumberLists::Init(uint32 uiNumbers)
{
	uint32	ui;

	mauiNext.Init();
	mauiNext.GrowToAtLeastNumElements((size)uiNumbers);
	for (ui = 0; ui < uiNumbers; ui++)
	{
		*mauiNext.Get((size)ui) = ui;
	}
	muiLeast = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CNumberLists::Kill(void)
{
	mauiNext.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The lowest number that's free, one more than there were if they're all used.  It's free until it's put in a list.
//
//////////////////////////////////////////////////////////////////////////
uint32 CNumberLists::FindFree(void)
{
	while (IsUsed(muiLeast))
	{
		muiLeast++;
	}
	if (muiLeast == GetEnd())
	{
		*mauiNext.Add() = muiLeast;
	}
	return muiLeast;
}


//////////////////////////////////////////////////////////////////////////
//
// In its place in the list, by its number.
//
//////////////////////////////////////////////////////////////////////////
void CNumberLists::Insert(uint32* puiFirst, uint32 uiNumber)
{
	uint32*	puiLink;

	for (puiLink = puiFirst; *puiLink < uiNumber; puiLink = mauiNext.Get((size)*puiLink))
	{
	}
	*mauiNext.Get((size)uiNumber) = *puiLink;
	*puiLink = uiNumber;
}


//////////////////////////////////////////////////////////////////////////
//
// Out of the list that it's in.  It's free unless it's put in another.
//
//////////////////////////////////////////////////////////////////////////
void CNumberLists::TakeOut(uint32* puiFirst, uint32 uiNumber)
{
	uint32*	puiLink;

	for (puiLink = puiFirst; *puiLink != uiNumber; puiLink = mauiNext.Get((size)*puiLink))
	{
	}
	*puiLink = GetNext(uiNumber);
	*mauiNext.Get((size)uiNumber) = uiNumber;
}


//////////////////////////////////////////////////////////////////////////
//
// The next that's wanted may be this one again.
//
//////////////////////////////////////////////////////////////////////////
void CNumberLists::Free(uint32* puiFirst, uint32 uiNumber)
{
	TakeOut(puiFirst, uiNumber);
	muiLeast = (uiNumber < muiLeast) ? uiNumber : muiLeast;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CNumberLists::IsUsed(uint32 uiNumber) { return (uiNumber < GetEnd()) && (GetNext(uiNumber) != uiNumber); }
uint32 CNumberLists::GetNext(uint32 uiNumber) { return *mauiNext.Get((size)uiNumber); }
uint32 CNumberLists::GetEnd(void) { return (uint32)mauiNext.NumElements(); }

