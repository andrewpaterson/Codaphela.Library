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
//////////////////////////////////////////////////////////////////////////
//
// What people have that can be used on somebody.
//
//////////////////////////////////////////////////////////////////////////
#include "PersonTasks.h"
#include "PersonWorld.h"


//////////////////////////////////////////////////////////////////////////
//
// Which an item is, or WE_None.
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonWorld::GetWeaponKind(uint32 uiItem)
{
	SThingTerms	sTerms;

	return ((mpItems->GetKind(uiItem) == PIT_Valuable) && GetThingTerms(mpItems->GetState(uiItem), &sTerms)) ? sTerms.uiWeapon : (uint8)WE_None;
}


//////////////////////////////////////////////////////////////////////////
//
// The worst that somebody has of their own, which is with them wherever they go, or ITEM_NONE.  A child never has one, whatever they were left.
//
//////////////////////////////////////////////////////////////////////////
uint32 CPersonWorld::FindWeapon(uint16 uiWho)
{
	uint32	uiItem;
	uint32	uiBest;

	if ((GetCreature(uiWho)->uiAge < CAG_Grown) || (GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE) || IsLockedUp(uiWho))
	{
		return ITEM_NONE;
	}
	uiBest = ITEM_NONE;
	for (uiItem = mpItems->GetFirstHeld(GetHouseholdOf(uiWho)->uiThings); uiItem != ITEM_NONE; uiItem = mpItems->GetNext(uiItem))
	{
		if ((mpItems->GetOwner(uiItem) == uiWho) && (GetWeaponKind(uiItem) > ((uiBest != ITEM_NONE) ? GetWeaponKind(uiBest) : WE_None)))
		{
			uiBest = uiItem;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonWorld::GetWeapon(uint16 uiWho)
{
	uint32	uiItem;

	uiItem = FindWeapon(uiWho);
	return (uiItem != ITEM_NONE) ? GetWeaponKind(uiItem) : (uint8)WE_None;
}
