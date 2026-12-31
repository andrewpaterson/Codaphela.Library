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
// What's taken from somebody's pocket, mostly without their noticing until later.
//
//////////////////////////////////////////////////////////////////////////
#include "PersonWorld.h"


#define PICK_LEAST			15			//Of the cash that somebody has on them,
#define PICK_MOST			60			//at most.
#define PICK_THING			30			//Of 100, how often it's something of theirs that's gone for first.
#define PICK_NOTICED		20			//Of 100, how often whoever it's from notices there and then,
#define PICK_SEEN			6			//and if they don't, how often somebody else sees it.
#define NOTICES_LEAST		20			//Minutes until whoever noticed nothing puts their hand in that pocket.
#define NOTICES_MOST		240


//////////////////////////////////////////////////////////////////////////
//
// They're by whoever it is.  One who isn't seen walks on, and one who is runs.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCrimes::PickPocket(SCrime* psCrime)
{
	uint16	uiWho;
	uint16	uiFrom;

	uiWho = psCrime->uiWho;
	uiFrom = psCrime->uiAgainst;
	psCrime->uiState = CRS_Away;
	if (!mpcWorld->IsNearby(uiWho, uiFrom) || !MayBeRobbed(uiFrom) || !mpcWorld->GetCases()->MayBeCaught(uiFrom) || !TakeFromPocket(uiWho, uiFrom))
	{
		return false;
	}
	if (!IsSeenPicking(uiWho, uiFrom))
	{
		return true;
	}
	mpcWorld->GetSteps()->Drop(mpcWorld, uiWho);		//They're in the middle of it.
	mpcWorld->RunFrom(uiWho, uiFrom);
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// By somebody who's beside them anyway, as on a train, and goes on with what they were at.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCrimes::PickInPassing(SCrime* psCrime)
{
	if (TakeFromPocket(psCrime->uiWho, psCrime->uiAgainst) && IsSeenPicking(psCrime->uiWho, psCrime->uiAgainst))
	{
		SlipAway(psCrime->uiWho, psCrime->uiAgainst);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever was seen at it where they can't run gets away from there as a town lets them.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCrimes::SlipAway(uint16, uint16) {}


//////////////////////////////////////////////////////////////////////////
//
// Not whoever has gone home to somewhere else, by the town.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCrimes::IsInTown(uint16) { return true; }


//////////////////////////////////////////////////////////////////////////
//
// Some of the cash that they've on them, or something small.  False if there's neither.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCrimes::TakeFromPocket(uint16 uiWho, uint16 uiFrom)
{
	if ((mpcWorld->GetPerson(uiFrom)->uiHousehold == BEHAVIOUR_NONE) || (mpcWorld->GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE))
	{
		return false;
	}
	if (mpcWorld->Random(0, 99) < PICK_THING)
	{
		return PocketThing(uiWho, uiFrom) || PocketCash(uiWho, uiFrom);
	}
	return PocketCash(uiWho, uiFrom) || PocketThing(uiWho, uiFrom);
}


//////////////////////////////////////////////////////////////////////////
//
// A gang has its part of it.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCrimes::PocketCash(uint16 uiWho, uint16 uiFrom)
{
	uint16	uiMoney;

	uiMoney = mpcWorld->GetHouseholds()->Rob(mpcWorld->GetPerson(uiFrom)->uiHousehold, uiFrom, (uint16)mpcWorld->Random(PICK_LEAST, PICK_MOST));
	if (uiMoney == 0)
	{
		return false;
	}
	mpcWorld->EarnCash(uiWho, uiMoney, MW_Person);
	ShareWithGang(uiWho, uiMoney);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// It goes in their own, so there's nothing to be seen in their hands.  It's still whose it was.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCrimes::PocketThing(uint16 uiWho, uint16 uiFrom)
{
	uint32	uiItem;

	uiItem = FindInPocket(uiFrom);
	if (uiItem == ITEM_NONE)
	{
		return false;
	}
	mpcWorld->GetBelongings()->AddHolders(mpcWorld->GetPerson(uiWho)->uiHousehold);
	if (!mpcWorld->GetItems()->PutIn(uiItem, mpcWorld->GetHouseholdOf(uiWho)->uiThings))
	{
		return false;
	}
	mpcWorld->GetStealing()->Add(uiItem, uiWho, uiFrom, BEHAVIOUR_NONE);
	mpcWorld->GetBelongings()->Changed(mpcWorld->GetPerson(uiFrom)->uiHousehold);
	mpcWorld->GetBelongings()->Changed(mpcWorld->GetPerson(uiWho)->uiHousehold);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Any of what's small and theirs alone, and so is on them, that isn't a weapon.  ITEM_NONE if they've nothing like that.
//
//////////////////////////////////////////////////////////////////////////
uint32 CPersonCrimes::FindInPocket(uint16 uiWho)
{
	SThingTerms	sTerms;
	uint32		uiItem;
	uint32		uiFound;
	int16		iSeen;

	if (mpcWorld->GetHouseholdOf(uiWho)->uiThings == ITEM_NONE)
	{
		return ITEM_NONE;
	}
	uiFound = ITEM_NONE;
	iSeen = 0;
	for (uiItem = mpcWorld->GetItems()->GetFirstHeld(mpcWorld->GetHouseholdOf(uiWho)->uiThings); uiItem != ITEM_NONE; uiItem = mpcWorld->GetItems()->GetNext(uiItem))
	{
		if ((mpcWorld->GetItems()->GetOwner(uiItem) == uiWho) && mpcWorld->GetBelongings()->GetTerms(mpcWorld->GetItems()->GetState(uiItem), &sTerms) && sTerms.bOwn && (sTerms.uiSize == TZ_Pocket) && (sTerms.uiWeapon == WE_None))
		{
			iSeen++;
			uiFound = (mpcWorld->Random(1, iSeen) == 1) ? uiItem : uiFound;
		}
	}
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether anybody notices.  If it's only somebody else, whoever it's from still finds out later, but the police know of it by then if the
// other tells them.  Where it was is no less safe for what nobody noticed.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCrimes::IsSeenPicking(uint16 uiWho, uint16 uiFrom)
{
	SRobbed*	psRobbed;
	bool		bNoticed;
	bool		bSeen;
	bool		bTold;

	bNoticed = mpcWorld->Random(0, 99) < PICK_NOTICED;
	bSeen = !bNoticed && (mpcWorld->Random(0, 99) < PICK_SEEN) && (mpcWorld->GetCases()->FindWitness(uiWho, uiFrom) != BEHAVIOUR_NONE);
	bTold = (bNoticed || bSeen) && mpcWorld->GetCases()->Add(uiWho, uiFrom, CK_Theft, bNoticed);
	psRobbed = AddRobbed(uiFrom, CRM_PickPocket);
	if (!bNoticed)
	{
		psRobbed->uiNotices = (uint16)mpcWorld->Random(NOTICES_LEAST, NOTICES_MOST);
		psRobbed->uiBy = bTold ? (uint16)BEHAVIOUR_NONE : uiWho;
		MarkAll();		//They don't feel unsafe yet.
	}
	return bNoticed || bSeen;
}


//////////////////////////////////////////////////////////////////////////
//
// Once a minute.  Whoever finds that something's gone feels unsafe from then on, and tells the police unless they've left the town.  Nobody
// finds out in their sleep.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCrimes::PassPicked(void)
{
	SRobbed*	psRobbed;
	size		ui;

	for (ui = 0; ui < masRobbed.NumElements(); ui++)
	{
		psRobbed = masRobbed.Get(ui);
		if (psRobbed->uiNotices > 1)
		{
			psRobbed->uiNotices--;
		}
		else if ((psRobbed->uiNotices == 1) && (mpcWorld->GetCreature(psRobbed->uiWho)->uiLife == CLF_Well) && !mpcWorld->IsAsleep(psRobbed->uiWho))
		{
			psRobbed->uiNotices = 0;
			if ((psRobbed->uiBy != BEHAVIOUR_NONE) && IsInTown(psRobbed->uiWho))
			{
				mpcWorld->GetCases()->TellUnseen(psRobbed->uiBy, psRobbed->uiWho);
			}
			psRobbed->uiBy = BEHAVIOUR_NONE;
		}
	}
}


