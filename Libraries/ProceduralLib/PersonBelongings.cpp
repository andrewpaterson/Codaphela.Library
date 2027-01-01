//////////////////////////////////////////////////////////////////////////
//
// ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **
// 
// Copyright (c) 2026 Andrew Paterson
// 
// This file is part of The Codaphela Project: Codaphela ProceduralLib
// 
// Codaphela ProceduralLib is free software: you can redistribute it and/or modify
// it under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
// 
// Codaphela ProceduralLib is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Lesser General Public License for more details.
// 
// You should have received a copy of the GNU Lesser General Public License
// along with Codaphela ProceduralLib.  If not, see <http://www.gnu.org/licenses/>.
// 
// ** ------------------------------------------------------------------------
//
//////////////////////////////////////////////////////////////////////////
#include "PersonWorld.h"


#define PLEDGE_LEAST		40		//What they'd get for a thing at a pawn shop, for it to be worth the walk if there's something better.
#define PLEDGE_SPARE		5		//How many times what it costs they have in hand, to get back something they pawned.
#define RENT_WEEKS_KEPT		4		//How many weeks' rent stay in hand when something's bought,
#define GIFT_WEEKS_KEPT		1		//or when it's a present,
#define MONEY_KEPT			60		//and what else does.
#define MONEY_A_THING		2		//What's over is this many times what they'd give for one thing.


//////////////////////////////////////////////////////////////////////////
//
// Every household has them, with something in them or not.
//
//////////////////////////////////////////////////////////////////////////
void CPersonBelongings::AddHolders(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	SPlace		sNowhere;

	psHousehold = mpcWorld->GetHouseholds()->Get(uiHousehold);
	if (psHousehold->uiThings == ITEM_NONE)
	{
		sNowhere.Init(0, 0);
		psHousehold->uiThings = mpcWorld->GetItems()->AddHolder(sNowhere, HOLDER_THINGS, THINGS_ROOM);
		psHousehold->uiPledged = mpcWorld->GetItems()->AddHolder(sNowhere, HOLDER_PLEDGED, THINGS_ROOM);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The kinds of thing that they've at home, a bit for each.
//
//////////////////////////////////////////////////////////////////////////
uint64 CPersonBelongings::Get(uint16 uiHousehold)
{
	uint64	uiThings;
	uint32	uiItem;

	uiThings = 0;
	for (uiItem = mpcWorld->GetItems()->GetFirstHeld(mpcWorld->GetHouseholds()->Get(uiHousehold)->uiThings); uiItem != ITEM_NONE; uiItem = mpcWorld->GetItems()->GetNext(uiItem))
	{
		uiThings |= (uint64)1 << mpcWorld->GetItems()->GetState(uiItem);
	}
	return uiThings;
}


//////////////////////////////////////////////////////////////////////////
//
// Those of them that are one person's, or for ITEM_NO_OWNER the whole home's.
//
//////////////////////////////////////////////////////////////////////////
uint64 CPersonBelongings::GetOf(uint16 uiHousehold, uint16 uiOwner)
{
	uint64	uiThings;
	uint32	uiItem;

	uiThings = 0;
	for (uiItem = mpcWorld->GetItems()->GetFirstHeld(mpcWorld->GetHouseholds()->Get(uiHousehold)->uiThings); uiItem != ITEM_NONE; uiItem = mpcWorld->GetItems()->GetNext(uiItem))
	{
		uiThings |= (mpcWorld->GetItems()->GetOwner(uiItem) == uiOwner) ? (uint64)1 << mpcWorld->GetItems()->GetState(uiItem) : (uint64)0;
	}
	return uiThings;
}


//////////////////////////////////////////////////////////////////////////
//
// False if there's no room for it.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonBelongings::Add(uint16 uiHousehold, uint8 uiThing, uint16 uiOwner)
{
	uint32	uiItem;

	uiItem = mpcWorld->GetItems()->AddHeld(PIT_Valuable, uiThing, mpcWorld->GetHouseholds()->Get(uiHousehold)->uiThings);
	if (uiItem == ITEM_NONE)
	{
		return false;
	}
	mpcWorld->GetItems()->SetOwner(uiItem, uiOwner);
	Changed(uiHousehold);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonBelongings::GetWorth(uint32 uiItem)
{
	SThingTerms	sTerms;

	return GetTerms(mpcWorld->GetItems()->GetState(uiItem), &sTerms) ? sTerms.uiWorth : (uint16)0;
}


//////////////////////////////////////////////////////////////////////////
//
// To get it back.  A pawn shop gives half of what a thing's worth.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonBelongings::GetPledgeCost(uint32 uiItem) { return (uint16)(((uint32)GetWorth(uiItem) * 5) >> 3); }


//////////////////////////////////////////////////////////////////////////
//
// What they'd miss least, if it fetches enough, or else what fetches most, of what they can carry that's theirs or the whole home's.
// ITEM_NONE if they've nothing, or if the pawn shop has enough of the household's already.
//
//////////////////////////////////////////////////////////////////////////
uint32 CPersonBelongings::FindToPawn(uint16 uiWho)
{
	SHousehold*	psHousehold;
	SThingTerms	sTerms;
	uint32		uiItem;
	uint32		uiBest;
	uint16		uiGets;
	uint16		uiBestGets;
	bool		bBetter;

	psHousehold = mpcWorld->GetHouseholdOf(uiWho);
	uiBest = ITEM_NONE;
	uiBestGets = 0;
	if (mpcWorld->CountHeld(psHousehold->uiPledged, PIT_Valuable) >= PLEDGES_MOST)
	{
		return ITEM_NONE;
	}
	for (uiItem = mpcWorld->GetItems()->GetFirstHeld(psHousehold->uiThings); uiItem != ITEM_NONE; uiItem = mpcWorld->GetItems()->GetNext(uiItem))
	{
		if (!GetTerms(mpcWorld->GetItems()->GetState(uiItem), &sTerms) || (sTerms.uiSize > TZ_Armful) || ((mpcWorld->GetItems()->GetOwner(uiItem) != ITEM_NO_OWNER) && (mpcWorld->GetItems()->GetOwner(uiItem) != uiWho)) || IsBroken(uiItem) || mpcWorld->GetGrief()->IsKeepsake(uiItem))
		{
			continue;
		}
		uiGets = (uint16)(sTerms.uiWorth >> 1);
		bBetter = (uiBestGets < PLEDGE_LEAST) ? (uiGets > uiBestGets) : ((uiGets >= PLEDGE_LEAST) && (uiGets < uiBestGets));
		if (bBetter)
		{
			uiBest = uiItem;
			uiBestGets = uiGets;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// What costs least of what's theirs at a pawn shop, if they can well pay for it.
//
//////////////////////////////////////////////////////////////////////////
uint32 CPersonBelongings::FindToRedeem(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	uint32		uiItem;
	uint32		uiBest;

	psHousehold = mpcWorld->GetHouseholds()->Get(uiHousehold);
	uiBest = ITEM_NONE;
	for (uiItem = mpcWorld->GetItems()->GetFirstHeld(psHousehold->uiPledged); uiItem != ITEM_NONE; uiItem = mpcWorld->GetItems()->GetNext(uiItem))
	{
		if ((uiBest == ITEM_NONE) || (GetPledgeCost(uiItem) < GetPledgeCost(uiBest)))
		{
			uiBest = uiItem;
		}
	}
	return ((uiBest != ITEM_NONE) && (psHousehold->iMoney >= (int32)GetPledgeCost(uiBest) * PLEDGE_SPARE)) ? uiBest : ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// What they'd give for one thing at most, which is little of what they have, as there's rent to pay and a better home to save for.
//
//////////////////////////////////////////////////////////////////////////
int32 CPersonBelongings::GetToSpend(uint16 uiHousehold, bool bGift)
{
	SHousehold*	psHousehold;

	psHousehold = mpcWorld->GetHouseholds()->Get(uiHousehold);
	return (psHousehold->iMoney - mpcWorld->GetHouseholds()->GetWeeksCost(uiHousehold) * (bGift ? GIFT_WEEKS_KEPT : RENT_WEEKS_KEPT) - MONEY_KEPT) / MONEY_A_THING;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonBelongings::IsWanted(uint16 uiWho, uint8 uiThing, uint64 uiHas, int32 iMost)
{
	SThingTerms	sTerms;

	return ((uiHas & ((uint64)1 << uiThing)) == 0) && GetTerms(uiThing, &sTerms) && ((int32)sTerms.uiWorth <= iMost) && IsFor(uiWho, uiThing) && MayGetHome(uiWho, uiThing, sTerms.uiSize);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something that's bought can be got home, and how it is: they carry it themselves.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonBelongings::MayGetHome(uint16 uiWho, uint8 uiThing, uint8 uiSize) { return uiSize <= TZ_Armful; }
bool CPersonBelongings::TakeHome(uint16 uiWho, uint32 uiItem) { return mpcWorld->GetItems()->PickUp(uiItem, uiWho); }


//////////////////////////////////////////////////////////////////////////
//
// Whether they owe nobody anything, haven't looked for some days, and have the money for something that they'd like and haven't got.  For a
// present they'd go the next day.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonBelongings::IsTimeToBuy(uint16 uiWho)
{
	SHousehold*	psHousehold;
	uint64		uiHas;
	uint16		uiHousehold;
	uint8		uiThing;
	int32		iMost;

	uiHousehold = mpcWorld->GetPerson(uiWho)->uiHousehold;
	psHousehold = mpcWorld->GetHouseholds()->Get(uiHousehold);
	if ((psHousehold->uiDebt != 0) || (psHousehold->uiWeeksOwed != 0) || ((uint8)mpcWorld->GetDay() == psHousehold->uiLooked))
	{
		return false;
	}
	if (mpcWorld->GetLending()->FindGiftFor(uiWho) != BEHAVIOUR_NONE)
	{
		return true;
	}
	iMost = GetToSpend(uiHousehold, false);
	if ((iMost <= 0) || ((uint8)(mpcWorld->GetDay() - psHousehold->uiLooked) < BUY_DAYS))
	{
		return false;
	}
	uiHas = GetOf(uiHousehold, ITEM_NO_OWNER) | GetOf(uiHousehold, uiWho);
	for (uiThing = 0; uiThing < VALUABLES_MOST; uiThing++)
	{
		if (IsWanted(uiWho, uiThing, uiHas, iMost))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonBelongings::Do(uint16 uiWho, const STaskStep* psStep)
{
	switch (psStep->uiAct)
	{
	case PAC_FetchThing:
		return Fetch(uiWho);
	case PAC_Pawn:
		return Pawn(uiWho);
	case PAC_Redeem:
		return Redeem(uiWho);
	case PAC_BuyThing:
		return Buy(uiWho);
	case PAC_SellCar:
		return mpcWorld->SellCar(uiWho);
	case PAC_TakeCarBack:
		return mpcWorld->TakeCarBack(uiWho);
	case PAC_BuyCar:
		return mpcWorld->BuyCar(uiWho);
	case PAC_PutAway:
		return PutAway(uiWho);
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What they're to pawn, or to sell if they stole it, from among what's at home.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonBelongings::Fetch(uint16 uiWho)
{
	uint32	uiItem;

	uiItem = (mpcWorld->GetSteps()->Get(uiWho)->sWant.uiTask == PTA_SellStolen) ? mpcWorld->GetStealing()->FindLoot(uiWho) : FindToPawn(uiWho);
	if ((uiItem == ITEM_NONE) || !mpcWorld->GetItems()->PickUp(uiItem, uiWho))
	{
		return false;
	}
	Changed(mpcWorld->GetPerson(uiWho)->uiHousehold);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonBelongings::Pawn(uint16 uiWho)
{
	SHousehold*	psHousehold;
	uint32		uiItem;

	psHousehold = mpcWorld->GetHouseholdOf(uiWho);
	uiItem = mpcWorld->GetItems()->FindCarried(uiWho, PIT_Valuable);
	if ((uiItem == ITEM_NONE) || !mpcWorld->GetItems()->PutIn(uiItem, psHousehold->uiPledged))
	{
		return false;
	}
	mpcWorld->GetItems()->GetHolder(psHousehold->uiPledged)->sPlace = mpcWorld->GetPlace(uiWho);
	mpcWorld->EarnCash(uiWho, (uint16)(GetWorth(uiItem) >> 1));
	psHousehold->uiPledgedOn = mpcWorld->GetDay();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// It's its owner's again, unless they've moved away since and left it there.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonBelongings::Redeem(uint16 uiWho)
{
	uint32	uiItem;
	uint16	uiCost;
	uint16	uiOwner;

	uiItem = FindToRedeem(mpcWorld->GetPerson(uiWho)->uiHousehold);
	if (uiItem == ITEM_NONE)
	{
		return false;
	}
	uiCost = GetPledgeCost(uiItem);
	uiOwner = mpcWorld->GetItems()->GetOwner(uiItem);
	if ((uiOwner != ITEM_NO_OWNER) && (mpcWorld->GetPerson(uiOwner)->uiHousehold != mpcWorld->GetPerson(uiWho)->uiHousehold))
	{
		mpcWorld->GetItems()->SetOwner(uiItem, uiWho);
	}
	return mpcWorld->GetItems()->PickUp(uiItem, uiWho) && mpcWorld->PayFor(uiWho, uiCost);
}


//////////////////////////////////////////////////////////////////////////
//
// The best there that somebody would have who hasn't one.  ITEM_NONE if there's nothing.  Whoever would have a weapon takes that before anything
// else, and nobody's given one.
//
//////////////////////////////////////////////////////////////////////////
uint32 CPersonBelongings::FindOnShelf(uint32 uiShelf, uint16 uiFor, int32 iMost, bool bGift)
{
	uint64	uiHas;
	uint32	uiItem;
	uint32	uiBest;
	uint8	uiWeapon;
	uint8	uiBestWeapon;

	uiHas = GetOf(mpcWorld->GetPerson(uiFor)->uiHousehold, ITEM_NO_OWNER) | GetOf(mpcWorld->GetPerson(uiFor)->uiHousehold, uiFor);
	uiBest = ITEM_NONE;
	uiBestWeapon = WE_None;
	for (uiItem = mpcWorld->GetItems()->GetFirstHeld(uiShelf); uiItem != ITEM_NONE; uiItem = mpcWorld->GetItems()->GetNext(uiItem))
	{
		uiWeapon = mpcWorld->GetWeapons()->GetKind(uiItem);
		if (IsWanted(uiFor, mpcWorld->GetItems()->GetState(uiItem), uiHas, iMost) && (!bGift || (uiWeapon == WE_None)) && ((uiBest == ITEM_NONE) || (uiWeapon > uiBestWeapon) || ((uiWeapon == uiBestWeapon) && (GetWorth(uiItem) > GetWorth(uiBest)))))
		{
			uiBest = uiItem;
			uiBestWeapon = uiWeapon;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// The best there that they'd have, or that whoever they want a present for would.  If there's nothing they don't go again for some days
// either.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonBelongings::Buy(uint16 uiWho)
{
	SThingTerms	sTerms;
	uint32		uiShelf;
	uint32		uiBest;
	uint16		uiHousehold;
	uint16		uiFor;
	int32		iMost;

	uiHousehold = mpcWorld->GetPerson(uiWho)->uiHousehold;
	mpcWorld->GetHouseholds()->Get(uiHousehold)->uiLooked = (uint8)mpcWorld->GetDay();
	uiShelf = FindShelf(mpcWorld->GetPlace(uiWho));
	if (uiShelf == ITEM_NONE)
	{
		return false;
	}
	uiFor = mpcWorld->GetLending()->FindGiftFor(uiWho);
	iMost = GetToSpend(uiHousehold, uiFor != BEHAVIOUR_NONE);
	uiBest = FindOnShelf(uiShelf, (uiFor != BEHAVIOUR_NONE) ? uiFor : uiWho, iMost, uiFor != BEHAVIOUR_NONE);
	if ((uiBest == ITEM_NONE) || !GetTerms(mpcWorld->GetItems()->GetState(uiBest), &sTerms) || !TakeHome(uiWho, uiBest))
	{
		return false;
	}
	mpcWorld->GetStealing()->Drop(uiBest);
	if (uiFor != BEHAVIOUR_NONE)
	{
		mpcWorld->GetLending()->Add(uiBest, uiWho, uiFor, (uint16)(mpcWorld->GetDay() + mpcWorld->GetDaysToBirthday(uiFor)), LEN_Gift);
	}
	else
	{
		mpcWorld->GetItems()->SetOwner(uiBest, (sTerms.bOwn || (mpcWorld->GetItems()->GetWhere(uiBest) != IW_Carried)) ? uiWho : (uint16)ITEM_NO_OWNER);	//What's to be sent for them is known by it.
	}
	return mpcWorld->PayFor(uiWho, sTerms.uiWorth);
}


//////////////////////////////////////////////////////////////////////////
//
// All that they're carrying which somebody can own.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonBelongings::PutAway(uint16 uiWho)
{
	uint32	uiItem;
	uint16	uiHousehold;
	bool	bAny;

	uiHousehold = mpcWorld->GetPerson(uiWho)->uiHousehold;
	bAny = false;
	for (uiItem = mpcWorld->GetItems()->FindCarried(uiWho, PIT_Valuable); uiItem != ITEM_NONE; uiItem = mpcWorld->GetItems()->FindCarried(uiWho, PIT_Valuable))
	{
		if (!mpcWorld->GetItems()->PutIn(uiItem, mpcWorld->GetHouseholds()->Get(uiHousehold)->uiThings))
		{
			mpcWorld->GetItems()->Remove(uiItem);
		}
		bAny = true;
	}
	if (bAny)
	{
		Changed(uiHousehold);
	}
	return bAny;
}


//////////////////////////////////////////////////////////////////////////
//
// What they haven't come back for is the shop's, which has it on its shelves if there's room.
//
//////////////////////////////////////////////////////////////////////////
void CPersonBelongings::SellPledges(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	uint32		uiItem;
	uint32		uiShelf;

	psHousehold = mpcWorld->GetHouseholds()->Get(uiHousehold);
	uiItem = mpcWorld->GetItems()->GetFirstHeld(psHousehold->uiPledged);
	if ((uiItem == ITEM_NONE) || (mpcWorld->GetDaysSince(psHousehold->uiPledgedOn) < PLEDGE_DAYS))
	{
		return;
	}
	uiShelf = FindShelf(mpcWorld->GetItems()->GetHolder(psHousehold->uiPledged)->sPlace);
	for (; uiItem != ITEM_NONE; uiItem = mpcWorld->GetItems()->GetFirstHeld(psHousehold->uiPledged))
	{
		mpcWorld->GetStealing()->Drop(uiItem);
		mpcWorld->GetItems()->SetOwner(uiItem, ITEM_NO_OWNER);
		if ((uiShelf == ITEM_NONE) || !mpcWorld->GetItems()->PutIn(uiItem, uiShelf))
		{
			mpcWorld->GetItems()->Remove(uiItem);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody's gone from one household to the other, and takes what's theirs and a share of what's the whole home's, or all there is if they
// were the last.
//
//////////////////////////////////////////////////////////////////////////
void CPersonBelongings::Share(uint16 uiFrom, uint16 uiTo, int32 iSharers)
{
	SHousehold*	psFrom;
	SHousehold*	psTo;

	psFrom = mpcWorld->GetHouseholds()->Get(uiFrom);
	psTo = mpcWorld->GetHouseholds()->Get(uiTo);
	Move(psFrom->uiThings, psTo->uiThings, iSharers, uiTo);
	if ((psFrom->uiPeople == 0) && (mpcWorld->GetItems()->GetFirstHeld(psFrom->uiPledged) != ITEM_NONE))
	{
		Move(psFrom->uiPledged, psTo->uiPledged, 1, uiTo);
		mpcWorld->GetItems()->GetHolder(psTo->uiPledged)->sPlace = mpcWorld->GetItems()->GetHolder(psFrom->uiPledged)->sPlace;
		psTo->uiPledgedOn = psFrom->uiPledgedOn;
	}
	Changed(uiFrom);
	Changed(uiTo);
	if (psFrom->uiPeople == 0)
	{
		mpcWorld->GetEstate()->HouseholdEmptied(uiFrom, uiTo);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's one person's goes if they live there now.  Of the rest it's one in so many, or for 1 it's everything, whosever it was.
//
//////////////////////////////////////////////////////////////////////////
void CPersonBelongings::Move(uint32 uiFrom, uint32 uiTo, int32 iEach, uint16 uiToHousehold)
{
	uint32	uiItem;
	uint32	uiNext;
	uint16	uiOwner;
	int32	i;
	bool	bGoes;

	i = 0;
	for (uiItem = mpcWorld->GetItems()->GetFirstHeld(uiFrom); uiItem != ITEM_NONE; uiItem = uiNext)
	{
		uiNext = mpcWorld->GetItems()->GetNext(uiItem);
		uiOwner = mpcWorld->GetItems()->GetOwner(uiItem);
		i += (uiOwner == ITEM_NO_OWNER) ? 1 : 0;
		bGoes = (uiOwner == ITEM_NO_OWNER) ? (i % iEach == 0) : (mpcWorld->GetPerson(uiOwner)->uiHousehold == uiToHousehold);
		if ((bGoes || (iEach == 1)) && !mpcWorld->GetItems()->PutIn(uiItem, uiTo) && (iEach == 1))
		{
			mpcWorld->GetItems()->Remove(uiItem);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How somebody comes to have a thing, or nobody.  It's worked out from where it is and whose, and isn't written down.
//
//////////////////////////////////////////////////////////////////////////
EThingHeld CPersonBelongings::GetHeldHow(uint32 uiItem)
{
	uint16	uiOwner;
	uint32	uiWhose;

	uiOwner = mpcWorld->GetItems()->GetOwner(uiItem);
	if (mpcWorld->GetItems()->GetWhere(uiItem) == IW_Lying)
	{
		return (uiOwner == ITEM_NO_OWNER) ? THD_Nobodys : THD_Lost;
	}
	uiWhose = mpcWorld->GetItems()->GetWhose(uiItem);
	if (mpcWorld->GetStealing()->Find(uiItem) != NULL)
	{
		return THD_Stolen;
	}
	if (mpcWorld->GetItems()->GetWhere(uiItem) == IW_Carried)
	{
		return ((uiOwner == ITEM_NO_OWNER) || (mpcWorld->GetPerson(uiOwner)->uiHousehold == mpcWorld->GetPerson((uint16)uiWhose)->uiHousehold)) ? THD_Owned : ((mpcWorld->GetLending()->Find(uiItem) != NULL) ? THD_Lent : THD_Anothers);
	}
	switch (mpcWorld->GetItems()->GetHolder(uiWhose)->uiKind)
	{
	case HOLDER_LOST:
		return THD_HandedIn;
	case HOLDER_PLEDGED:
		return THD_Pawned;
	case HOLDER_THINGS:
		return ((uiOwner == ITEM_NO_OWNER) || (mpcWorld->GetHouseholdOf(uiOwner)->uiThings == uiWhose)) ? THD_Owned : ((mpcWorld->GetLending()->Find(uiItem) != NULL) ? THD_Lent : THD_Anothers);
	default:
		return THD_Owned;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Of the kinds of thing that the town has.  False if there isn't one of that number.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonBelongings::GetTerms(uint8 uiThing, SThingTerms* psDest)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's something that they'd want for themself, or for their home if it isn't one person's, if they haven't one.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonBelongings::IsFor(uint16 uiWho, uint8 uiThing)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The holder of what the shop there has to sell, or ITEM_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint32 CPersonBelongings::FindShelf(SPlace sPlace)
{
	return ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a shop keeps what it sells, by the town's number for the shop.  ITEM_NONE if there isn't one.
//
//////////////////////////////////////////////////////////////////////////
uint32 CPersonBelongings::FindShelfOf(uint16) { return ITEM_NONE; }


//////////////////////////////////////////////////////////////////////////
//
// What a household owns that's at home isn't what it was.
//
//////////////////////////////////////////////////////////////////////////
void CPersonBelongings::Changed(uint16 uiHousehold)
{
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody lives there any more, and nothing of theirs is left there.
//
//////////////////////////////////////////////////////////////////////////
void CPersonBelongings::HomeLeft(uint16 uiDwelling)
{
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing breaks unless the town says what does.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonBelongings::IsBroken(uint32) { return false; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonBelongings::Mend(uint16) { return false; }
