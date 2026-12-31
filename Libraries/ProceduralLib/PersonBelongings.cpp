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
// Of the kinds of thing that the town has.  False if there isn't one of that number.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::GetThingTerms(uint8 uiThing, SThingTerms* psDest)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's something that they'd want for themself, or for their home if it isn't one person's, if they haven't one.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsThingFor(uint16 uiWho, uint8 uiThing)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The holder of what the shop there has to sell, or ITEM_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint32 CPersonWorld::FindShelf(SPlace sPlace)
{
	return ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// What a household owns that's at home isn't what it was.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::ThingsChanged(uint16 uiHousehold)
{
}


//////////////////////////////////////////////////////////////////////////
//
// What a household's car costs it each week, whether they'd be better without it, and whether they've the money for one that they need.
// Here nobody has any.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::GetCarCost(uint16 uiHousehold) { return 0; }
bool CPersonWorld::IsCarToSell(uint16 uiHousehold) { return false; }
bool CPersonWorld::IsTimeToBuyCar(uint16 uiHousehold) { return false; }


//////////////////////////////////////////////////////////////////////////
//
// At the dealer's that they're at.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::SellCar(uint16 uiWho) { return false; }
bool CPersonWorld::IsCarToFetch(uint16 uiHousehold) { return false; }
bool CPersonWorld::TakeCarBack(uint16 uiWho) { return false; }
bool CPersonWorld::BuyCar(uint16 uiWho) { return false; }


//////////////////////////////////////////////////////////////////////////
//
// Nobody's left in it, and whoever was the last has taken all there was into the other.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::HouseholdEmptied(uint16 uiHousehold, uint16 uiInto)
{
}


//////////////////////////////////////////////////////////////////////////
//
// Every household has them, with something in them or not.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::AddThingHolders(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	SPlace		sNowhere;

	psHousehold = mpHouseholds->Get(uiHousehold);
	if (psHousehold->uiThings == ITEM_NONE)
	{
		sNowhere.Init(0, 0);
		psHousehold->uiThings = mpItems->AddHolder(sNowhere, HOLDER_THINGS, THINGS_ROOM);
		psHousehold->uiPledged = mpItems->AddHolder(sNowhere, HOLDER_PLEDGED, THINGS_ROOM);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The kinds of thing that they've at home, a bit for each.
//
//////////////////////////////////////////////////////////////////////////
uint64 CPersonWorld::GetThings(uint16 uiHousehold)
{
	uint64	uiThings;
	uint32	uiItem;

	uiThings = 0;
	for (uiItem = mpItems->GetFirstHeld(mpHouseholds->Get(uiHousehold)->uiThings); uiItem != ITEM_NONE; uiItem = mpItems->GetNext(uiItem))
	{
		uiThings |= (uint64)1 << mpItems->GetState(uiItem);
	}
	return uiThings;
}


//////////////////////////////////////////////////////////////////////////
//
// Those of them that are one person's, or for ITEM_NO_OWNER the whole home's.
//
//////////////////////////////////////////////////////////////////////////
uint64 CPersonWorld::GetThingsOf(uint16 uiHousehold, uint16 uiOwner)
{
	uint64	uiThings;
	uint32	uiItem;

	uiThings = 0;
	for (uiItem = mpItems->GetFirstHeld(mpHouseholds->Get(uiHousehold)->uiThings); uiItem != ITEM_NONE; uiItem = mpItems->GetNext(uiItem))
	{
		uiThings |= (mpItems->GetOwner(uiItem) == uiOwner) ? (uint64)1 << mpItems->GetState(uiItem) : (uint64)0;
	}
	return uiThings;
}


//////////////////////////////////////////////////////////////////////////
//
// False if there's no room for it.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::AddThing(uint16 uiHousehold, uint8 uiThing, uint16 uiOwner)
{
	uint32	uiItem;

	uiItem = mpItems->AddHeld(PIT_Valuable, uiThing, mpHouseholds->Get(uiHousehold)->uiThings);
	if (uiItem == ITEM_NONE)
	{
		return false;
	}
	mpItems->SetOwner(uiItem, uiOwner);
	ThingsChanged(uiHousehold);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::GetWorth(uint32 uiItem)
{
	SThingTerms	sTerms;

	return GetThingTerms(mpItems->GetState(uiItem), &sTerms) ? sTerms.uiWorth : (uint16)0;
}


//////////////////////////////////////////////////////////////////////////
//
// To get it back.  A pawn shop gives half of what a thing's worth.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::GetPledgeCost(uint32 uiItem) { return (uint16)(((uint32)GetWorth(uiItem) * 5) >> 3); }


//////////////////////////////////////////////////////////////////////////
//
// Nothing breaks unless the town says what does.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsBroken(uint32) { return false; }
bool CPersonWorld::Mend(uint16) { return false; }


//////////////////////////////////////////////////////////////////////////
//
// What they'd miss least, if it fetches enough, or else what fetches most, of what they can carry that's theirs or the whole home's.
// ITEM_NONE if they've nothing, or if the pawn shop has enough of the household's already.
//
//////////////////////////////////////////////////////////////////////////
uint32 CPersonWorld::FindToPawn(uint16 uiWho)
{
	SHousehold*	psHousehold;
	SThingTerms	sTerms;
	uint32		uiItem;
	uint32		uiBest;
	uint16		uiGets;
	uint16		uiBestGets;
	bool		bBetter;

	psHousehold = GetHouseholdOf(uiWho);
	uiBest = ITEM_NONE;
	uiBestGets = 0;
	if (CountHeld(psHousehold->uiPledged, PIT_Valuable) >= PLEDGES_MOST)
	{
		return ITEM_NONE;
	}
	for (uiItem = mpItems->GetFirstHeld(psHousehold->uiThings); uiItem != ITEM_NONE; uiItem = mpItems->GetNext(uiItem))
	{
		if (!GetThingTerms(mpItems->GetState(uiItem), &sTerms) || (sTerms.uiSize > TZ_Armful) || ((mpItems->GetOwner(uiItem) != ITEM_NO_OWNER) && (mpItems->GetOwner(uiItem) != uiWho)) || IsBroken(uiItem) || GetGrief()->IsKeepsake(uiItem))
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
uint32 CPersonWorld::FindToRedeem(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	uint32		uiItem;
	uint32		uiBest;

	psHousehold = mpHouseholds->Get(uiHousehold);
	uiBest = ITEM_NONE;
	for (uiItem = mpItems->GetFirstHeld(psHousehold->uiPledged); uiItem != ITEM_NONE; uiItem = mpItems->GetNext(uiItem))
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
int32 CPersonWorld::GetToSpend(uint16 uiHousehold, bool bGift)
{
	SHousehold*	psHousehold;

	psHousehold = mpHouseholds->Get(uiHousehold);
	return (psHousehold->iMoney - mpHouseholds->GetWeeksCost(uiHousehold) * (bGift ? GIFT_WEEKS_KEPT : RENT_WEEKS_KEPT) - MONEY_KEPT) / MONEY_A_THING;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsThingWanted(uint16 uiWho, uint8 uiThing, uint64 uiHas, int32 iMost)
{
	SThingTerms	sTerms;

	return ((uiHas & ((uint64)1 << uiThing)) == 0) && GetThingTerms(uiThing, &sTerms) && ((int32)sTerms.uiWorth <= iMost) && (sTerms.uiSize <= TZ_Armful) && IsThingFor(uiWho, uiThing);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they owe nobody anything, haven't looked for some days, and have the money for something that they'd like and haven't got.  For a
// present they'd go the next day.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsTimeToBuy(uint16 uiWho)
{
	SHousehold*	psHousehold;
	uint64		uiHas;
	uint16		uiHousehold;
	uint8		uiThing;
	int32		iMost;

	uiHousehold = GetPerson(uiWho)->uiHousehold;
	psHousehold = mpHouseholds->Get(uiHousehold);
	if ((psHousehold->uiDebt != 0) || (psHousehold->uiWeeksOwed != 0) || ((uint8)muiDay == psHousehold->uiLooked))
	{
		return false;
	}
	if (GetLending()->FindGiftFor(uiWho) != BEHAVIOUR_NONE)
	{
		return true;
	}
	iMost = GetToSpend(uiHousehold, false);
	if ((iMost <= 0) || ((uint8)(muiDay - psHousehold->uiLooked) < BUY_DAYS))
	{
		return false;
	}
	uiHas = GetThingsOf(uiHousehold, ITEM_NO_OWNER) | GetThingsOf(uiHousehold, uiWho);
	for (uiThing = 0; uiThing < VALUABLES_MOST; uiThing++)
	{
		if (IsThingWanted(uiWho, uiThing, uiHas, iMost))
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
bool CPersonWorld::DoBelongings(uint16 uiWho, const STaskStep* psStep)
{
	switch (psStep->uiAct)
	{
	case PAC_FetchThing:
		return FetchThing(uiWho);
	case PAC_Pawn:
		return Pawn(uiWho);
	case PAC_Redeem:
		return Redeem(uiWho);
	case PAC_BuyThing:
		return BuyThing(uiWho);
	case PAC_SellCar:
		return SellCar(uiWho);
	case PAC_TakeCarBack:
		return TakeCarBack(uiWho);
	case PAC_BuyCar:
		return BuyCar(uiWho);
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
bool CPersonWorld::FetchThing(uint16 uiWho)
{
	uint32	uiItem;

	uiItem = (mpSteps->Get(uiWho)->sWant.uiTask == PTA_SellStolen) ? FindLoot(uiWho) : FindToPawn(uiWho);
	if ((uiItem == ITEM_NONE) || !mpItems->PickUp(uiItem, uiWho))
	{
		return false;
	}
	ThingsChanged(GetPerson(uiWho)->uiHousehold);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::Pawn(uint16 uiWho)
{
	SHousehold*	psHousehold;
	uint32		uiItem;

	psHousehold = GetHouseholdOf(uiWho);
	uiItem = mpItems->FindCarried(uiWho, PIT_Valuable);
	if ((uiItem == ITEM_NONE) || !mpItems->PutIn(uiItem, psHousehold->uiPledged))
	{
		return false;
	}
	mpItems->GetHolder(psHousehold->uiPledged)->sPlace = GetPlace(uiWho);
	EarnCash(uiWho, (uint16)(GetWorth(uiItem) >> 1));
	psHousehold->uiPledgedOn = muiDay;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// It's its owner's again, unless they've moved away since and left it there.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::Redeem(uint16 uiWho)
{
	uint32	uiItem;
	uint16	uiCost;
	uint16	uiOwner;

	uiItem = FindToRedeem(GetPerson(uiWho)->uiHousehold);
	if (uiItem == ITEM_NONE)
	{
		return false;
	}
	uiCost = GetPledgeCost(uiItem);
	uiOwner = mpItems->GetOwner(uiItem);
	if ((uiOwner != ITEM_NO_OWNER) && (GetPerson(uiOwner)->uiHousehold != GetPerson(uiWho)->uiHousehold))
	{
		mpItems->SetOwner(uiItem, uiWho);
	}
	return mpItems->PickUp(uiItem, uiWho) && PayFor(uiWho, uiCost);
}


//////////////////////////////////////////////////////////////////////////
//
// The best there that somebody would have who hasn't one.  ITEM_NONE if there's nothing.  Whoever would have a weapon takes that before anything
// else, and nobody's given one.
//
//////////////////////////////////////////////////////////////////////////
uint32 CPersonWorld::FindOnShelf(uint32 uiShelf, uint16 uiFor, int32 iMost, bool bGift)
{
	uint64	uiHas;
	uint32	uiItem;
	uint32	uiBest;
	uint8	uiWeapon;
	uint8	uiBestWeapon;

	uiHas = GetThingsOf(GetPerson(uiFor)->uiHousehold, ITEM_NO_OWNER) | GetThingsOf(GetPerson(uiFor)->uiHousehold, uiFor);
	uiBest = ITEM_NONE;
	uiBestWeapon = WE_None;
	for (uiItem = mpItems->GetFirstHeld(uiShelf); uiItem != ITEM_NONE; uiItem = mpItems->GetNext(uiItem))
	{
		uiWeapon = GetWeaponKind(uiItem);
		if (IsThingWanted(uiFor, mpItems->GetState(uiItem), uiHas, iMost) && (!bGift || (uiWeapon == WE_None)) && ((uiBest == ITEM_NONE) || (uiWeapon > uiBestWeapon) || ((uiWeapon == uiBestWeapon) && (GetWorth(uiItem) > GetWorth(uiBest)))))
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
bool CPersonWorld::BuyThing(uint16 uiWho)
{
	SThingTerms	sTerms;
	uint32		uiShelf;
	uint32		uiBest;
	uint16		uiHousehold;
	uint16		uiFor;
	int32		iMost;

	uiHousehold = GetPerson(uiWho)->uiHousehold;
	mpHouseholds->Get(uiHousehold)->uiLooked = (uint8)muiDay;
	uiShelf = FindShelf(GetPlace(uiWho));
	if (uiShelf == ITEM_NONE)
	{
		return false;
	}
	uiFor = GetLending()->FindGiftFor(uiWho);
	iMost = GetToSpend(uiHousehold, uiFor != BEHAVIOUR_NONE);
	uiBest = FindOnShelf(uiShelf, (uiFor != BEHAVIOUR_NONE) ? uiFor : uiWho, iMost, uiFor != BEHAVIOUR_NONE);
	if ((uiBest == ITEM_NONE) || !GetThingTerms(mpItems->GetState(uiBest), &sTerms) || !mpItems->PickUp(uiBest, uiWho))
	{
		return false;
	}
	DropStolen(uiBest);
	if (uiFor != BEHAVIOUR_NONE)
	{
		GetLending()->Add(uiBest, uiWho, uiFor, (uint16)(muiDay + GetDaysToBirthday(uiFor)), LEN_Gift);
	}
	else
	{
		mpItems->SetOwner(uiBest, sTerms.bOwn ? uiWho : (uint16)ITEM_NO_OWNER);
	}
	return PayFor(uiWho, sTerms.uiWorth);
}


//////////////////////////////////////////////////////////////////////////
//
// All that they're carrying which somebody can own.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::PutAway(uint16 uiWho)
{
	uint32	uiItem;
	uint16	uiHousehold;
	bool	bAny;

	uiHousehold = GetPerson(uiWho)->uiHousehold;
	bAny = false;
	for (uiItem = mpItems->FindCarried(uiWho, PIT_Valuable); uiItem != ITEM_NONE; uiItem = mpItems->FindCarried(uiWho, PIT_Valuable))
	{
		if (!mpItems->PutIn(uiItem, mpHouseholds->Get(uiHousehold)->uiThings))
		{
			mpItems->Remove(uiItem);
		}
		bAny = true;
	}
	if (bAny)
	{
		ThingsChanged(uiHousehold);
	}
	return bAny;
}


//////////////////////////////////////////////////////////////////////////
//
// What they haven't come back for is the shop's, which has it on its shelves if there's room.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::SellPledges(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	uint32		uiItem;
	uint32		uiShelf;

	psHousehold = mpHouseholds->Get(uiHousehold);
	uiItem = mpItems->GetFirstHeld(psHousehold->uiPledged);
	if ((uiItem == ITEM_NONE) || ((uint16)(muiDay - psHousehold->uiPledgedOn) < PLEDGE_DAYS))
	{
		return;
	}
	uiShelf = FindShelf(mpItems->GetHolder(psHousehold->uiPledged)->sPlace);
	for (; uiItem != ITEM_NONE; uiItem = mpItems->GetFirstHeld(psHousehold->uiPledged))
	{
		DropStolen(uiItem);
		mpItems->SetOwner(uiItem, ITEM_NO_OWNER);
		if ((uiShelf == ITEM_NONE) || !mpItems->PutIn(uiItem, uiShelf))
		{
			mpItems->Remove(uiItem);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody's gone from one household to the other, and takes what's theirs and a share of what's the whole home's, or all there is if they
// were the last.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::ShareThings(uint16 uiFrom, uint16 uiTo, int32 iSharers)
{
	SHousehold*	psFrom;
	SHousehold*	psTo;

	psFrom = mpHouseholds->Get(uiFrom);
	psTo = mpHouseholds->Get(uiTo);
	MoveThings(psFrom->uiThings, psTo->uiThings, iSharers, uiTo);
	if ((psFrom->uiPeople == 0) && (mpItems->GetFirstHeld(psFrom->uiPledged) != ITEM_NONE))
	{
		MoveThings(psFrom->uiPledged, psTo->uiPledged, 1, uiTo);
		mpItems->GetHolder(psTo->uiPledged)->sPlace = mpItems->GetHolder(psFrom->uiPledged)->sPlace;
		psTo->uiPledgedOn = psFrom->uiPledgedOn;
	}
	ThingsChanged(uiFrom);
	ThingsChanged(uiTo);
	if (psFrom->uiPeople == 0)
	{
		HouseholdEmptied(uiFrom, uiTo);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's one person's goes if they live there now.  Of the rest it's one in so many, or for 1 it's everything, whosever it was.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::MoveThings(uint32 uiFrom, uint32 uiTo, int32 iEach, uint16 uiToHousehold)
{
	uint32	uiItem;
	uint32	uiNext;
	uint16	uiOwner;
	int32	i;
	bool	bGoes;

	i = 0;
	for (uiItem = mpItems->GetFirstHeld(uiFrom); uiItem != ITEM_NONE; uiItem = uiNext)
	{
		uiNext = mpItems->GetNext(uiItem);
		uiOwner = mpItems->GetOwner(uiItem);
		i += (uiOwner == ITEM_NO_OWNER) ? 1 : 0;
		bGoes = (uiOwner == ITEM_NO_OWNER) ? (i % iEach == 0) : (GetPerson(uiOwner)->uiHousehold == uiToHousehold);
		if ((bGoes || (iEach == 1)) && !mpItems->PutIn(uiItem, uiTo) && (iEach == 1))
		{
			mpItems->Remove(uiItem);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How somebody comes to have a thing, or nobody.  It's worked out from where it is and whose, and isn't written down.
//
//////////////////////////////////////////////////////////////////////////
EThingHeld CPersonWorld::GetHeldHow(uint32 uiItem)
{
	uint16	uiOwner;
	uint32	uiWhose;

	uiOwner = mpItems->GetOwner(uiItem);
	if (mpItems->GetWhere(uiItem) == IW_Lying)
	{
		return (uiOwner == ITEM_NO_OWNER) ? THD_Nobodys : THD_Lost;
	}
	uiWhose = mpItems->GetWhose(uiItem);
	if (FindStolen(uiItem) != NULL)
	{
		return THD_Stolen;
	}
	if (mpItems->GetWhere(uiItem) == IW_Carried)
	{
		return ((uiOwner == ITEM_NO_OWNER) || (GetPerson(uiOwner)->uiHousehold == GetPerson((uint16)uiWhose)->uiHousehold)) ? THD_Owned : ((GetLending()->Find(uiItem) != NULL) ? THD_Lent : THD_Anothers);
	}
	switch (mpItems->GetHolder(uiWhose)->uiKind)
	{
	case HOLDER_LOST:
		return THD_HandedIn;
	case HOLDER_PLEDGED:
		return THD_Pawned;
	case HOLDER_THINGS:
		return ((uiOwner == ITEM_NO_OWNER) || (GetHouseholdOf(uiOwner)->uiThings == uiWhose)) ? THD_Owned : ((GetLending()->Find(uiItem) != NULL) ? THD_Lent : THD_Anothers);
	default:
		return THD_Owned;
	}
}
